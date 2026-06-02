using System.Diagnostics;
using System.Globalization;
using System.IO.Pipes;
using System.Net.Http;
using System.Net.Sockets;
using System.Security.Cryptography;
using System.Text;
using System.Text.Json;
using System.Text.Json.Nodes;
using System.Text.RegularExpressions;
using System.Threading;
using System.Xml.Linq;

namespace CodexUefnTools.Cli;

internal static partial class Program
{
    private static int AuthorStaticMesh(Dictionary<string, List<string>> options)
    {
        var assetPath = Get(options, "path") ?? Get(options, "asset");
        if (!IsGameAssetPath(assetPath))
        {
            return Fail("--path must be a /Game/... static mesh asset path.");
        }

        var sides = ParseIntOption(Get(options, "sides") ?? "48", "--sides");
        if (sides < 8 || sides > 128)
        {
            return Fail("--sides must be between 8 and 128.");
        }

        var radius = ParseDoubleOption(Get(options, "radius") ?? "90", "--radius");
        if (radius <= 0.0)
        {
            return Fail("--radius must be positive.");
        }

        var height = ParseDoubleOption(Get(options, "height") ?? "140", "--height");
        if (height <= 0.0)
        {
            return Fail("--height must be positive.");
        }

        var profile = (Get(options, "profile") ?? "faceted-column").Trim();
        if (!string.Equals(profile, "faceted-column", StringComparison.OrdinalIgnoreCase)
            && !string.Equals(profile, "vfx-flame-shard", StringComparison.OrdinalIgnoreCase)
            && !string.Equals(profile, "vfx-spark-streak", StringComparison.OrdinalIgnoreCase))
        {
            return Fail("--profile must be faceted-column, vfx-flame-shard, or vfx-spark-streak.");
        }

        var operation = new JsonObject
        {
            ["operation"] = "create_static_mesh",
            ["asset_path"] = assetPath,
            ["replace_existing"] = Has(options, "replace-existing"),
            ["profile"] = profile,
            ["sides"] = sides,
            ["radius"] = radius,
            ["height"] = height
        };

        if (Get(options, "material") is string material)
        {
            if (!IsGameAssetPath(material))
            {
                return Fail("--material must be a /Game/... material or material-instance asset path.");
            }
            operation["material"] = material;
        }
        if ((Get(options, "accent-material") ?? Get(options, "secondary-material")) is string accentMaterial)
        {
            if (!IsGameAssetPath(accentMaterial))
            {
                return Fail("--accent-material must be a /Game/... material or material-instance asset path.");
            }
            operation["accent_material"] = accentMaterial;
        }

        var request = BaseRequest(options);
        request["operations"] = new JsonArray(operation);
        return RunAuthorAssetsWithFreshValidation(options, request, assetPath!);
    }

    private static int AuthorVehicleSkeletalMesh(Dictionary<string, List<string>> options)
    {
        var assetPath = Get(options, "path") ?? Get(options, "asset");
        if (!IsGameAssetPath(assetPath))
        {
            return Fail("--path must be a /Game/... skeletal mesh asset path.");
        }

        var wheelRadius = ParseDoubleOption(Get(options, "wheel-radius") ?? "34", "--wheel-radius");
        if (wheelRadius <= 0.0)
        {
            return Fail("--wheel-radius must be positive.");
        }

        var wheelWidth = ParseDoubleOption(Get(options, "wheel-width") ?? "22", "--wheel-width");
        if (wheelWidth <= 0.0)
        {
            return Fail("--wheel-width must be positive.");
        }

        var wheelSides = ParseIntOption(Get(options, "wheel-sides") ?? "40", "--wheel-sides");
        if (wheelSides < 16 || wheelSides > 96)
        {
            return Fail("--wheel-sides must be between 16 and 96.");
        }

        var operation = new JsonObject
        {
            ["operation"] = "create_vehicle_skeletal_mesh",
            ["asset_path"] = assetPath,
            ["replace_existing"] = Has(options, "replace-existing"),
            ["wheel_radius"] = wheelRadius,
            ["wheel_width"] = wheelWidth,
            ["wheel_sides"] = wheelSides
        };

        static bool AddMaterialOption(JsonObject operation, Dictionary<string, List<string>> options, string optionName, string fieldName)
        {
            var material = Get(options, optionName);
            if (string.IsNullOrWhiteSpace(material))
            {
                return true;
            }
            if (!IsGameAssetPath(material))
            {
                return false;
            }
            operation[fieldName] = material;
            return true;
        }

        if (!AddMaterialOption(operation, options, "paint-material", "paint_material"))
        {
            return Fail("--paint-material must be a /Game/... material or material-instance asset path.");
        }
        if (!AddMaterialOption(operation, options, "tire-material", "tire_material"))
        {
            return Fail("--tire-material must be a /Game/... material or material-instance asset path.");
        }
        if (!AddMaterialOption(operation, options, "hub-material", "hub_material"))
        {
            return Fail("--hub-material must be a /Game/... material or material-instance asset path.");
        }
        if (!AddMaterialOption(operation, options, "trim-material", "trim_material"))
        {
            return Fail("--trim-material must be a /Game/... material or material-instance asset path.");
        }

        var request = BaseRequest(options);
        request["operations"] = new JsonArray(operation);
        return RunAuthorAssetsWithFreshValidation(options, request, assetPath!);
    }

    private static int AuthorVehicleShowcaseBlueprint(Dictionary<string, List<string>> options)
    {
        var assetPath = Get(options, "path") ?? Get(options, "asset");
        if (!IsGameAssetPath(assetPath))
        {
            return Fail("--path must be a /Game/... Actor Blueprint asset path.");
        }

        var operation = new JsonObject
        {
            ["operation"] = "create_vehicle_showcase_blueprint",
            ["asset_path"] = assetPath,
            ["replace_existing"] = Has(options, "replace-existing")
        };

        static bool AddRequiredAssetOption(JsonObject operation, Dictionary<string, List<string>> options, string optionName, string fieldName, out string error)
        {
            error = "";
            var value = Get(options, optionName);
            if (string.IsNullOrWhiteSpace(value))
            {
                error = $"--{optionName} is required.";
                return false;
            }
            if (!IsGameAssetPath(value))
            {
                error = $"--{optionName} must be a /Game/... asset path.";
                return false;
            }
            operation[fieldName] = value;
            return true;
        }

        var requiredAssets = new (string option, string field)[]
        {
            ("skeletal-mesh", "skeletal_mesh"),
            ("paint-material", "paint_material"),
            ("tire-material", "tire_material"),
            ("hub-material", "hub_material"),
            ("trim-material", "trim_material"),
            ("niagara-system", "niagara_system"),
            ("control-rig", "control_rig"),
            ("engine-sound", "engine_sound"),
            ("acceleration-sound", "acceleration_sound"),
            ("brake-sound", "brake_sound"),
            ("hard-turn-sound", "hard_turn_sound")
        };

        foreach (var (option, field) in requiredAssets)
        {
            if (!AddRequiredAssetOption(operation, options, option, field, out var error))
            {
                return Fail(error);
            }
        }

        var wheelRadius = ParseDoubleOption(Get(options, "wheel-radius") ?? "34", "--wheel-radius");
        if (wheelRadius <= 0.0)
        {
            return Fail("--wheel-radius must be positive.");
        }
        operation["wheel_radius"] = wheelRadius;

        var request = BaseRequest(options);
        request["operations"] = new JsonArray(operation);
        return RunAuthorAssetsWithFreshValidation(options, request, assetPath!);
    }

