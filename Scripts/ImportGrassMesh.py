import unreal
from pathlib import Path

ROOT = Path(unreal.Paths.convert_relative_path_to_full(
    unreal.Paths.project_dir()
))
SOURCE = ROOT / "SourceAssets" / "Grass"
DESTINATION = "/Game/Mowing/Meshes"
NAME = "SM_GrassCluster"

assets = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
meshes = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)


def import_mesh():
    source = SOURCE / "SM_GrassCluster_LOD0.obj"

    if not source.is_file():
        raise RuntimeError(f"Missing source mesh: {source}")

    assets.make_directory(DESTINATION)

    path = f"{DESTINATION}/{NAME}"
    if assets.does_asset_exist(path):
        mesh = unreal.load_asset(path)
        if not isinstance(mesh, unreal.StaticMesh):
            raise RuntimeError(f"Unexpected asset type: {path}")
        return mesh

    task = unreal.AssetImportTask()
    task.set_editor_property("filename", str(source))
    task.set_editor_property("destination_path", DESTINATION)
    task.set_editor_property("destination_name", NAME)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", False)
    task.set_editor_property("save", False)

    options = unreal.FbxImportUI()
    options.set_editor_property("import_mesh", True)
    options.set_editor_property("import_as_skeletal", False)
    options.set_editor_property("import_materials", False)
    options.set_editor_property("import_textures", False)
    options.set_editor_property(
        "mesh_type_to_import",
        unreal.FBXImportType.FBXIT_STATIC_MESH
    )
    options.set_editor_property(
        "automated_import_should_detect_type", False
    )

    mesh_options = options.get_editor_property("static_mesh_import_data")
    mesh_options.set_editor_property("combine_meshes", True)
    mesh_options.set_editor_property("auto_generate_collision", False)
    mesh_options.set_editor_property("generate_lightmap_u_vs", False)
    mesh_options.set_editor_property("import_uniform_scale", 1.0)
    mesh_options.set_editor_property("convert_scene", False)

    task.set_editor_property("options", options)
    tools.import_asset_tasks([task])

    paths = task.get_editor_property("imported_object_paths")
    unreal.log(f"GRASS_IMPORT_PATHS: {paths}")

    for imported_path in paths:
        mesh = unreal.load_asset(imported_path)
        if isinstance(mesh, unreal.StaticMesh):
            return mesh

    raise RuntimeError("Grass OBJ import produced no static mesh")


def generate():
    mesh = import_mesh()

    bounds = mesh.get_bounds()
    extent = bounds.box_extent
    origin = bounds.origin

    unreal.log(
        f"GRASS_MESH_BOUNDS: origin={origin}, extent={extent}"
    )

    height = extent.z * 2.0
    if not 13.0 <= height <= 28.0:
        raise RuntimeError(
            f"Unexpected grass height: {height:.3f} cm. "
            "Check OBJ axis conversion and scale."
        )

    if abs(origin.z - extent.z) > 1.0:
        raise RuntimeError("Grass root is not aligned with ground level")

    mesh_path = mesh.get_path_name().split(".")[0]
    expected_path = f"{DESTINATION}/{NAME}"

    if mesh_path != expected_path:
        if assets.does_asset_exist(expected_path):
            raise RuntimeError(f"Name conflict: {expected_path}")
        if not assets.rename_asset(mesh_path, expected_path):
            raise RuntimeError("Cannot normalize imported mesh name")
        mesh = unreal.load_asset(expected_path)

    if meshes.get_lod_count(mesh) < 3:
        for level in (1, 2):
            source = SOURCE / f"SM_GrassCluster_LOD{level}.obj"
            if not source.is_file():
                raise RuntimeError(f"Missing LOD source: {source}")

            if meshes.get_lod_count(mesh) > level:
                continue

            result = meshes.import_lod(mesh, level, str(source))
            unreal.log(f"GRASS_LOD_IMPORT: level={level}, result={result}")

            if result != level:
                raise RuntimeError(f"Failed to import LOD{level}")

    count = meshes.get_lod_count(mesh)
    if count != 3:
        raise RuntimeError(f"Expected three LODs, found {count}")

    meshes.remove_collisions(mesh)

    if not assets.save_loaded_asset(mesh, only_if_is_dirty=False):
        raise RuntimeError("Cannot save final grass mesh")

    unreal.log(
        f"GRASS_MESH_IMPORT_PASSED: path={mesh.get_path_name()}, "
        f"height={height:.2f}, lods={count}"
    )


generate()
