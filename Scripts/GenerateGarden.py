import unreal

LEVEL_PATH = "/Game/Maps/L_Garden"
MATERIAL_PATH = "/Game/Prototype/Materials"

assets = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
materials = unreal.MaterialEditingLibrary


def require_asset(path):
    asset = unreal.load_asset(path)
    if not asset:
        raise RuntimeError(f"Cannot load asset: {path}")
    return asset


def make_material(name, rgb):
    path = f"{MATERIAL_PATH}/{name}"
    if assets.does_asset_exist(path):
        return require_asset(path)

    material = tools.create_asset(
        name, MATERIAL_PATH, unreal.Material, unreal.MaterialFactoryNew()
    )
    if not material:
        raise RuntimeError(f"Cannot create material: {name}")

    color = materials.create_material_expression(
        material, unreal.MaterialExpressionConstant3Vector, -360, 0
    )
    color.set_editor_property("constant", unreal.LinearColor(*rgb, 1.0))
    if not materials.connect_material_property(
        color, "", unreal.MaterialProperty.MP_BASE_COLOR
    ):
        raise RuntimeError(f"Cannot connect color: {name}")

    roughness = materials.create_material_expression(
        material, unreal.MaterialExpressionConstant, -360, 160
    )
    roughness.set_editor_property("r", 0.85)
    materials.connect_material_property(
        roughness, "", unreal.MaterialProperty.MP_ROUGHNESS
    )
    materials.recompile_material(material)
    if not assets.save_loaded_asset(material):
        raise RuntimeError(f"Cannot save material: {name}")
    return material


def spawn(cls, location, label, rotation=None):
    actor = actors.spawn_actor_from_class(
        cls, unreal.Vector(*location), rotation or unreal.Rotator()
    )
    if not actor:
        raise RuntimeError(f"Cannot spawn {label}")
    actor.set_actor_label(label)
    return actor


def shape(mesh, location, dimensions, material, label, collision=True):
    actor = spawn(unreal.StaticMeshActor, location, label)
    component = actor.get_component_by_class(unreal.StaticMeshComponent)
    component.set_static_mesh(mesh)
    component.set_material(0, material)
    actor.set_actor_scale3d(unreal.Vector(*(v / 100.0 for v in dimensions)))
    if collision:
        component.set_collision_profile_name("BlockAll")
    else:
        component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    return actor


