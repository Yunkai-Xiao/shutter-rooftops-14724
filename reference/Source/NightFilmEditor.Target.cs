using UnrealBuildTool;
public class NightFilmEditorTarget : TargetRules
{
    public NightFilmEditorTarget(TargetInfo Info) : base(Info)
    {
        Type=TargetType.Editor;
        DefaultBuildSettings=BuildSettingsVersion.V8;
        IncludeOrderVersion=EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("NightFilm");
    }
}

