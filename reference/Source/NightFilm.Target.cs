using UnrealBuildTool;
public class NightFilmTarget : TargetRules
{
    public NightFilmTarget(TargetInfo Info) : base(Info)
    {
        Type=TargetType.Game;
        DefaultBuildSettings=BuildSettingsVersion.V8;
        IncludeOrderVersion=EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("NightFilm");
    }
}

