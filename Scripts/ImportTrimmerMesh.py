import unreal
from pathlib import Path

ROOT = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
SOURCE = ROOT / "SourceAssets" / "Trimmer" / "SM_Trimmer.obj"
DEST = "/Game/Equipment/Trimmer"
assets = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
graph = unreal.MaterialEditingLibrary

COLORS = {
    "Body": ((0.85, 0.22, 0.02), 0.35, 0.0),
    "Metal": ((0.55, 0.56, 0.58), 0.3, 1.0),
    "Rubber": ((0.02, 0.02, 0.02), 0.85, 0.0),
    "Line": ((0.95, 0.75, 0.05), 0.5, 0.0),
}


def make_material(name, rgb, rough, metal):
    path = f"{DEST}/M_Trimmer_{name}"
    if assets.does_asset_exist(path):
        return unreal.load_asset(path)
    mat = tools.create_asset(f"M_Trimmer_{name}", DEST, unreal.Material, unreal.MaterialFactoryNew())
    c = graph.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -400, 0)
    c.set_editor_property("constant", unreal.LinearColor(*rgb, 1.0))
    graph.connect_material_property(c, "", unreal.MaterialProperty.MP_BASE_COLOR)
    for value, prop, y in ((rough, unreal.MaterialProperty.MP_ROUGHNESS, 150),
                           (metal, unreal.MaterialProperty.MP_METALLIC, 300)):
        k = graph.create_material_expression(mat, unreal.MaterialExpressionConstant, -400, y)
        k.set_editor_property("r", value)
        graph.connect_material_property(k, "", prop)
    graph.recompile_material(mat)
    assets.save_loaded_asset(mat)
    return mat


def run():
    if not SOURCE.is_file():
        raise RuntimeError(f"Missing {SOURCE}")
    assets.make_directory(DEST)
    mats = {k: make_material(k, *v) for k, v in COLORS.items()}

    path = f"{DEST}/SM_Trimmer"
    if not assets.does_asset_exist(path):
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", str(SOURCE))
        task.set_editor_property("destination_path", DEST)
        task.set_editor_property("destination_name", "SM_Trimmer")
        task.set_editor_property("automated", True)
        task.set_editor_property("save", False)
        task.set_editor_property("replace_existing", True)
        options = unreal.FbxImportUI()
        options.set_editor_property("import_mesh", True)
        options.set_editor_property("import_as_skeletal", False)
        options.set_editor_property("import_materials", False)
        options.set_editor_property("import_textures", False)
        options.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)
        options.set_editor_property("automated_import_should_detect_type", False)
        data = options.get_editor_property("static_mesh_import_data")
        data.set_editor_property("combine_meshes", True)
        data.set_editor_property("auto_generate_collision", False)
        data.set_editor_property("convert_scene", False)
        task.set_editor_property("options", options)
        tools.import_asset_tasks([task])
        imported = list(task.get_editor_property("imported_object_paths"))
        unreal.log(f"TRIMMER_IMPORT_PATHS: {imported}")
        for p in imported:
            obj = unreal.load_asset(p)
            if isinstance(obj, unreal.StaticMesh):
                found = p.split(".")[0]
                if found != path:
                    assets.rename_asset(found, path)
                break
    mesh = unreal.load_asset(path)
    if not isinstance(mesh, unreal.StaticMesh):
        raise RuntimeError("Trimmer import failed")

    slots = mesh.get_editor_property("static_materials")
    for i, slot in enumerate(slots):
        name = str(slot.get_editor_property("material_slot_name"))
        for key, mat in mats.items():
            if key in name:
                mesh.set_material(i, mat)
    assets.save_loaded_asset(mesh, only_if_is_dirty=False)
    ext = mesh.get_bounds().box_extent
    unreal.log(f"TRIMMER_IMPORT_PASSED: slots={len(slots)} extent={ext.x:.1f},{ext.y:.1f},{ext.z:.1f}")


run()