    private static int AuthorProductionMaterial(Dictionary<string, List<string>> options)
    {
        var assetPath = Get(options, "path") ?? Get(options, "asset");
        if (!IsGameAssetPath(assetPath))
        {
            return Fail("--path must be a /Game/... material asset path.");
        }

        var style = Get(options, "style") ?? "hero-sci-fi-panel";
        if (!IsSupportedProductionMaterialStyle(style))
        {
            return Fail("--style must be hero-sci-fi-panel, oxidized-copper, opal-ceramic, or animated-subsurface-car-paint.");
        }

        var config = LoadConfig();
        var project = (string?)config["sandboxProject"] ?? throw new InvalidOperationException("config.sandboxProject is missing");
        if (!File.Exists(project))
        {
            return Fail($"UE5 project not found: {project}");
        }

        var editorExe = ResolveUnrealEditorExe(config);
        if (!File.Exists(editorExe))
        {
            return Fail($"UnrealEditor.exe not found: {editorExe}");
        }

        var id = $"{DateTimeOffset.UtcNow:yyyyMMddHHmmss}-{Guid.NewGuid():N}"[..24];
        var observationDir = Path.Combine(StateRoot(), "observations", $"Ue5ProductionMaterial-{id}");
        Directory.CreateDirectory(observationDir);
        var requestPath = Path.Combine(StateRoot(), "requests", $"Ue5ProductionMaterial-{id}.json");
        var reportPath = Path.Combine(StateRoot(), "reports", $"Ue5ProductionMaterial-{id}.json");
        var timeoutSeconds = ParseIntOption(Get(options, "timeout-seconds") ?? "420", "--timeout-seconds");

        var bridgeConfig = EnsureUe5EditorInspectionBridge(project);
        var request = new JsonObject
        {
            ["schemaVersion"] = "1.0.0",
            ["mode"] = "ue5_author_production_material",
            ["id"] = id,
            ["createdUtc"] = DateTimeOffset.UtcNow.ToString("O"),
            ["project"] = Path.GetFullPath(project),
            ["materialPath"] = assetPath,
            ["style"] = style,
            ["replaceExisting"] = Has(options, "replace-existing"),
            ["reportPath"] = reportPath,
            ["observationDir"] = observationDir,
            ["takeScreenshot"] = !Has(options, "no-screenshot"),
            ["syncContentBrowser"] = !Has(options, "no-sync"),
            ["openAssetEditor"] = !Has(options, "no-open"),
            ["arrangePreviewActors"] = !Has(options, "no-preview-actors"),
            ["bridge"] = bridgeConfig.DeepClone()
        };
        SaveJson(requestPath, request);

        var pendingRequestPath = WriteUe5EditorInspectionPendingRequest(project, requestPath);
        var hostDispatch = new JsonObject
        {
            ["requestPath"] = requestPath,
            ["reportPath"] = reportPath,
            ["pendingRequestPath"] = pendingRequestPath,
            ["configuredBridge"] = bridgeConfig.DeepClone()
        };

        var remoteDispatch = Has(options, "no-remote")
            ? new JsonObject
            {
                ["attempted"] = false,
                ["status"] = "skipped_by_option"
            }
            : TryRunUe5RemoteInspection(config, bridgeConfig, requestPath, id);
        hostDispatch["remoteDispatch"] = remoteDispatch.DeepClone();

        var remoteSent = string.Equals((string?)remoteDispatch["status"], "command_sent", StringComparison.OrdinalIgnoreCase);
        if (!remoteSent)
        {
            var runningEditors = FindRunningUe5EditorProcesses(editorExe, project);
            hostDispatch["runningEditorProcessesBeforeLaunch"] = BuildUe5EditorProcessReport(runningEditors);

            if (runningEditors.Count > 0)
            {
                if (!Has(options, "restart-editor"))
                {
                    var failure = BuildUe5EditorInspectionHostFailure(
                        "running_editor_not_remote_enabled",
                        "A matching Unreal Editor process is already open, but Python remote execution did not accept the production material authoring request. Re-run with --restart-editor to close that instance gracefully and reopen it with the persistent bridge.",
                        requestPath,
                        reportPath,
                        hostDispatch,
                        "ue5_author_production_material");
                    SaveJson(reportPath, failure);
                    return Fail($"UE5 production material authoring is queued but the current editor is not controllable. Report: {reportPath}");
                }

                var closeResult = CloseRunningUe5EditorsForInspection(runningEditors, timeoutSeconds: 60);
                hostDispatch["restartEditorCloseResult"] = closeResult.DeepClone();
                if ((int?)closeResult["remainingProcessCount"] > 0)
                {
                    var failure = BuildUe5EditorInspectionHostFailure(
                        "running_editor_close_blocked",
                        "The matching Unreal Editor process did not close after a graceful close request. Resolve any visible save prompt in the editor, then re-run author-production-material.",
                        requestPath,
                        reportPath,
                        hostDispatch,
                        "ue5_author_production_material");
                    SaveJson(reportPath, failure);
                    return Fail($"UE5 editor did not close cleanly; it may be waiting on a visible prompt. Report: {reportPath}");
                }
            }

            if (Has(options, "no-launch"))
            {
                var failure = BuildUe5EditorInspectionHostFailure(
                    "launch_skipped",
                    "Remote execution was unavailable and --no-launch was specified, so the queued production material request was not delivered to an editor.",
                    requestPath,
                    reportPath,
                    hostDispatch,
                    "ue5_author_production_material");
                SaveJson(reportPath, failure);
                return Fail($"UE5 production material authoring request was queued but not launched. Report: {reportPath}");
            }

            var launchBootstrap = WriteUe5VisibleEditorBootstrap(id, bridgeConfig, requestPath, reportPath);
            hostDispatch["visibleEditorBootstrap"] = launchBootstrap;
            var launch = StartVisibleUe5Editor(editorExe, project, launchBootstrap);
            hostDispatch["visibleEditorLaunch"] = launch.DeepClone();
        }

        var report = WaitForJsonReport(reportPath, timeoutSeconds);
        if (report is null)
        {
            var failure = BuildUe5EditorInspectionHostFailure(
                "production_material_report_timeout",
                $"The visible UE5 editor did not write the production material report within {timeoutSeconds} seconds.",
                requestPath,
                reportPath,
                hostDispatch,
                "ue5_author_production_material");
            SaveJson(reportPath, failure);
            return Fail($"Timed out waiting for UE5 production material report: {reportPath}");
        }

        report["hostDispatch"] = hostDispatch.DeepClone();
        SaveJson(reportPath, report);

        Console.WriteLine(reportPath);
        if (Has(options, "json"))
        {
            Console.WriteLine(report.ToJsonString(JsonOptions));
        }

        return string.Equals((string?)report["status"], "passed", StringComparison.OrdinalIgnoreCase) ? 0 : 1;
    }

    private static bool IsSupportedProductionMaterialStyle(string style)
        => style.ToLowerInvariant() is "hero-sci-fi-panel" or "oxidized-copper" or "opal-ceramic" or "animated-subsurface-car-paint" or "animated-subsurface-layered-paint";

