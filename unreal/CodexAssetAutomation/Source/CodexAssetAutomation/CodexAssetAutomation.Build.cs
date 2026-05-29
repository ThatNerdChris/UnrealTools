using System.IO;
using UnrealBuildTool;

public class CodexAssetAutomation : ModuleRules
{
    public CodexAssetAutomation(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;
        bUseUnity = false;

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

        AddOptionalPrivateIncludePath(
            Path.Combine(EngineDirectory, "Plugins", "FX", "Niagara", "Source", "Niagara", "Internal"),
            "Niagara internal headers");
        AddOptionalPrivateIncludePath(
            Path.Combine(EngineDirectory, "Plugins", "FX", "Niagara", "Source", "NiagaraShader", "Internal"),
            "NiagaraShader internal headers");
    }

    private void AddOptionalPrivateIncludePath(string path, string description)
    {
        if (Directory.Exists(path))
        {
            PrivateIncludePaths.Add(path);
            return;
        }

        System.Console.WriteLine($"CodexAssetAutomation warning: {description} path not found for this engine version: {path}");
    }
}