def generate():
    if assets.does_asset_exist(LEVEL_PATH):
        raise RuntimeError("Garden already exists; refusing to overwrite it")

    assets.make_directory("/Game/Maps")
    assets.make_directory(MATERIAL_PATH)

    cube = require_asset("/Engine/BasicShapes/Cube")
    sphere = require_asset("/Engine/BasicShapes/Sphere")
    cylinder = require_asset("/Engine/BasicShapes/Cylinder")

    require_asset("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple")
    require_asset("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed")

    ground = make_material("M_GardenGround", (0.085, 0.215, 0.044))
    exterior = make_material("M_ExteriorGround", (0.105, 0.165, 0.052))
    wood = make_material("M_FenceWood", (0.31, 0.175, 0.075))
    trunk = make_material("M_TreeBark", (0.115, 0.055, 0.023))
    leaf = make_material("M_Leaves", (0.045, 0.185, 0.038))
    light_leaf = make_material("M_LeavesLight", (0.105, 0.28, 0.045))
    paving = make_material("M_Paving", (0.285, 0.265, 0.235))
    road = make_material("M_Road", (0.065, 0.068, 0.075))
    wall = make_material("M_GarageWall", (0.59, 0.51, 0.395))
    roof = make_material("M_GarageRoof", (0.16, 0.055, 0.028))

    if not levels.new_level(LEVEL_PATH):
        raise RuntimeError("Cannot create garden map")

    def box(location, dimensions, material, label):
        return shape(cube, location, dimensions, material, label)

    box((0, 0, -35), (16000, 16000, 60), exterior, "Otoczenie")
    box((0, 0, -10), (2000, 2000, 20), ground, "Trawnik_20x20")
    box((-1450, 0, -10), (900, 400, 20), paving, "Podjazd")
    box((-2200, 0, -10), (600, 16000, 20), road, "Droga")

    for side in (-1, 1):
        for position in range(-1000, 1001, 200):
            box(
                (position, side * 1020, 64),
                (14, 14, 128), wood, "Plot_Slupek"
            )

        for height in (40, 95):
            box(
                (0, side * 1020, height),
                (2010, 10, 18), wood, "Plot_Poprzeczka"
            )

    for x in (-1020, 1020):
        for y in range(-1000, 1001, 200):
            if x < 0 and abs(y) < 200:
                continue
            box((x, y, 64), (14, 14, 128), wood, "Plot_Slupek")

        for height in (40, 95):
            if x < 0:
                for side in (-1, 1):
                    box(
                        (x, side * 600, height),
                        (10, 800, 18), wood, "Plot_Brama"
                    )
            else:
                box((x, 0, height), (10, 2010, 18), wood, "Plot_Tyl")

    for index, (x, y, height) in enumerate([
        (730, 710, 310),
        (620, -730, 280),
        (1400, 350, 390),
        (1550, -900, 350),
        (-650, 1480, 320),
        (-1300, -1500, 380),
        (350, 1720, 420)
    ]):
        shape(
            cylinder, (x, y, height / 2),
            (32, 32, height), trunk, f"Drzewo_{index}_Pien"
        )
        for offset_x, offset_y, offset_z, size, material in [
            (0, 0, 10, 225, leaf),
            (-55, 30, 70, 170, light_leaf),
            (60, -20, 48, 185, leaf)
        ]:
            shape(
                sphere,
                (x + offset_x, y + offset_y, height + offset_z),
                (size, size, size * 1.12),
                material, f"Drzewo_{index}_Korona", False
            )

    box((-1440, 650, 135), (650, 18, 270), wall, "Garaz_Tyl")
    box((-1756, 430, 135), (18, 440, 270), wall, "Garaz_Lewa")
    box((-1124, 430, 135), (18, 440, 270), wall, "Garaz_Prawa")
    box((-1440, 430, 280), (700, 500, 28), roof, "Garaz_Dach")
    box((-1440, 430, -10), (650, 440, 20), paving, "Garaz_Posadzka")

    spawn(unreal.PlayerStart, (-780, 0, 100), "StartGracza")

    sunlight = spawn(
        unreal.DirectionalLight,
        (0, 0, 1800),
        "Slonce",
        unreal.Rotator(roll=0.0, pitch=-42.0, yaw=-38.0)
    )
    sun_component = sunlight.get_component_by_class(
        unreal.DirectionalLightComponent
    )
    sun_component.set_mobility(unreal.ComponentMobility.MOVABLE)
    sun_component.set_intensity(8.0)
    sun_component.set_light_color(unreal.LinearColor(1.0, 0.89, 0.73, 1.0))
    sun_component.set_editor_property("atmosphere_sun_light", True)

    spawn(unreal.SkyAtmosphere, (0, 0, 0), "Atmosfera")

    skylight = spawn(unreal.SkyLight, (0, 0, 700), "SwiatloNieba")
    sky_component = skylight.get_component_by_class(unreal.SkyLightComponent)
    sky_component.set_mobility(unreal.ComponentMobility.MOVABLE)
    sky_component.set_intensity(1.0)
    sky_component.recapture_sky()

    fog = spawn(unreal.ExponentialHeightFog, (0, 0, 0), "Mgla")
    fog_component = fog.get_component_by_class(
        unreal.ExponentialHeightFogComponent
    )
    fog_component.set_editor_property("fog_density", 0.012)

    if not levels.save_current_level():
        raise RuntimeError("Cannot save garden map")

    unreal.log(f"GRASS_GARDEN_OK: {len(actors.get_all_level_actors())} actors")


generate()
