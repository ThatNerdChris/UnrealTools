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
            "Core",
            "CoreUObject",
            "Engine"
        });

        PrivateDependencyModuleNames.AddRange(new[]
        {
            "AdvancedPreviewScene",
            "AssetTools",
            "ApplicationCore",
            "ControlRig",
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
            "RigVM",
            "RigVMDeveloper",
            "Slate",
            "SlateCore",
            "StaticMeshDescription",
            "UMG",
            "UMGEditor",
            "UnrealEd"
        });

        PrivateIncludePaths.Add(Path.Combine(EngineDirectory, "Plugins", "FX", "Niagara", "Source", "Niagara", "Internal"));
        PrivateIncludePaths.Add(Path.Combine(EngineDirectory, "Plugins", "FX", "Niagara", "Source", "NiagaraShader", "Internal"));
    }
}