    private static int AuthorSkeletonEdit(Dictionary<string, List<string>> options)
    {
        var sourcePath = Get(options, "source") ?? Get(options, "source-asset") ?? Get(options, "asset");
        if (!IsGameAssetPath(sourcePath))
        {
            return Fail("--source must be a /Game/... skeletal mesh asset path.");
        }

        var targetPath = Get(options, "path") ?? Get(options, "target") ?? Get(options, "target-asset");
        if (!IsGameAssetPath(targetPath))
        {
            return Fail("--path must be a /Game/... target skeletal mesh asset path.");
        }

        var config = LoadConfig();
        var project = (string?)config["sandboxProject"] ?? throw new InvalidOperationException("config.sandboxProject is missing");
        if (!File.Exists(project))
        {
            return Fail($"UE5 project not found: {project}");
        }

        var editorExe = ResolveUnrealEditorExe(config);
        if (!File.Exists(editorExe))
        {
            return Fail($"UnrealEditor.exe not found: {editorExe}");
        }

        var id = $"{DateTimeOffset.UtcNow:yyyyMMddHHmmss}-{Guid.NewGuid():N}"[..24];
        var observationDir = Path.Combine(StateRoot(), "observations", $"Ue5SkeletonEdit-{id}");
        Directory.CreateDirectory(observationDir);
        var requestPath = Path.Combine(StateRoot(), "requests", $"Ue5SkeletonEdit-{id}.json");
        var reportPath = Path.Combine(StateRoot(), "reports", $"Ue5SkeletonEdit-{id}.json");
        var timeoutSeconds = ParseIntOption(Get(options, "timeout-seconds") ?? "420", "--timeout-seconds");

        var initialTranslation = ParseVector3Array(Get(options, "initial-translation") ?? "0,0,18", "--initial-translation");
        var modifiedTranslation = ParseVector3Array(Get(options, "modified-translation") ?? Get(options, "translation") ?? "0,0,32", "--modified-translation");
        var tipTranslation = ParseVector3Array(Get(options, "tip-translation") ?? "0,0,12", "--tip-translation");
        var materialPath = Get(options, "material") ?? Get(options, "assign-material");
        if (materialPath is not null && !IsGameAssetPath(materialPath))
        {
            return Fail("--material must be a /Game/... material or material-instance asset path.");
        }
        var materialSlotIndex = ParseIntOption(Get(options, "material-slot-index") ?? Get(options, "slot-index") ?? "0", "--material-slot-index");

        var bridgeConfig = EnsureUe5EditorInspectionBridge(project);
        var request = new JsonObject
        {
            ["schemaVersion"] = "1.0.0",
            ["mode"] = "ue5_author_skeleton_edit",
            ["id"] = id,
            ["createdUtc"] = DateTimeOffset.UtcNow.ToString("O"),
            ["project"] = Path.GetFullPath(project),
            ["sourceAssetPath"] = sourcePath,
            ["targetAssetPath"] = targetPath,
            ["parentBone"] = Get(options, "parent-bone") ?? "Head",
            ["newBoneName"] = Get(options, "new-bone") ?? "CodexMeasuredBone",
            ["renamedBoneName"] = Get(options, "renamed-bone") ?? "CodexMeasuredBone_Edited",
            ["tipBoneName"] = Get(options, "tip-bone") ?? "CodexMeasuredBone_Tip",
            ["initialTranslation"] = initialTranslation,
            ["modifiedTranslation"] = modifiedTranslation,
            ["tipTranslation"] = tipTranslation,
            ["materialPath"] = materialPath,
            ["materialSlotIndex"] = materialSlotIndex,
            ["replaceExisting"] = Has(options, "replace-existing"),
            ["reportPath"] = reportPath,
            ["observationDir"] = observationDir,
            ["takeScreenshot"] = !Has(options, "no-screenshot"),
            ["syncContentBrowser"] = !Has(options, "no-sync"),
            ["openAssetEditor"] = !Has(options, "no-open"),
            ["arrangePreviewActors"] = !Has(options, "no-preview-actors"),
            ["bridge"] = bridgeConfig.DeepClone()
        };
        SaveJson(requestPath, request);

        var pendingRequestPath = WriteUe5EditorInspectionPendingRequest(project, requestPath);
        var hostDispatch = new JsonObject
        {
            ["requestPath"] = requestPath,
            ["reportPath"] = reportPath,
            ["pendingRequestPath"] = pendingRequestPath,
            ["configuredBridge"] = bridgeConfig.DeepClone()
        };

        var remoteDispatch = Has(options, "no-remote")
            ? new JsonObject
            {
                ["attempted"] = false,
                ["status"] = "skipped_by_option"
            }
            : TryRunUe5RemoteInspection(config, bridgeConfig, requestPath, id);
        hostDispatch["remoteDispatch"] = remoteDispatch.DeepClone();

        var remoteSent = string.Equals((string?)remoteDispatch["status"], "command_sent", StringComparison.OrdinalIgnoreCase);
        if (!remoteSent)
        {
            var runningEditors = FindRunningUe5EditorProcesses(editorExe, project);
            hostDispatch["runningEditorProcessesBeforeLaunch"] = BuildUe5EditorProcessReport(runningEditors);

            if (runningEditors.Count > 0)
            {
                if (!Has(options, "restart-editor"))
                {
                    var failure = BuildUe5EditorInspectionHostFailure(
                        "running_editor_not_remote_enabled",
                        "A matching Unreal Editor process is already open, but Python remote execution did not accept the skeleton-edit request. Re-run with --restart-editor to close that instance gracefully and reopen it with the persistent bridge.",
                        requestPath,
                        reportPath,
                        hostDispatch,
                        "ue5_author_skeleton_edit");
                    SaveJson(reportPath, failure);
                    return Fail($"UE5 skeleton edit is queued but the current editor is not controllable. Report: {reportPath}");
                }

                var closeResult = CloseRunningUe5EditorsForInspection(runningEditors, timeoutSeconds: 60);
                hostDispatch["restartEditorCloseResult"] = closeResult.DeepClone();
                if ((int?)closeResult["remainingProcessCount"] > 0)
                {
                    var failure = BuildUe5EditorInspectionHostFailure(
                        "running_editor_close_blocked",
                        "The matching Unreal Editor process did not close after a graceful close request. Resolve any visible save prompt in the editor, then re-run author-skeleton-edit.",
                        requestPath,
                        reportPath,
                        hostDispatch,
                        "ue5_author_skeleton_edit");
                    SaveJson(reportPath, failure);
                    return Fail($"UE5 editor did not close cleanly; it may be waiting on a visible prompt. Report: {reportPath}");
                }
            }

            if (Has(options, "no-launch"))
            {
                var failure = BuildUe5EditorInspectionHostFailure(
                    "launch_skipped",
                    "Remote execution was unavailable and --no-launch was specified, so the queued skeleton-edit request was not delivered to an editor.",
                    requestPath,
                    reportPath,
                    hostDispatch,
                    "ue5_author_skeleton_edit");
                SaveJson(reportPath, failure);
                return Fail($"UE5 skeleton edit request was queued but not launched. Report: {reportPath}");
            }

            var launchBootstrap = WriteUe5VisibleEditorBootstrap(id, bridgeConfig, requestPath, reportPath);
            hostDispatch["visibleEditorBootstrap"] = launchBootstrap;
            var launch = StartVisibleUe5Editor(editorExe, project, launchBootstrap);
            hostDispatch["visibleEditorLaunch"] = launch.DeepClone();
        }

        var report = WaitForJsonReport(reportPath, timeoutSeconds);
        if (report is null)
        {
            var failure = BuildUe5EditorInspectionHostFailure(
                "skeleton_edit_report_timeout",
                $"The visible UE5 editor did not write the skeleton-edit report within {timeoutSeconds} seconds.",
                requestPath,
                reportPath,
                hostDispatch,
                "ue5_author_skeleton_edit");
            SaveJson(reportPath, failure);
            return Fail($"Timed out waiting for UE5 skeleton edit report: {reportPath}");
        }

        report["hostDispatch"] = hostDispatch.DeepClone();
        SaveJson(reportPath, report);

        Console.WriteLine(reportPath);
        if (Has(options, "json"))
        {
            Console.WriteLine(report.ToJsonString(JsonOptions));
        }

        return string.Equals((string?)report["status"], "passed", StringComparison.OrdinalIgnoreCase) ? 0 : 1;
    }

