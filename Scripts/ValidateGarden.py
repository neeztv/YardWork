import unreal

LEVEL_PATH = "/Game/Maps/L_Garden"
errors = []
checks = 0


def check(condition, message):
    global checks
    checks += 1
    if condition:
        unreal.log(f"GRASS_TEST_PASS: {message}")
    else:
        errors.append(message)
        unreal.log_error(f"GRASS_TEST_FAIL: {message}")


def validate():
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    assets = unreal.EditorAssetLibrary

    check(assets.does_asset_exist(LEVEL_PATH), "Garden map exists")

    if not assets.does_asset_exist(LEVEL_PATH):
        raise RuntimeError("Garden map is missing")

    check(levels.load_level(LEVEL_PATH), "Garden map loads")

    world = unreal.get_editor_subsystem(
        unreal.UnrealEditorSubsystem
    ).get_editor_world()

    check(world is not None, "Editor world is valid")

    level_actors = actors.get_all_level_actors()
    check(len(level_actors) >= 60, "Garden contains expected geometry")

    starts = [a for a in level_actors if isinstance(a, unreal.PlayerStart)]
    check(len(starts) == 1, "Exactly one player spawn exists")

    if starts:
        position = starts[0].get_actor_location()
        check(
            abs(position.x) < 1000 and abs(position.y) < 1000,
            "Player starts inside the garden"
        )
        check(90 <= position.z <= 150, "Player spawn height is valid")

    for cls, name in [
        (unreal.DirectionalLight, "Sun"),
        (unreal.SkyLight, "Sky light"),
        (unreal.SkyAtmosphere, "Sky atmosphere"),
        (unreal.ExponentialHeightFog, "Atmospheric fog")
    ]:
        check(
            any(isinstance(a, cls) for a in level_actors),
            f"{name} exists"
        )

    lawns = [
        a for a in level_actors
        if a.get_actor_label() == "Trawnik_20x20"
    ]

    check(len(lawns) == 1, "Exactly one mowing surface exists")

    if lawns:
        _, extent = lawns[0].get_actor_bounds(False)
        check(
            abs(extent.x - 1000.0) < 1.0
            and abs(extent.y - 1000.0) < 1.0,
            "Garden dimensions are 20 x 20 metres"
        )
        component = lawns[0].get_component_by_class(
            unreal.StaticMeshComponent
        )
        check(component is not None, "Lawn mesh component exists")
        if component:
            check(
                component.get_collision_enabled()
                != unreal.CollisionEnabled.NO_COLLISION,
                "Lawn collision is enabled"
            )
            check(component.get_material(0) is not None, "Lawn has material")

    meshes = [
        a for a in level_actors
        if isinstance(a, unreal.StaticMeshActor)
    ]

    invalid_meshes = []
    for actor in meshes:
        component = actor.get_component_by_class(unreal.StaticMeshComponent)
        if not component or not component.get_editor_property("static_mesh"):
            invalid_meshes.append(actor.get_actor_label())

    check(not invalid_meshes, f"All {len(meshes)} static mesh actors have meshes")

    for path in [
        "/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple",
        "/Game/Characters/Mannequins/Meshes/SK_Mannequin",
        "/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed",
        "/Game/Characters/Mannequins/Anims/Unarmed/BS_Idle_Walk_Run",
        "/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle",
        "/Game/Prototype/Materials/M_GardenGround",
        "/Game/Prototype/Materials/M_FenceWood",
        "/Game/Prototype/Materials/M_TreeBark",
        "/Game/Prototype/Materials/M_Leaves"
    ]:
        check(unreal.load_asset(path) is not None, f"Asset loads: {path}")

    character_class = unreal.load_class(None, "/Script/GrassGame.GrassCharacter")
    game_mode_class = unreal.load_class(None, "/Script/GrassGame.GrassGameMode")

    check(character_class is not None, "GrassCharacter C++ class loads")
    check(game_mode_class is not None, "GrassGameMode C++ class loads")

    if character_class:
        character = unreal.get_default_object(character_class)
        mesh = character.get_editor_property("mesh")
        check(
            mesh.get_editor_property("skeletal_mesh_asset") is not None,
            "Character has a skeletal mesh assigned"
        )
        check(
            mesh.get_editor_property("anim_class") is not None,
            "Character has an animation blueprint assigned"
        )

    if game_mode_class and character_class:
        mode = unreal.get_default_object(game_mode_class)
        check(
            mode.get_editor_property("default_pawn_class") == character_class,
            "Game mode selects the correct player pawn"
        )

    unreal.log(
        f"GRASS_TEST_SUMMARY: checks={checks}, "
        f"passed={checks - len(errors)}, failed={len(errors)}"
    )

    if errors:
        raise RuntimeError("Validation failed: " + "; ".join(errors))

    unreal.log("GRASS_STAGE_01_ASSET_TESTS_PASSED")


validate()
