using UnrealBuildTool;

public class GrassGameEditorTarget : TargetRules
{
    public GrassGameEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("GrassGame");
    }
}