    private static int AuthorMaterial(Dictionary<string, List<string>> options)
    {
        if (TryFailOnUnsupportedOptions(
            options,
            "author-material",
            [
                "path",
                "asset",
                "base-color",
                "roughness",
                "metallic",
                "emissive-color",
                "emissive-strength",
                "opacity",
                "opacity-mask",
                "blend-mode",
                "shading-model",
                "used-with-skeletal-mesh",
                "used-with-niagara-sprites",
                "used-with-niagara-mesh-particles",
                "niagara-sprites",
                "niagara-mesh-particles",
                "niagara-meshes",
                "skeletal-mesh",
                "skeletal-meshes",
                "base-color-texture",
                "base-color-function",
                "material-function",
                "normal-texture",
                "orm-texture",
                "packed-orm-texture",
                "world-position-offset",
                "graph",
                "graph-file",
                "graph-json",
                "replace-existing",
                "runtime",
                "timeout-seconds",
                "conflict",
                "json"
            ],
            out var unsupportedOptions))
        {
            return Fail(unsupportedOptions);
        }

        var assetPath = Get(options, "path") ?? Get(options, "asset");
        if (!IsGameAssetPath(assetPath))
        {
            return Fail("--path must be a /Game/... asset path.");
        }

        if (!TryLoadMaterialGraphOption(options, out var graph, out var graphError))
        {
            return Fail(graphError);
        }

        var operation = new JsonObject
        {
            ["operation"] = "create_material",
            ["asset_path"] = assetPath,
            ["replace_existing"] = Has(options, "replace-existing")
        };

        if (graph is not null)
        {
            if (UseCommandletAuthoringRuntime(options))
            {
                return Fail("material graph authoring requires --runtime editor; UE 5.7 commandlet-authored material graphs do not survive fresh reload.");
            }
            operation["graph"] = graph.DeepClone();
        }
        else
        {
            operation["base_color"] = ParseColorArray(Get(options, "base-color") ?? "0.8,0.8,0.8,1", "--base-color");
            operation["roughness"] = ParseDoubleOption(Get(options, "roughness") ?? "0.5", "--roughness");
            operation["metallic"] = ParseDoubleOption(Get(options, "metallic") ?? "0", "--metallic");
        }
        var hasOpacity = Get(options, "opacity") is string;
        var hasOpacityMask = Get(options, "opacity-mask") is string;
        if (hasOpacity && hasOpacityMask)
        {
            return Fail("--opacity and --opacity-mask are mutually exclusive.");
        }
        if (Get(options, "emissive-color") is string emissiveColor)
        {
            operation["emissive_color"] = ParseColorArray(emissiveColor, "--emissive-color");
        }
        if (Get(options, "emissive-strength") is string emissiveStrength)
        {
            operation["emissive_strength"] = ParseDoubleOption(emissiveStrength, "--emissive-strength");
        }
        if (Get(options, "opacity") is string opacity)
        {
            operation["opacity"] = ParseDoubleOption(opacity, "--opacity");
        }
        if (Get(options, "opacity-mask") is string opacityMask)
        {
            operation["opacity_mask"] = ParseDoubleOption(opacityMask, "--opacity-mask");
        }
        var blendMode = Get(options, "blend-mode");
        if (string.IsNullOrWhiteSpace(blendMode))
        {
            blendMode = hasOpacity ? "translucent" : hasOpacityMask ? "masked" : null;
        }
        if (!string.IsNullOrWhiteSpace(blendMode))
        {
            if (!IsSupportedBlendMode(blendMode))
            {
                return Fail("--blend-mode must be opaque, masked, translucent, or additive.");
            }
            if (hasOpacity
                && !string.Equals(blendMode, "translucent", StringComparison.OrdinalIgnoreCase)
                && !string.Equals(blendMode, "additive", StringComparison.OrdinalIgnoreCase))
            {
                return Fail("--opacity requires --blend-mode translucent or additive.");
            }
            if (hasOpacityMask && !string.Equals(blendMode, "masked", StringComparison.OrdinalIgnoreCase))
            {
                return Fail("--opacity-mask requires --blend-mode masked.");
            }
            operation["blend_mode"] = blendMode;
        }
        if (Get(options, "shading-model") is string shadingModel)
        {
            if (!IsSupportedMaterialShadingModel(shadingModel))
            {
                return Fail("--shading-model must be default-lit or unlit.");
            }
            operation["shading_model"] = shadingModel;
        }
        if (Has(options, "used-with-niagara-sprites") || Has(options, "niagara-sprites"))
        {
            operation["used_with_niagara_sprites"] = true;
        }
        if (Has(options, "used-with-niagara-mesh-particles") || Has(options, "niagara-mesh-particles") || Has(options, "niagara-meshes"))
        {
            operation["used_with_niagara_mesh_particles"] = true;
        }
        if (Has(options, "used-with-skeletal-mesh") || Has(options, "skeletal-mesh") || Has(options, "skeletal-meshes"))
        {
            operation["used_with_skeletal_mesh"] = true;
        }
        if (Get(options, "base-color-texture") is string baseColorTexture)
        {
            if (!IsGameAssetPath(baseColorTexture))
            {
                return Fail("--base-color-texture must be a /Game/... texture asset path.");
            }
            operation["base_color_texture"] = baseColorTexture;
        }
        if ((Get(options, "base-color-function") ?? Get(options, "material-function")) is string baseColorFunction)
        {
            if (!IsGameAssetPath(baseColorFunction))
            {
                return Fail("--base-color-function must be a /Game/... material function asset path.");
            }
            operation["base_color_function"] = baseColorFunction;
        }
        if (Get(options, "normal-texture") is string normalTexture)
        {
            if (!IsGameAssetPath(normalTexture))
            {
                return Fail("--normal-texture must be a /Game/... texture asset path.");
            }
            operation["normal_texture"] = normalTexture;
        }
        if ((Get(options, "orm-texture") ?? Get(options, "packed-orm-texture")) is string ormTexture)
        {
            if (!IsGameAssetPath(ormTexture))
            {
                return Fail("--orm-texture must be a /Game/... texture asset path.");
            }
            operation["orm_texture"] = ormTexture;
        }
        if (Get(options, "world-position-offset") is string worldPositionOffset)
        {
            operation["world_position_offset"] = ParseVector3Array(worldPositionOffset, "--world-position-offset");
        }
        if (UseCommandletAuthoringRuntime(options) && HasLiveEditorOnlyMaterialFields(operation))
        {
            return Fail("advanced material authoring fields require --runtime editor; UE 5.7 commandlet-authored material graphs do not survive fresh reload.");
        }

        var request = BaseRequest(options);
        request["operations"] = new JsonArray(operation);
        return UseCommandletAuthoringRuntime(options)
            ? RunAuthorAssetsWithFreshValidation(options, request, assetPath!)
            : RunLiveEditorAuthoringWithFreshValidation(options, request, assetPath!);
    }

    private static int AuthorMaterialFunction(Dictionary<string, List<string>> options)
    {
        if (TryFailOnUnsupportedOptions(
            options,
            "author-material-function",
            [
                "path",
                "asset",
                "kind",
                "function-kind",
                "tint",
                "scale",
                "base-color",
                "roughness",
                "metallic",
                "alpha",
                "replace-existing",
                "runtime",
                "timeout-seconds",
                "conflict",
                "json"
            ],
            out var unsupportedOptions))
        {
            return Fail(unsupportedOptions);
        }

        var assetPath = Get(options, "path") ?? Get(options, "asset");
        if (!IsGameAssetPath(assetPath))
        {
            return Fail("--path must be a /Game/... asset path.");
        }

        if (UseCommandletAuthoringRuntime(options))
        {
            return Fail("material function authoring requires --runtime editor; UE 5.7 commandlet validation does not expose material-function editor graph expressions reliably, even for stock engine functions.");
        }

        var kind = Get(options, "kind") ?? Get(options, "function-kind") ?? "default";
        if (!IsSupportedMaterialFunctionKind(kind))
        {
            return Fail("--kind must be default, material-layer, or material-layer-blend.");
        }

        var operation = new JsonObject
        {
            ["operation"] = "create_material_function",
            ["asset_path"] = assetPath,
            ["replace_existing"] = Has(options, "replace-existing"),
            ["function_kind"] = NormalizeMaterialFunctionKind(kind)
        };
        if (Get(options, "tint") is string tint)
        {
            operation["tint"] = ParseColorArray(tint, "--tint");
        }
        if (Get(options, "scale") is string scale)
        {
            operation["scale"] = ParseDoubleOption(scale, "--scale");
        }
        if (Get(options, "base-color") is string baseColor)
        {
            operation["base_color"] = ParseColorArray(baseColor, "--base-color");
        }
        if (Get(options, "roughness") is string roughness)
        {
            operation["roughness"] = ParseDoubleOption(roughness, "--roughness");
        }
        if (Get(options, "metallic") is string metallic)
        {
            operation["metallic"] = ParseDoubleOption(metallic, "--metallic");
        }
        if (Get(options, "alpha") is string alpha)
        {
            operation["alpha"] = ParseDoubleOption(alpha, "--alpha");
        }

        var request = BaseRequest(options);
        request["operations"] = new JsonArray(operation);
        return RunLiveEditorAuthoringWithFreshValidation(options, request, assetPath!);
    }

    private static int AuthorWidget(Dictionary<string, List<string>> options)
    {
        var assetPath = Get(options, "path") ?? Get(options, "asset");
        if (!IsGameAssetPath(assetPath))
        {
            return Fail("--path must be a /Game/... asset path.");
        }

        var operation = new JsonObject
        {
            ["operation"] = "create_widget_blueprint",
            ["asset_path"] = assetPath,
            ["replace_existing"] = Has(options, "replace-existing"),
            ["display_text"] = Get(options, "text") ?? "Codex UI Smoke",
            ["include_controller_buttons"] = Has(options, "with-controller-buttons") || Has(options, "controller-buttons"),
            ["include_menu_animation"] = Has(options, "with-menu-animation") || Has(options, "menu-animation") || Has(options, "with-animated-state"),
            ["primary_label"] = Get(options, "primary-label") ?? "Accept",
            ["secondary_label"] = Get(options, "secondary-label") ?? "Back"
        };

        var request = BaseRequest(options);
        request["operations"] = new JsonArray(operation);
        return RunAuthorAssetsWithFreshValidation(options, request, assetPath!);
    }

