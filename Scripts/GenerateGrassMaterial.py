import unreal

ROOT = "/Game/Mowing/Materials"
NAME = "M_GrassLiving"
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
        raise RuntimeError("Cannot create grass material")

    material.set_editor_property("two_sided", True)
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)
    material.set_editor_property(
        "shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT
    )

    graph.set_material_usage(
        material, unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES
    )

    def node(cls, x, y):
        result = graph.create_material_expression(material, cls, x, y)
        if not result:
            raise RuntimeError(f"Cannot create expression: {cls}")
        return result

    def connect(source, target, pin, output=""):
        if not graph.connect_material_expressions(source, output, target, pin):
            raise RuntimeError(
                f"Cannot connect {source.get_name()} to {target.get_name()}.{pin}"
            )

    def output(source, prop):
        if not graph.connect_material_property(source, "", prop):
            raise RuntimeError(f"Cannot connect material output: {prop}")

    def constant(value, x, y):
        expr = node(unreal.MaterialExpressionConstant, x, y)
        expr.set_editor_property("r", float(value))
        return expr

    def scalar(name, value, x, y):
        expr = node(unreal.MaterialExpressionScalarParameter, x, y)
        expr.set_editor_property("parameter_name", name)
        expr.set_editor_property("default_value", float(value))
        return expr

    def vector(name, value, x, y):
        expr = node(unreal.MaterialExpressionVectorParameter, x, y)
        expr.set_editor_property("parameter_name", name)
        expr.set_editor_property(
            "default_value", unreal.LinearColor(*value, 1.0)
        )
        return expr

    def mask(source, channels, x, y):
        expr = node(unreal.MaterialExpressionComponentMask, x, y)
        for channel in "rgba":
            expr.set_editor_property(channel, channel in channels)
        connect(source, expr, "")
        return expr

    def binary(cls, a, b, x, y):
        expr = node(cls, x, y)
        connect(a, expr, "A")
        connect(b, expr, "B")
        return expr

    def unary(cls, source, x, y):
        expr = node(cls, x, y)
        connect(source, expr, "")
        return expr

    def lerp(a, b, alpha, x, y):
        expr = node(unreal.MaterialExpressionLinearInterpolate, x, y)
        connect(a, expr, "A")
        connect(b, expr, "B")
        connect(alpha, expr, "Alpha")
        return expr

    multiply = unreal.MaterialExpressionMultiply
    add = unreal.MaterialExpressionAdd
    subtract = unreal.MaterialExpressionSubtract
    divide = unreal.MaterialExpressionDivide

    world = node(unreal.MaterialExpressionWorldPosition, -3400, -100)
    world.set_editor_property(
        "world_position_shader_offset",
        unreal.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS
    )

    origin = vector(
        "PlotOrigin", (-1000.0, -1000.0, 0.0), -3400, 160
    )
    size = vector(
        "PlotSize", (2000.0, 2000.0, 0.0), -3400, 420
    )

    relative = binary(subtract, world, origin, -3100, -50)
    xy = mask(relative, "rg", -2870, -100)
    size_xy = mask(size, "rg", -2870, 320)
    height = mask(relative, "b", -2860, 100)

    uv = binary(divide, xy, size_xy, -2630, -80)
    uv = unary(unreal.MaterialExpressionSaturate, uv, -2410, -80)

    texture = node(
        unreal.MaterialExpressionTextureSampleParameter2D, -2180, -100
    )
    texture.set_editor_property("parameter_name", "MowingMask")

    default_texture = unreal.load_asset(
        "/Engine/EngineResources/Black"
    )

    if not default_texture:
        raise RuntimeError("Missing engine black texture")

    texture.set_editor_property("texture", default_texture)
    texture.set_editor_property(
        "mip_value_mode", unreal.TextureMipValueMode.TMVM_MIP_LEVEL
    )
    texture.set_editor_property("const_mip_value", 0)

    connect(uv, texture, "UVs")

    cut = mask(texture, "r", -1910, -100)
    cut = unary(unreal.MaterialExpressionSaturate, cut, -1700, -100)

    remaining = unary(
        unreal.MaterialExpressionOneMinus, cut, -1490, -300
    )

    positive_height = binary(
        unreal.MaterialExpressionMax, height,
        constant(0.0, -2840, 630), -2570, 480
    )

    cut_height = scalar("CutHeight", 3.0, -2460, 730)
    excess_height = binary(
        subtract, positive_height, cut_height, -2190, 550
    )
    excess_height = binary(
        unreal.MaterialExpressionMax,
        excess_height,
        constant(0.0, -2200, 810),
        -1960, 550
    )

    downward = binary(multiply, excess_height, cut, -1450, 440)
    downward = binary(
        multiply, downward, constant(-1.0, -1440, 670), -1220, 440
    )
    vertical_offset = binary(
        multiply,
        downward,
        vector("UpAxis", (0.0, 0.0, 1.0), -1210, 690),
        -990, 450
    )

    height_ratio = binary(
        divide, positive_height,
        constant(22.0, -2490, 970), -2230, 960
    )
    height_ratio = unary(
        unreal.MaterialExpressionSaturate, height_ratio, -2000, 960
    )

    bend_weight = binary(
        multiply, height_ratio, height_ratio, -1770, 980
    )

    time = node(unreal.MaterialExpressionTime, -2650, 1460)
    wind_speed = scalar("WindSpeed", 0.30, -2650, 1640)
    phase = binary(multiply, time, wind_speed, -2410, 1460)

    wind_frequency = vector(
        "WindFrequency", (0.0035, 0.0021, 0.0), -2860, 1870
    )
    spatial_phase = binary(
        unreal.MaterialExpressionDotProduct,
        relative, wind_frequency, -2420, 1860
    )
    wave = binary(add, phase, spatial_phase, -2170, 1490)
    wave = unary(unreal.MaterialExpressionSine, wave, -1940, 1490)

    strength = scalar("WindStrength", 1.45, -1920, 1730)
    wind = binary(multiply, wave, strength, -1700, 1500)
    wind = binary(multiply, wind, bend_weight, -1480, 1280)
    wind = binary(multiply, wind, remaining, -1260, 1220)

    direction = vector(
        "WindDirection", (0.89, 0.45, 0.0), -1260, 1500
    )
    wind_vector = binary(multiply, direction, wind, -1030, 1210)

    offset = binary(add, wind_vector, vertical_offset, -710, 650)
    output(offset, unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)

    root_color = vector(
        "RootColor", (0.030, 0.105, 0.012), -1460, -1130
    )
    tip_color = vector(
        "TipColor", (0.175, 0.405, 0.048), -1460, -870
    )
    cut_color = vector(
        "CutColor", (0.135, 0.310, 0.038), -1170, -580
    )

    natural_color = lerp(
        root_color, tip_color, height_ratio, -1120, -1030
    )
    colored = lerp(
        natural_color, cut_color, cut, -850, -940
    )

    random_value = node(
        unreal.MaterialExpressionPerInstanceRandom, -1380, -1580
    )

    tint = lerp(
        constant(0.78, -1170, -1780),
        constant(1.16, -1170, -1530),
        random_value, -920, -1510
    )

    final_color = binary(multiply, colored, tint, -550, -960)

    output(final_color, unreal.MaterialProperty.MP_BASE_COLOR)
    output(
        scalar("Roughness", 0.83, -390, -620),
        unreal.MaterialProperty.MP_ROUGHNESS
    )
    output(
        scalar("Specular", 0.18, -390, -390),
        unreal.MaterialProperty.MP_SPECULAR
    )

    graph.recompile_material(material)

    if not assets.save_loaded_asset(material):
        raise RuntimeError("Cannot save living grass material")

    unreal.log(f"GRASS_LIVING_MATERIAL_CREATED: {PATH}")


generate()
