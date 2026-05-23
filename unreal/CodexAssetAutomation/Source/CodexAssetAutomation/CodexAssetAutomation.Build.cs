using UnrealBuildTool;

public class CodexAssetAutomation : ModuleRules
{
    public CodexAssetAutomation(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(new[]
        {
            "AssetRegistry",
            "Core",
            "CoreUObject",
            "Engine"
        });

        PrivateDependencyModuleNames.AddRange(new[]
        {
            "AssetTools",
            "ApplicationCore",
            "EditorSubsystem",
            "ImageCore",
            "Json",
            "JsonUtilities",
            "MeshDescription",
            "Projects",
            "RHI",
            "Slate",
            "SlateCore",
            "StaticMeshDescription",
            "UMG",
            "UnrealEd"
        });
    }
}