    private static int AuthorNiagaraSystem(Dictionary<string, List<string>> options)
    {
        var assetPath = Get(options, "path") ?? Get(options, "asset");
        if (!IsGameAssetPath(assetPath))
        {
            return Fail("--path must be a /Game/... asset path.");
        }
        var emitterMode = Get(options, "emitter-mode") ?? "empty";
        if (!string.Equals(emitterMode, "default-sprite", StringComparison.OrdinalIgnoreCase)
            && !string.Equals(emitterMode, "stateless-sprite", StringComparison.OrdinalIgnoreCase)
            && !string.Equals(emitterMode, "template", StringComparison.OrdinalIgnoreCase)
            && !string.Equals(emitterMode, "magenta-fire-trail", StringComparison.OrdinalIgnoreCase)
            && !string.Equals(emitterMode, "magenta-fire-sparks", StringComparison.OrdinalIgnoreCase)
            && !string.Equals(emitterMode, "codex-magenta-fire-trail", StringComparison.OrdinalIgnoreCase)
            && !string.Equals(emitterMode, "magenta-fire-trail-mesh", StringComparison.OrdinalIgnoreCase)
            && !string.Equals(emitterMode, "magenta-fire-sparks-mesh", StringComparison.OrdinalIgnoreCase)
            && !string.Equals(emitterMode, "codex-magenta-fire-trail-mesh", StringComparison.OrdinalIgnoreCase)
            && !string.Equals(emitterMode, "empty", StringComparison.OrdinalIgnoreCase))
        {
            return Fail("--emitter-mode must be magenta-fire-trail, magenta-fire-trail-mesh, default-sprite, stateless-sprite, template, or empty.");
        }
        var isMeshFireTrail = string.Equals(emitterMode, "magenta-fire-trail-mesh", StringComparison.OrdinalIgnoreCase)
            || string.Equals(emitterMode, "magenta-fire-sparks-mesh", StringComparison.OrdinalIgnoreCase)
            || string.Equals(emitterMode, "codex-magenta-fire-trail-mesh", StringComparison.OrdinalIgnoreCase);
        var flameMesh = Get(options, "flame-mesh") ?? Get(options, "flame-static-mesh");
        var sparkMesh = Get(options, "spark-mesh") ?? Get(options, "spark-static-mesh");
        if (isMeshFireTrail)
        {
            if (!IsGameAssetPath(flameMesh))
            {
                return Fail("--flame-mesh is required for magenta-fire-trail-mesh and must be a /Game/... static mesh asset path.");
            }
            if (!IsGameAssetPath(sparkMesh))
            {
                return Fail("--spark-mesh is required for magenta-fire-trail-mesh and must be a /Game/... static mesh asset path.");
            }
        }

        var operation = new JsonObject
        {
            ["operation"] = "create_niagara_system",
            ["asset_path"] = assetPath,
            ["replace_existing"] = Has(options, "replace-existing"),
            ["emitter_mode"] = emitterMode,
            ["emitter_name"] = Get(options, "emitter-name") ?? "CodexSprite",
            ["emitter_template"] = Get(options, "emitter-template") ?? "/Niagara/DefaultAssets/Templates/Emitters/Fountain.Fountain",
            ["renderer_material"] = Get(options, "renderer-material") ?? "",
            ["flame_mesh"] = flameMesh ?? "",
            ["spark_mesh"] = sparkMesh ?? ""
        };

        var runtime = Get(options, "runtime");
        if (!string.IsNullOrWhiteSpace(runtime)
            && !string.Equals(runtime, "commandlet", StringComparison.OrdinalIgnoreCase)
            && !string.Equals(runtime, "editor", StringComparison.OrdinalIgnoreCase)
            && !string.Equals(runtime, "live", StringComparison.OrdinalIgnoreCase)
            && !string.Equals(runtime, "live-editor", StringComparison.OrdinalIgnoreCase))
        {
            return Fail("--runtime must be commandlet or editor.");
        }

        var isNonEmptyMode = !string.Equals(emitterMode, "empty", StringComparison.OrdinalIgnoreCase);
        var useLiveEditorRuntime = string.Equals(runtime, "editor", StringComparison.OrdinalIgnoreCase)
            || string.Equals(runtime, "live", StringComparison.OrdinalIgnoreCase)
            || string.Equals(runtime, "live-editor", StringComparison.OrdinalIgnoreCase)
            || (string.IsNullOrWhiteSpace(runtime) && isNonEmptyMode);

        var request = BaseRequest(options);
        request["operations"] = new JsonArray(operation);
        return useLiveEditorRuntime
            ? RunLiveEditorAuthoringWithFreshValidation(options, request, assetPath!)
            : RunAuthorAssetsWithFreshValidation(options, request, assetPath!);
    }

    private static int AuthorControlRig(Dictionary<string, List<string>> options)
    {
        var assetPath = Get(options, "path") ?? Get(options, "asset");
        if (!IsGameAssetPath(assetPath))
        {
            return Fail("--path must be a /Game/... asset path.");
        }

        var source = Get(options, "source") ?? Get(options, "source-asset");
        if (!string.IsNullOrWhiteSpace(source) && !IsGameAssetPath(source))
        {
            return Fail("--source must be a /Game/... skeletal mesh or skeleton asset path.");
        }

        var controlFixture = Get(options, "control-fixture");
        var includeControls = Has(options, "include-controls") || !string.IsNullOrWhiteSpace(controlFixture);
        if (!string.IsNullOrWhiteSpace(controlFixture))
        {
            controlFixture = controlFixture.Trim().ToLowerInvariant();
            if (controlFixture is not ("source-fk-control" or "source_fk_control" or "basic-fk" or "fk-control"))
            {
                return Fail("--control-fixture must be source-fk-control.");
            }
        }
        if (includeControls && string.IsNullOrWhiteSpace(source))
        {
            return Fail("--source is required when --include-controls is used.");
        }
        if (includeControls && Has(options, "modular"))
        {
            return Fail("--include-controls is currently supported only for non-modular Control Rig Blueprints.");
        }

        var controlShapeName = Get(options, "control-shape-name") ?? Get(options, "shape-name");
        var controlShapeTranslation = Get(options, "control-shape-translation") ?? Get(options, "shape-translation");
        var controlShapeRotation = Get(options, "control-shape-rotation") ?? Get(options, "shape-rotation");
        var controlShapeScale = Get(options, "control-shape-scale") ?? Get(options, "shape-scale");
        var hasControlShapeOptions = !string.IsNullOrWhiteSpace(controlShapeName)
            || !string.IsNullOrWhiteSpace(controlShapeTranslation)
            || !string.IsNullOrWhiteSpace(controlShapeRotation)
            || !string.IsNullOrWhiteSpace(controlShapeScale);
        if (hasControlShapeOptions && !includeControls)
        {
            return Fail("--control-shape-* options require --include-controls.");
        }

        var solveMode = Get(options, "solve-mode");
        JsonArray? translation = null;
        double? vehicleWheelRadius = null;
        double? vehicleDriveDistance = null;
        double? vehicleSteerDegrees = null;
        if (!string.IsNullOrWhiteSpace(solveMode))
        {
            solveMode = solveMode.Trim().ToLowerInvariant();
            if (solveMode is not ("root-translation" or "bone-translation" or "vehicle-wheel-spin-steer" or "vehicle_wheel_spin_steer"))
            {
                return Fail("--solve-mode must be root-translation, bone-translation, or vehicle-wheel-spin-steer.");
            }
            if (string.IsNullOrWhiteSpace(source))
            {
                return Fail("--source is required when --solve-mode is used so validation can build an expected frame.");
            }
            if (solveMode is "root-translation" or "bone-translation")
            {
                var translationText = Get(options, "translation") ?? Get(options, "translation-offset");
                if (string.IsNullOrWhiteSpace(translationText))
                {
                    return Fail("--translation must be provided as x,y,z when --solve-mode root-translation or bone-translation is used.");
                }
                translation = ParseVector3Array(translationText, "--translation");
            }
            else
            {
                solveMode = "vehicle-wheel-spin-steer";
                vehicleWheelRadius = ParseDoubleOption(Get(options, "wheel-radius") ?? Get(options, "vehicle-wheel-radius") ?? "34", "--wheel-radius");
                vehicleDriveDistance = ParseDoubleOption(Get(options, "drive-distance") ?? Get(options, "vehicle-drive-distance") ?? "150", "--drive-distance");
                vehicleSteerDegrees = ParseDoubleOption(Get(options, "steer-degrees") ?? Get(options, "vehicle-steer-degrees") ?? "28", "--steer-degrees");
                if (vehicleWheelRadius <= 0.0)
                {
                    return Fail("--wheel-radius must be positive for vehicle-wheel-spin-steer.");
                }
                if (Math.Abs(vehicleDriveDistance.Value) < 0.001)
                {
                    return Fail("--drive-distance must be non-zero for vehicle-wheel-spin-steer.");
                }
                if (vehicleSteerDegrees < -75.0 || vehicleSteerDegrees > 75.0)
                {
                    return Fail("--steer-degrees must be between -75 and 75 for vehicle-wheel-spin-steer.");
                }
            }
        }

        var operation = new JsonObject
        {
            ["operation"] = "create_control_rig_blueprint",
            ["asset_path"] = assetPath,
            ["replace_existing"] = Has(options, "replace-existing"),
            ["modular"] = Has(options, "modular")
        };
        if (!string.IsNullOrWhiteSpace(source))
        {
            operation["source_asset"] = source;
        }
        if (includeControls)
        {
            operation["include_controls"] = true;
            var controlTargetBone = Get(options, "control-target-bone") ?? Get(options, "control-bone");
            if (!string.IsNullOrWhiteSpace(controlTargetBone))
            {
                operation["control_target_bone"] = controlTargetBone.Trim();
            }
            if (!string.IsNullOrWhiteSpace(controlShapeName))
            {
                operation["control_shape_name"] = controlShapeName.Trim();
            }
            if (!string.IsNullOrWhiteSpace(controlShapeTranslation))
            {
                operation["control_shape_translation"] = ParseVector3Array(controlShapeTranslation, "--control-shape-translation");
            }
            if (!string.IsNullOrWhiteSpace(controlShapeRotation))
            {
                operation["control_shape_rotation"] = ParseVector3Array(controlShapeRotation, "--control-shape-rotation");
            }
            if (!string.IsNullOrWhiteSpace(controlShapeScale))
            {
                operation["control_shape_scale"] = ParseVector3Array(
                    controlShapeScale,
                    "--control-shape-scale",
                    value => value > 0.0,
                    "components must be positive");
            }
        }
        if (!string.IsNullOrWhiteSpace(solveMode))
        {
            operation["solve_mode"] = solveMode;
            if (translation is not null)
            {
                operation["translation_offset"] = translation;
                operation["propagate_to_children"] = !Has(options, "no-propagate-to-children");
                var targetBone = Get(options, "target-bone") ?? Get(options, "bone");
                if (!string.IsNullOrWhiteSpace(targetBone))
                {
                    operation["target_bone"] = targetBone;
                }
            }
            if (vehicleWheelRadius.HasValue && vehicleDriveDistance.HasValue && vehicleSteerDegrees.HasValue)
            {
                operation["vehicle_wheel_radius"] = vehicleWheelRadius.Value;
                operation["vehicle_drive_distance"] = vehicleDriveDistance.Value;
                operation["vehicle_steer_degrees"] = vehicleSteerDegrees.Value;
            }
        }

        var request = BaseRequest(options);
        request["operations"] = new JsonArray(operation);
        return RunAuthorAssetsWithFreshValidation(options, request, assetPath!);
    }

