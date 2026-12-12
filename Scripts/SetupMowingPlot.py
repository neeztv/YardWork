import unreal

LEVEL_PATH = "/Game/Maps/L_Garden"
MESH_PATH = "/Game/Mowing/Meshes/SM_GrassCluster"
GRASS_MATERIAL = "/Game/Mowing/Materials/M_GrassLiving"
BRUSH_MATERIAL = "/Game/Mowing/Materials/M_MowingBrush"
PLOT_CLASS = "/Script/GrassGame.GrassPlot"

actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)


def require_asset(path):
    asset = unreal.load_asset(path)
    if not asset:
        raise RuntimeError(f"Missing required asset: {path}")
    return asset


def setup():
    mesh = require_asset(MESH_PATH)
    grass = require_asset(GRASS_MATERIAL)
    brush = require_asset(BRUSH_MATERIAL)

    plot_class = unreal.load_class(None, PLOT_CLASS)
    if not plot_class:
        raise RuntimeError("GrassPlot C++ class is unavailable")

    if not levels.load_level(LEVEL_PATH):
        raise RuntimeError("Cannot load garden level")

    existing = actors.get_all_level_actors()

    surfaces = [
        actor for actor in existing
        if actor.get_actor_label() == "Trawnik_20x20"
    ]

    if len(surfaces) != 1:
        raise RuntimeError("Expected exactly one garden surface")

    surface = surfaces[0]
    center, extent = surface.get_actor_bounds(False)

    plot_origin = unreal.Vector(
        center.x,
        center.y,
        center.z + extent.z + 0.2
    )

    width = extent.x * 2.0
    length = extent.y * 2.0

    if abs(width - 2000.0) > 1.0 or abs(length - 2000.0) > 1.0:
        raise RuntimeError(
            f"Unexpected garden dimensions: {width} x {length}"
        )

    exclusions = []

    for actor in existing:
        label = actor.get_actor_label()
        if not label.startswith("Drzewo_") or not label.endswith("_Pien"):
            continue

        trunk_center, trunk_extent = actor.get_actor_bounds(False)

        local_x = trunk_center.x - plot_origin.x
        local_y = trunk_center.y - plot_origin.y

        radius = max(trunk_extent.x, trunk_extent.y) + 4.0

        if abs(local_x) > extent.x + radius:
            continue
        if abs(local_y) > extent.y + radius:
            continue

        exclusions.append(unreal.Vector(local_x, local_y, radius))

    plots = [
        actor for actor in existing
        if actor.get_class() == plot_class
    ]

    if len(plots) > 1:
        raise RuntimeError("Duplicate GrassPlot actors detected")

    if plots:
        plot = plots[0]
        plot.set_actor_location(plot_origin, False, False)
    else:
        plot = actors.spawn_actor_from_class(
            plot_class, plot_origin, unreal.Rotator()
        )

    if not plot:
        raise RuntimeError("Cannot create GrassPlot actor")

    plot.set_actor_label("GrassPlot_Garden")
    plot.set_actor_rotation(unreal.Rotator(), False)
    plot.set_actor_scale3d(unreal.Vector(1.0, 1.0, 1.0))

    properties = {
        "plot_id": "Garden",
        "plot_size": unreal.Vector2D(width, length),
        "measurement_cell_size": 5.0,
        "completion_threshold": 98.0,
        "grass_mesh": mesh,
        "grass_material": grass,
        "brush_material": brush,
        "mask_resolution": 2048,
        "cluster_spacing": 9.0,
        "grass_seed": 73129,
        "start_cull_distance": 2200,
        "end_cull_distance": 3400,
        "circular_exclusions": exclusions
    }

    for name, value in properties.items():
        plot.set_editor_property(name, value)

    if plot.get_editor_property("grass_mesh") != mesh:
        raise RuntimeError("Grass mesh assignment failed")

    if plot.get_editor_property("grass_material") != grass:
        raise RuntimeError("Grass material assignment failed")

    if plot.get_editor_property("brush_material") != brush:
        raise RuntimeError("Mowing brush assignment failed")

    if len(plot.get_editor_property("circular_exclusions")) != len(exclusions):
        raise RuntimeError("Exclusion assignment failed")

    if not levels.save_current_level():
        raise RuntimeError("Cannot save garden with mowing system")

    unreal.log(
        f"GRASS_PLOT_SETUP_PASSED: "
        f"size={width:.0f}x{length:.0f}, "
        f"exclusions={len(exclusions)}, "
        f"mask=2048, spacing=9, threshold=98"
    )


setup()
