using UnrealBuildTool;
public class NightFilm : ModuleRules
{
    public NightFilm(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new string[]{"Core","CoreUObject","Engine","InputCore","AudioMixer"});
    }
}