    private static int AuthorMaterialInstance(Dictionary<string, List<string>> options)
    {
        if (TryFailOnUnsupportedOptions(
            options,
            "author-material-instance",
            [
                "path",
                "asset",
                "parent",
                "base-color",
                "roughness",
                "metallic",
                "emissive-color",
                "opacity",
                "opacity-mask",
                "orm-texture",
                "packed-orm-texture",
                "world-position-offset",
                "scalar",
                "vector",
                "texture",
                "replace-existing",
                "runtime",
                "timeout-seconds",
                "conflict",
                "json"
            ],
            out var unsupportedOptions))
        {
            return Fail(unsupportedOptions);
        }

        var assetPath = Get(options, "path") ?? Get(options, "asset");
        if (!IsGameAssetPath(assetPath))
        {
            return Fail("--path must be a /Game/... asset path.");
        }

        var parent = Get(options, "parent");
        if (!IsGameAssetPath(parent))
        {
            return Fail("--parent must be a /Game/... material asset path.");
        }

        var scalarParameters = ParseScalarParameterMap(options);
        var vectorParameters = ParseVectorParameterMap(options);
        var textureParameters = ParseTextureParameterMap(options);
        if (Get(options, "roughness") is string roughness)
        {
            scalarParameters["Roughness"] = ParseDoubleOption(roughness, "--roughness");
        }
        if (Get(options, "metallic") is string metallic)
        {
            scalarParameters["Metallic"] = ParseDoubleOption(metallic, "--metallic");
        }
        if (Get(options, "base-color") is string baseColor)
        {
            vectorParameters["BaseColor"] = ParseColorArray(baseColor, "--base-color");
        }
        if (Get(options, "emissive-color") is string emissiveColor)
        {
            vectorParameters["EmissiveColor"] = ParseColorArray(emissiveColor, "--emissive-color");
        }
        if (Get(options, "opacity") is string opacity)
        {
            scalarParameters["Opacity"] = ParseDoubleOption(opacity, "--opacity");
        }
        if (Get(options, "opacity-mask") is string opacityMask)
        {
            scalarParameters["OpacityMask"] = ParseDoubleOption(opacityMask, "--opacity-mask");
        }
        JsonArray? worldPositionOffsetOverride = null;
        if (Get(options, "world-position-offset") is string worldPositionOffset)
        {
            worldPositionOffsetOverride = ParseVector3Array(worldPositionOffset, "--world-position-offset");
        }
        if ((Get(options, "orm-texture") ?? Get(options, "packed-orm-texture")) is string ormTexture)
        {
            if (!IsGameAssetPath(ormTexture))
            {
                return Fail("--orm-texture must be a /Game/... texture asset path.");
            }
            textureParameters["OrmTexture"] = ormTexture;
        }

        var operation = new JsonObject
        {
            ["operation"] = "create_material_instance",
            ["asset_path"] = assetPath,
            ["parent"] = parent,
            ["replace_existing"] = Has(options, "replace-existing"),
            ["scalar_parameters"] = scalarParameters,
            ["vector_parameters"] = vectorParameters,
            ["texture_parameters"] = textureParameters
        };
        if (worldPositionOffsetOverride is not null)
        {
            operation["world_position_offset"] = worldPositionOffsetOverride;
        }

        var request = BaseRequest(options);
        request["operations"] = new JsonArray(operation);
        return UseCommandletAuthoringRuntime(options)
            ? RunAuthorAssetsWithFreshValidation(options, request, assetPath!)
            : RunLiveEditorAuthoringWithFreshValidation(options, request, assetPath!);
    }

    private static int RepairStaticMesh(Dictionary<string, List<string>> options)
    {
        var assetPath = Get(options, "asset") ?? Get(options, "path");
        if (!IsGameAssetPath(assetPath))
        {
            return Fail("--asset must be a /Game/... static mesh asset path.");
        }

        var operation = new JsonObject
        {
            ["operation"] = "repair_static_mesh",
            ["asset_path"] = assetPath,
            ["clear_simple_collision"] = Has(options, "clear-simple-collision"),
            ["add_box_collision"] = Has(options, "add-box-collision"),
            ["generate_lightmap_uvs"] = Has(options, "generate-lightmap-uvs")
        };
        if (Get(options, "collision-complexity") is string collisionComplexity)
        {
            operation["collision_complexity"] = collisionComplexity;
        }
        if (Get(options, "lightmap-coordinate-index") is string lightmapCoordinateIndex)
        {
            operation["lightmap_coordinate_index"] = ParseIntOption(lightmapCoordinateIndex, "--lightmap-coordinate-index");
        }
        if (Get(options, "lightmap-resolution") is string lightmapResolution)
        {
            operation["lightmap_resolution"] = ParseIntOption(lightmapResolution, "--lightmap-resolution");
        }
        if (Get(options, "lod-count") is string lodCount)
        {
            var parsedLodCount = ParseIntOption(lodCount, "--lod-count");
            if (parsedLodCount <= 0)
            {
                return Fail("--lod-count must be positive.");
            }
            operation["lod_count"] = parsedLodCount;
        }
        if (Get(options, "lod-percent-triangles") is string lodPercentTriangles)
        {
            operation["lod_percent_triangles"] = ParseDoubleArrayOption(lodPercentTriangles, "--lod-percent-triangles", value => value > 0.0 && value <= 1.0, "values must be > 0 and <= 1");
        }
        if ((Get(options, "lod-screen-sizes") ?? Get(options, "lod-screen-size")) is string lodScreenSizes)
        {
            operation["lod_screen_sizes"] = ParseDoubleArrayOption(lodScreenSizes, "--lod-screen-sizes", value => value >= 0.0 && value <= 1.0, "values must be >= 0 and <= 1");
        }
        if (Get(options, "auto-compute-lod-screen-size") is string autoComputeLodScreenSize)
        {
            operation["auto_compute_lod_screen_size"] = ParseBoolOption(autoComputeLodScreenSize, "--auto-compute-lod-screen-size");
        }

        var request = BaseRequest(options);
        request["operations"] = new JsonArray(operation);
        return RunRepairAssetsWithFreshValidation(options, request, assetPath!);
    }

