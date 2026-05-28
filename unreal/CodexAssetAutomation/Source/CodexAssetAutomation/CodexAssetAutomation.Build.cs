using System.IO;
using UnrealBuildTool;

public class CodexAssetAutomation : ModuleRules
{
    public CodexAssetAutomation(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(new[]
        {
            "AssetRegistry",
            "ControlRig",
            "Core",
            "CoreUObject",
            "Engine",
            "RigVM"
        });

        PrivateDependencyModuleNames.AddRange(new[]
        {
            "AdvancedPreviewScene",
            "AnimationCore",
            "AssetTools",
            "ApplicationCore",
            "ControlRigDeveloper",
            "ControlRigEditor",
            "EditorSubsystem",
            "ImageCore",
            "InputCore",
            "Json",
            "JsonUtilities",
            "MaterialEditor",
            "MeshDescription",
            "MeshUtilitiesCommon",
            "MovieScene",
            "MovieSceneTracks",
            "Niagara",
            "NiagaraEditor",
            "NiagaraShader",
            "Projects",
            "RenderCore",
            "RHI",
            "RigVMDeveloper",
            "Slate",
            "SlateCore",
            "SkeletalMeshDescription",
            "StaticMeshDescription",
            "UMG",
            "UMGEditor",
            "UnrealEd"
        });

        PrivateIncludePaths.Add(Path.Combine(EngineDirectory, "Plugins", "FX", "Niagara", "Source", "Niagara", "Internal"));
        PrivateIncludePaths.Add(Path.Combine(EngineDirectory, "Plugins", "FX", "Niagara", "Source", "NiagaraShader", "Internal"));
    }
}
