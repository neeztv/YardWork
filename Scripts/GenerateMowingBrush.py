import unreal

ROOT = "/Game/Mowing/Materials"
NAME = "M_MowingBrush"
PATH = f"{ROOT}/{NAME}"

assets = unreal.EditorAssetLibrary
graph = unreal.MaterialEditingLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()


def generate():
    if assets.does_asset_exist(PATH):
        raise RuntimeError(f"Refusing to overwrite existing material: {PATH}")

    assets.make_directory(ROOT)
    material = tools.create_asset(
        NAME, ROOT, unreal.Material, unreal.MaterialFactoryNew()
    )
    if not material:
        raise RuntimeError("Cannot create brush material")

    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_ADDITIVE)
    material.set_editor_property(
        "shading_model", unreal.MaterialShadingModel.MSM_UNLIT
    )

    def node(cls, x, y):
        expression = graph.create_material_expression(material, cls, x, y)
        if not expression:
            raise RuntimeError(f"Cannot create expression: {cls}")
        return expression

    def connect(source, target, pin, output=""):
        if not graph.connect_material_expressions(source, output, target, pin):
            raise RuntimeError(f"Cannot connect {source} to {target}.{pin}")

    def vector_parameter(name, value, x, y):
        parameter = node(unreal.MaterialExpressionVectorParameter, x, y)
        parameter.set_editor_property("parameter_name", name)
        parameter.set_editor_property(
            "default_value", unreal.LinearColor(*value)
        )
        mask = node(unreal.MaterialExpressionComponentMask, x + 240, y)
        mask.set_editor_property("r", True)
        mask.set_editor_property("g", True)
        mask.set_editor_property("b", False)
        mask.set_editor_property("a", False)
        connect(parameter, mask, "")
        return mask

    def constant(value, x, y):
        expression = node(unreal.MaterialExpressionConstant, x, y)
        expression.set_editor_property("r", float(value))
        return expression

    def binary(cls, a, b, x, y):
        expression = node(cls, x, y)
        connect(a, expression, "A")
        connect(b, expression, "B")
        return expression

    uv = node(unreal.MaterialExpressionTextureCoordinate, -2900, -500)

    plot_size = vector_parameter(
        "PlotSize", (2000.0, 2000.0, 0.0, 0.0), -3150, -250
    )
    start = vector_parameter(
        "StrokeStart", (1000.0, 1000.0, 0.0, 0.0), -3150, 40
    )
    end = vector_parameter(
        "StrokeEnd", (1000.0, 1000.0, 0.0, 0.0), -3150, 330
    )

    radius = node(unreal.MaterialExpressionScalarParameter, -900, 360)
    radius.set_editor_property("parameter_name", "BladeRadius")
    radius.set_editor_property("default_value", 12.5)

    position = binary(
        unreal.MaterialExpressionMultiply, uv, plot_size, -2580, -450
    )
    relative = binary(
        unreal.MaterialExpressionSubtract, position, start, -2340, -320
    )
    segment = binary(
        unreal.MaterialExpressionSubtract, end, start, -2340, 200
    )

    numerator = binary(
        unreal.MaterialExpressionDotProduct, relative, segment, -2100, -190
    )
    length_squared = binary(
        unreal.MaterialExpressionDotProduct, segment, segment, -2100, 170
    )

    safe_length = binary(
        unreal.MaterialExpressionMax,
        length_squared,
        constant(0.0001, -2090, 420),
        -1870, 180
    )

    projection = binary(
        unreal.MaterialExpressionDivide,
        numerator, safe_length, -1650, -100
    )
    clamped = node(unreal.MaterialExpressionSaturate, -1450, -100)
    connect(projection, clamped, "")

    projected_segment = binary(
        unreal.MaterialExpressionMultiply,
        segment, clamped, -1240, 80
    )
    difference = binary(
        unreal.MaterialExpressionSubtract,
        relative, projected_segment, -1020, -140
    )
    distance = node(unreal.MaterialExpressionSquareRoot, -630, -140)
    squared = binary(
        unreal.MaterialExpressionDotProduct,
        difference, difference, -820, -140
    )
    connect(squared, distance, "")

    signed_distance = binary(
        unreal.MaterialExpressionSubtract,
        radius, distance, -430, 20
    )
    softened = binary(
        unreal.MaterialExpressionAdd,
        signed_distance, constant(0.5, -410, 240), -235, 20
    )
    coverage = node(unreal.MaterialExpressionSaturate, -80, 20)
    connect(softened, coverage, "")

    if not graph.connect_material_property(
        coverage, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR
    ):
        raise RuntimeError("Cannot connect brush coverage to emissive output")

    if not graph.connect_material_property(
        constant(1.0, -240, 460), "", unreal.MaterialProperty.MP_OPACITY
    ):
        raise RuntimeError("Cannot connect brush opacity")

    graph.recompile_material(material)

    if not assets.save_loaded_asset(material):
        raise RuntimeError("Cannot save mowing brush")

    unreal.log(f"GRASS_BRUSH_CREATED: {PATH}")


generate()