    private static int RepairTexture(Dictionary<string, List<string>> options)
    {
        var assetPath = Get(options, "asset") ?? Get(options, "path");
        if (!IsGameAssetPath(assetPath))
        {
            return Fail("--asset must be a /Game/... texture asset path.");
        }

        var operation = new JsonObject
        {
            ["operation"] = "repair_texture",
            ["asset_path"] = assetPath,
            ["normal_map"] = Has(options, "normal-map")
        };

        if (Get(options, "srgb") is string srgb)
        {
            operation["srgb"] = ParseBoolOption(srgb, "--srgb");
        }
        if (Get(options, "compression") is string compression)
        {
            operation["compression"] = compression;
        }
        if ((Get(options, "lod-group") ?? Get(options, "texture-group")) is string lodGroup)
        {
            operation["lod_group"] = lodGroup;
        }
        if ((Get(options, "mip-gen-settings") ?? Get(options, "mipgen")) is string mipGenSettings)
        {
            operation["mip_gen_settings"] = mipGenSettings;
        }

        if (!Has(options, "normal-map")
            && !operation.ContainsKey("srgb")
            && !operation.ContainsKey("compression")
            && !operation.ContainsKey("lod_group")
            && !operation.ContainsKey("mip_gen_settings"))
        {
            return Fail("repair-texture requested no supported repair actions.");
        }

        var request = BaseRequest(options);
        request["operations"] = new JsonArray(operation);
        return RunRepairAssetsWithFreshValidation(options, request, assetPath!);
    }

    private static int RepairAudio(Dictionary<string, List<string>> options)
    {
        var assetPath = Get(options, "asset") ?? Get(options, "path");
        if (!IsGameAssetPath(assetPath))
        {
            return Fail("--asset must be a /Game/... SoundWave asset path.");
        }

        var operation = new JsonObject
        {
            ["operation"] = "repair_audio",
            ["asset_path"] = assetPath
        };

        if (Get(options, "looping") is string looping)
        {
            operation["looping"] = ParseBoolOption(looping, "--looping");
        }
        if (Get(options, "attenuation-enabled") is string attenuationEnabled)
        {
            operation["attenuation_enabled"] = ParseBoolOption(attenuationEnabled, "--attenuation-enabled");
        }
        if ((Get(options, "attenuation-path") ?? Get(options, "sound-attenuation")) is string attenuationPath)
        {
            if (!IsGameAssetPath(attenuationPath))
            {
                return Fail("--attenuation-path must be a /Game/... SoundAttenuation asset path.");
            }
            operation["attenuation_path"] = attenuationPath;
        }
        if ((Get(options, "attenuation-radius") ?? Get(options, "radius")) is string attenuationRadius)
        {
            var parsed = ParseDoubleOption(attenuationRadius, "--attenuation-radius");
            if (parsed < 0.0)
            {
                return Fail("--attenuation-radius must be non-negative.");
            }
            operation["attenuation_radius"] = parsed;
        }
        if ((Get(options, "attenuation-falloff") ?? Get(options, "falloff-distance") ?? Get(options, "falloff")) is string attenuationFalloff)
        {
            var parsed = ParseDoubleOption(attenuationFalloff, "--attenuation-falloff");
            if (parsed < 0.0)
            {
                return Fail("--attenuation-falloff must be non-negative.");
            }
            operation["attenuation_falloff"] = parsed;
        }
        if ((Get(options, "spatialization") ?? Get(options, "spatialize")) is string spatialization)
        {
            operation["spatialization"] = ParseBoolOption(spatialization, "--spatialization");
        }
        if (Get(options, "concurrency-enabled") is string concurrencyEnabled)
        {
            operation["concurrency_enabled"] = ParseBoolOption(concurrencyEnabled, "--concurrency-enabled");
        }
        if ((Get(options, "concurrency-path") ?? Get(options, "sound-concurrency")) is string concurrencyPath)
        {
            if (!IsGameAssetPath(concurrencyPath))
            {
                return Fail("--concurrency-path must be a /Game/... SoundConcurrency asset path.");
            }
            operation["concurrency_path"] = concurrencyPath;
        }
        if ((Get(options, "max-concurrent") ?? Get(options, "max-count")) is string maxConcurrent)
        {
            var parsed = ParseIntOption(maxConcurrent, "--max-concurrent");
            if (parsed <= 0)
            {
                return Fail("--max-concurrent must be positive.");
            }
            operation["max_concurrent"] = parsed;
        }
        if ((Get(options, "resolution-rule") ?? Get(options, "concurrency-resolution-rule") ?? Get(options, "concurrency-resolution")) is string resolutionRule)
        {
            operation["resolution_rule"] = resolutionRule;
        }
        if (Get(options, "virtualization-mode") is string virtualizationMode)
        {
            operation["virtualization_mode"] = virtualizationMode;
        }

        if (!operation.ContainsKey("looping")
            && !operation.ContainsKey("attenuation_enabled")
            && !operation.ContainsKey("attenuation_path")
            && !operation.ContainsKey("attenuation_radius")
            && !operation.ContainsKey("attenuation_falloff")
            && !operation.ContainsKey("spatialization")
            && !operation.ContainsKey("concurrency_enabled")
            && !operation.ContainsKey("concurrency_path")
            && !operation.ContainsKey("max_concurrent")
            && !operation.ContainsKey("resolution_rule")
            && !operation.ContainsKey("virtualization_mode"))
        {
            return Fail("repair-audio requested no supported repair actions.");
        }

        var request = BaseRequest(options);
        request["operations"] = new JsonArray(operation);
        return RunRepairAssetsWithFreshValidation(options, request, assetPath!);
    }

    private static bool IsSupportedBlendMode(string value)
        => string.Equals(value, "opaque", StringComparison.OrdinalIgnoreCase)
            || string.Equals(value, "masked", StringComparison.OrdinalIgnoreCase)
            || string.Equals(value, "translucent", StringComparison.OrdinalIgnoreCase)
            || string.Equals(value, "additive", StringComparison.OrdinalIgnoreCase);

    private static bool IsSupportedMaterialShadingModel(string value)
        => string.Equals(value, "default-lit", StringComparison.OrdinalIgnoreCase)
            || string.Equals(value, "default_lit", StringComparison.OrdinalIgnoreCase)
            || string.Equals(value, "lit", StringComparison.OrdinalIgnoreCase)
            || string.Equals(value, "unlit", StringComparison.OrdinalIgnoreCase);

    private static bool IsSupportedMaterialFunctionKind(string value)
        => NormalizeMaterialFunctionKind(value) is "default" or "material-layer" or "material-layer-blend";

    private static string NormalizeMaterialFunctionKind(string value)
    {
        var normalized = value.Trim().ToLowerInvariant().Replace("_", "-");
        return normalized switch
        {
            "" or "regular" or "function" => "default",
            "layer" => "material-layer",
            "blend" or "layer-blend" => "material-layer-blend",
            _ => normalized
        };
    }

    private static int RunAuthorAssetsWithFreshValidation(Dictionary<string, List<string>> options, JsonObject request, string assetPath)
        => RunEditAssetsWithFreshValidation("AuthorAssets", options, request, assetPath);

    private static int RunRepairAssetsWithFreshValidation(Dictionary<string, List<string>> options, JsonObject request, string assetPath)
        => RunEditAssetsWithFreshValidation("RepairAssets", options, request, assetPath);

    private static bool UseCommandletAuthoringRuntime(Dictionary<string, List<string>> options)
        => string.Equals(Get(options, "runtime"), "commandlet", StringComparison.OrdinalIgnoreCase);

    private static bool HasLiveEditorOnlyMaterialFields(JsonObject operation)
        => operation.ContainsKey("base_color_texture")
           || operation.ContainsKey("normal_texture")
           || operation.ContainsKey("orm_texture")
           || operation.ContainsKey("emissive_color")
           || operation.ContainsKey("opacity")
           || operation.ContainsKey("opacity_mask")
           || operation.ContainsKey("blend_mode")
           || operation.ContainsKey("base_color_function")
           || operation.ContainsKey("graph")
           || operation.ContainsKey("world_position_offset");

    private static bool TryLoadMaterialGraphOption(Dictionary<string, List<string>> options, out JsonObject? graph, out string error)
    {
        graph = null;
        error = string.Empty;

        var graphFile = Get(options, "graph-file") ?? Get(options, "graph");
        var graphJson = Get(options, "graph-json");
        if (string.IsNullOrWhiteSpace(graphFile) && string.IsNullOrWhiteSpace(graphJson))
        {
            return true;
        }
        if (!string.IsNullOrWhiteSpace(graphFile) && !string.IsNullOrWhiteSpace(graphJson))
        {
            error = "Use only one of --graph-file/--graph or --graph-json.";
            return false;
        }

        string graphText;
        if (!string.IsNullOrWhiteSpace(graphFile))
        {
            if (!File.Exists(graphFile))
            {
                error = $"--graph-file not found: {graphFile}";
                return false;
            }
            graphText = File.ReadAllText(graphFile, Encoding.UTF8);
        }
        else
        {
            graphText = graphJson!;
        }

        JsonNode? parsed;
        try
        {
            parsed = JsonNode.Parse(graphText);
        }
        catch (JsonException ex)
        {
            error = $"material graph JSON is invalid: {ex.Message}";
            return false;
        }

        if (parsed is not JsonObject parsedGraph)
        {
            error = "material graph JSON must be an object.";
            return false;
        }
        if (!ValidateMaterialGraphSchema(parsedGraph, out error))
        {
            return false;
        }

        graph = parsedGraph;
        return true;
    }

    private static bool ValidateMaterialGraphSchema(JsonObject graph, out string error)
    {
        error = string.Empty;
        if (graph["nodes"] is not JsonArray nodes || nodes.Count == 0)
        {
            error = "material graph requires a non-empty nodes array.";
            return false;
        }

        var ids = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        foreach (var node in nodes)
        {
            if (node is not JsonObject nodeObject)
            {
                error = "material graph nodes must be objects.";
                return false;
            }
            var id = ((string?)nodeObject["id"])?.Trim();
            if (string.IsNullOrWhiteSpace(id))
            {
                error = "material graph node id is required.";
                return false;
            }
            if (!ids.Add(id))
            {
                error = $"material graph node id is duplicated: {id}";
                return false;
            }
            if (string.IsNullOrWhiteSpace((string?)nodeObject["type"]))
            {
                error = $"material graph node '{id}' requires type.";
                return false;
            }
            if (nodeObject["properties"] is not null && nodeObject["properties"] is not JsonObject)
            {
                error = $"material graph node '{id}' properties must be an object.";
                return false;
            }
            if (IsMaterialAttributeLayersNodeType((string?)nodeObject["type"]))
            {
                if (!ValidateMaterialAttributeLayersNode(nodeObject, id, out error))
                {
                    return false;
                }
            }
        }

        var layerStackNodeIds = nodes
            .OfType<JsonObject>()
            .Where(node => IsMaterialAttributeLayersNodeType((string?)node["type"]))
            .Select(node => ((string?)node["id"])?.Trim())
            .Where(id => !string.IsNullOrWhiteSpace(id))
            .ToHashSet(StringComparer.OrdinalIgnoreCase);

        var connectionsNode = graph["connections"] ?? graph["edges"];
        if (connectionsNode is null)
        {
            if (layerStackNodeIds.Count > 0)
            {
                error = $"material graph layer-stack node '{layerStackNodeIds.First()}' must connect to root MaterialAttributes.";
                return false;
            }
            return true;
        }
        if (connectionsNode is not JsonArray connections)
        {
            error = "material graph connections must be an array.";
            return false;
        }

        foreach (var connection in connections)
        {
            if (connection is not JsonObject edge)
            {
                error = "material graph connections must be objects.";
                return false;
            }
            var from = ((string?)edge["from"])?.Trim();
            var to = ((string?)edge["to"])?.Trim();
            var input = ((string?)edge["input"])?.Trim();
            if (string.IsNullOrWhiteSpace(from) || !ids.Contains(from))
            {
                error = $"material graph connection references unknown from node: {from}";
                return false;
            }
            if (string.IsNullOrWhiteSpace(to))
            {
                error = "material graph connection requires to.";
                return false;
            }
            if (!string.Equals(to, "root", StringComparison.OrdinalIgnoreCase) && !ids.Contains(to))
            {
                error = $"material graph connection references unknown to node: {to}";
                return false;
            }
            if (string.IsNullOrWhiteSpace(input))
            {
                error = $"material graph connection from '{from}' to '{to}' requires input.";
                return false;
            }
        }

        if (layerStackNodeIds.Count > 0)
        {
            foreach (var nodeId in layerStackNodeIds)
            {
                var rootConnection = connections
                    .OfType<JsonObject>()
                    .Any(edge =>
                        string.Equals(((string?)edge["from"])?.Trim(), nodeId, StringComparison.OrdinalIgnoreCase)
                        && string.Equals(((string?)edge["to"])?.Trim(), "root", StringComparison.OrdinalIgnoreCase)
                        && IsMaterialAttributesInput((string?)edge["input"]));
                if (!rootConnection)
                {
                    error = $"material graph layer-stack node '{nodeId}' must connect to root MaterialAttributes.";
                    return false;
                }
            }
        }

        return true;
    }

    private static bool ValidateMaterialAttributeLayersNode(JsonObject nodeObject, string nodeId, out string error)
    {
        error = string.Empty;
        var layerSource = nodeObject["properties"] as JsonObject ?? nodeObject;
        if (!TryGetJsonArray(layerSource, ["layers", "layer_functions"], out var layers) || layers.Count < 2)
        {
            error = $"material graph layer-stack node '{nodeId}' requires at least two layer functions.";
            return false;
        }
        if (!TryGetJsonArray(layerSource, ["blends", "blend_functions"], out var blends))
        {
            error = $"material graph layer-stack node '{nodeId}' requires blend functions.";
            return false;
        }
        if (blends.Count != layers.Count - 1)
        {
            error = $"material graph layer-stack node '{nodeId}' requires exactly layers - 1 blend functions.";
            return false;
        }

        foreach (var layer in layers)
        {
            if (layer is not JsonValue layerValue
                || !layerValue.TryGetValue<string>(out var layerPath)
                || !IsGameAssetPath(layerPath))
            {
                error = $"material graph layer-stack node '{nodeId}' layers must be /Game/... material-layer function paths.";
                return false;
            }
        }
        foreach (var blend in blends)
        {
            if (blend is not JsonValue blendValue
                || !blendValue.TryGetValue<string>(out var blendPath)
                || !IsGameAssetPath(blendPath))
            {
                error = $"material graph layer-stack node '{nodeId}' blends must be /Game/... material-layer-blend function paths.";
                return false;
            }
        }

        return true;
    }

    private static bool TryGetJsonArray(JsonObject source, string[] names, out JsonArray array)
    {
        foreach (var name in names)
        {
            if (source[name] is JsonArray candidate)
            {
                array = candidate;
                return true;
            }
        }
        array = [];
        return false;
    }

    private static bool IsMaterialAttributeLayersNodeType(string? value)
    {
        var normalized = NormalizeMaterialGraphToken(value);
        return normalized is "materialattributelayers" or "materialexpressionmaterialattributelayers" or "layerstack" or "materiallayerstack";
    }

    private static bool IsMaterialAttributesInput(string? value)
        => NormalizeMaterialGraphToken(value) is "materialattributes" or "mpmaterialattributes";

    private static string NormalizeMaterialGraphToken(string? value)
        => string.IsNullOrWhiteSpace(value)
            ? string.Empty
            : Regex.Replace(value.Trim().ToLowerInvariant(), "[^a-z0-9]", string.Empty);

    private static bool TryFailOnUnsupportedOptions(
        Dictionary<string, List<string>> options,
        string command,
        IEnumerable<string> supportedOptions,
        out string message)
    {
        var supported = new HashSet<string>(supportedOptions, StringComparer.OrdinalIgnoreCase);
        var unsupported = options.Keys
            .Where(key => !string.Equals(key, "_", StringComparison.OrdinalIgnoreCase) && !supported.Contains(key))
            .OrderBy(key => key, StringComparer.OrdinalIgnoreCase)
            .ToArray();
        if (unsupported.Length == 0)
        {
            message = string.Empty;
            return false;
        }

        message = $"unsupported option(s) for {command}: {string.Join(", ", unsupported.Select(static key => $"--{key}"))}";
        return true;
    }

}
