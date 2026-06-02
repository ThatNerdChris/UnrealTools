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
    private static readonly JsonSerializerOptions JsonOptions = new()
    {
        WriteIndented = true
    };

    private static readonly Encoding Utf8NoBom = new UTF8Encoding(encoderShouldEmitUTF8Identifier: false);

    private const string UefnStartupScriptConfigCommand = "import codex_uefn_verify_startup";
    private const string UefnBridgeConfigStampFileName = "codex_uefn_verify_config_stamp.json";
    private const int UefnHttpVerificationBridgeDefaultPort = 8876;
    private const int UefnHttpVerificationBridgeMaxPort = 8886;
    private const string UefnPythonRemoteExecutionMulticastGroupEndpoint = "239.0.0.1:6766";
    private const string UefnPythonRemoteExecutionMulticastBindAddress = "127.0.0.1";
    private const int UefnPythonRemoteExecutionMulticastPort = 6766;
    private const string Ue5EditorInspectionBridgeScriptName = "codex_ue5_editor_bridge.py";
    private const string UefnCmdLinkDefaultPipeName = "UnrealEngine-CLI";
    private const string UefnCmdLinkUnknownBaselineCommand = "CodexDefinitelyUnknownCommandForBaseline";
    private const string UefnValkyrieEditorConfigSection = "[/Script/ValkyrieEditor.ValkyrieEditorConfig]";
    private const string UefnValkyrieLocalPythonPerProjectKey = "EnablePythonLocallyPerProject";
    private const string UefnValkyrieRestrictiveModeKey = "bValkyrieRestrictiveMode";
    private const string UefnValkyrieSaveRestrictiveModeKey = "bSaveValkyrieRestrictiveMode";
    private const string UefnPythonScriptPluginUserSettingsSection = "[/Script/PythonScriptPlugin.PythonScriptPluginUserSettings]";
    private const string UefnConsoleVariablesSection = "[ConsoleVariables]";
    private const string UefnPythonLifecycleDynamicCvarKey = "Engine.Python.IsPythonLifeCycleDynamic";
    private const int CrashStatusRecentWindowHours = 24;
    private const int CrashRuntimeEvidenceMaxLogs = 5;
    private const int CrashRuntimeEvidenceMaxMatches = 60;

    private static readonly string[] UefnLegacyStartupScriptConfigValues =
    [
        "\"import codex_uefn_verify_bridge; codex_uefn_verify_bridge.bootstrap()\"",
        "import codex_uefn_verify_bridge; codex_uefn_verify_bridge.bootstrap()",
        "\"codex_uefn_verify_startup.py\"",
        "codex_uefn_verify_startup.py"
    ];

    private static readonly string[] UefnBridgeUrcIgnorePatterns =
    [
        "Content/Python",
        "Content/Python/**"
    ];

    private static readonly HashSet<string> ImageImportExtensions = new(StringComparer.OrdinalIgnoreCase)
    {
        ".bmp", ".exr", ".hdr", ".jpeg", ".jpg", ".png", ".tga", ".tif", ".tiff"
    };

    private static readonly HashSet<string> AudioImportExtensions = new(StringComparer.OrdinalIgnoreCase)
    {
        ".aif", ".aiff", ".flac", ".ogg", ".wav"
    };

    private static readonly HashSet<string> CommandletSafeMeshImportExtensions = new(StringComparer.OrdinalIgnoreCase)
    {
        ".abc", ".fbx", ".glb", ".gltf", ".obj", ".usd", ".usda", ".usdc", ".usdz"
    };

    private static readonly HashSet<string> CommandletBlockedMeshImportExtensions = new(StringComparer.OrdinalIgnoreCase);

    private static readonly HashSet<string> UsdTextImportExtensions = new(StringComparer.OrdinalIgnoreCase)
    {
        ".usd", ".usda"
    };

    private static readonly HashSet<string> UsdFamilyImportExtensions = new(StringComparer.OrdinalIgnoreCase)
    {
        ".usd", ".usda", ".usdc", ".usdz"
    };

    private static readonly HashSet<string> BlockedExecutableOrScriptExtensions = new(StringComparer.OrdinalIgnoreCase)
    {
        ".bat", ".cmd", ".com", ".dll", ".exe", ".hta", ".jar", ".jse", ".js", ".lnk", ".msi", ".pif", ".ps1", ".psm1", ".py", ".reg", ".scr", ".sh", ".vbs", ".wsf"
    };

    private static readonly HashSet<string> BlockedArchiveExtensions = new(StringComparer.OrdinalIgnoreCase)
    {
        ".7z", ".bz2", ".gz", ".rar", ".tar", ".tgz", ".xz", ".zip"
    };

    private sealed record ToolReportRun(int ExitCode, string RequestPath, string ReportPath, string ScriptPath, JsonObject? Report);

    private sealed record QuarantineTypeInfo(string DetectedType, string Family, string ImportMethod, bool SupportedBySandboxImport);

    private sealed record GltfUriReference(string Role, string Reference);

    private sealed record ProcessCommandLineProbe(string? CommandLine, string? Error);

    private sealed record Ue5EditorProcessProbe(
        int ProcessId,
        string ProcessName,
        string? MainWindowTitle,
        DateTimeOffset? StartTimeUtc,
        string? CommandLine,
        string? CommandLineError);

    private sealed record UefnBridgeTrackedFile(string Role, string Path, bool IsRemoteConfig, bool RequiresStartupReload);

    private sealed record BuildDocAuditRequirement(
        string Id,
        string Requirement,
        string Implemented,
        string TestedWithRealUeUefn,
        string Status,
        string RemainingLimitation,
        string[] EvidencePaths);

    private sealed record Ue5ProductionAuditEvidence(
        string Selector,
        string[] AcceptedJsonStatuses);

    private sealed record Ue5ProductionAuditRequirement(
        string Id,
        string Requirement,
        string ProductionResolution,
        string[] SolvedLimitations,
        Ue5ProductionAuditEvidence[] Evidence);

    private static int Main(string[] args)
    {
        try
        {
            if (args.Length == 0 || args[0] is "-h" or "--help" or "help")
            {
                PrintHelp();
                return 0;
            }

            var command = args[0].ToLowerInvariant();
            var options = ParseOptions(args.Skip(1).ToArray());
            return DispatchCommand(command, options, modelFacing: true);
        }
        catch (Exception ex)
        {
            Console.Error.WriteLine(ex.Message);
            return 1;
        }
    }

    private static int DispatchCommand(string command, Dictionary<string, List<string>> options, bool modelFacing)
    {
        if (modelFacing && IsUe5BridgeFrontDoorCommand(command))
        {
            if (TryFailUe5BridgeLocalRefusal(command, options, out var localRefusal))
            {
                return Fail(localRefusal);
            }
            return Ue5BridgeFrontDoor(command, options, options, "model_facing_mandatory_front_door");
        }

        return command switch
        {
            "discover" => Discover(),
            "init" => Init(options),
            "prepare-uefn-bridge" => RetiredUefnBridgeCommand("prepare-uefn-bridge", options),
            "uefn-bridge-command" => RetiredUefnBridgeCommand("uefn-bridge-command", options),
            "uefn-readiness" => RetiredUefnBridgeCommand("uefn-readiness", options),
            "uefn-python-mode" => RetiredUefnBridgeCommand("uefn-python-mode", options),
            "crash-status" => CrashStatus(options),
            "builddoc-audit" => BuildDocAudit(options),
            "ue5-production-audit" => Ue5ProductionAudit(options),
            "uefn-export-audit" => UefnExportAudit(options),
            "ue5-set-project" => Ue5SetProject(options),
            "ue5-command-bridge" => Ue5CommandBridge(options),
            "ue5-editor-inspect" => Ue5EditorInspect(options),
            "archive-crashes" => ArchiveCrashes(options),
            "restore-crashes" => RestoreArchivedCrashes(options),
            "install-plugin" => InstallPlugin(options),
            "build-plugin" => BuildPlugin(options),
            "capability" => RunCommandletMode("Capability", options),
            "validate" => RunAssetMode("Validate", options),
            "observe" => RunAssetMode("Observe", options),
            "import" => ImportAssetFiles(options),
            "author-static-mesh" => AuthorStaticMesh(options),
            "author-vehicle-skeletal-mesh" => AuthorVehicleSkeletalMesh(options),
            "author-vehicle-showcase-blueprint" => AuthorVehicleShowcaseBlueprint(options),
            "author-production-material" => AuthorProductionMaterial(options),
            "author-skeleton-edit" or "author-bone-edit" => AuthorSkeletonEdit(options),
            "author-material" => AuthorMaterial(options),
            "author-material-function" => AuthorMaterialFunction(options),
            "author-material-instance" => AuthorMaterialInstance(options),
            "author-widget" => AuthorWidget(options),
            "author-niagara" or "author-niagara-system" => AuthorNiagaraSystem(options),
            "author-control-rig" => AuthorControlRig(options),
            "repair-static-mesh" => RepairStaticMesh(options),
            "repair-texture" => RepairTexture(options),
            "repair-audio" => RepairAudio(options),
            "plan" => PlanExport(options),
            "approve" => ApprovePacket(options),
            "export" => ExecuteApprovedExport(options),
            "verify-uefn" => VerifyUefn(options),
            "rollback" => Rollback(options),
            "quarantine" => Quarantine(options),
            _ => Fail($"Unknown command '{command}'. Run 'codex-uefn help'.")
        };
    }

    private static void PrintHelp()
    {
        Console.WriteLine("""
Unreal Tools

Commands:
  UE5-backed model-facing commands automatically run through the UE5 session bridge front door first. The bridge proves the configured real project is loaded and bridge-ready from inside Unreal before backend dispatch.
  discover
  init --sandbox <project.uproject> --uefn <project.uefnproject>
  crash-status
  builddoc-audit [--json] [--report-path <path>]
      Emits a BuildDoc requirement truth table from current evidence and exits nonzero until every major requirement is fully proven or explicitly documented as unavailable.
  ue5-production-audit [--json]
      UE5-only production readiness gate for import, edit/repair, material, Control Rig, Niagara, observation, validation, and crash evidence. UEFN ingestion, bridge, and publishing limits are excluded.
  uefn-export-audit [--packet <packet-id-or-path|latest|all-exported-current-hash-backed>] [--json] [--allow-skipped-conflicts] [--report-path <path>]
      Tier 1 UEFN staging-integrity gate. Verifies approved UE5-created packages were exported into the configured UEFN Content directory with current host file, SHA-256/size, rollback, and conflict evidence. It does not prove UEFN ingestion, package load, publishing, memory calculation, or moderation.
  ue5-set-project --project <existing project directory|project.uproject> [--json]
      Sets the UE5 session bridge project. The bridge requires an existing project and never creates one.
  ue5-command-bridge --command <command> [--arg <arg>]... [--project <existing project directory|project.uproject>] [--no-launch] [--timeout-seconds n] [--json]
      Internal/manual bridge front door. Normal UE5-backed model-facing commands enter this guard automatically before the existing backend command path runs.
  ue5-editor-inspect --asset /Game/Path/Asset [--asset /Game/Other/Asset] [--restart-editor] [--timeout-seconds n] [--json]
      Opens the real UE5 project visibly, syncs the Content Browser to the requested assets, opens their editors, arranges preview actors in the current level where possible, enables future Python remote execution, and writes screenshots/evidence for Codex review.
  archive-crashes [--dry-run] [--include-diagnostics] [--json]
      Moves historical real UE/UEFN crash dump folders out of active Saved/Crashes roots into .codexuefn/crash-archive/<id> with a manifest, without deleting evidence. --include-diagnostics also archives config-only CrashReportClient UECC diagnostic folders.
  restore-crashes --manifest <manifest-path-or-archive-id> [--dry-run] [--json]
      Restores a prior archive-crashes manifest back to the recorded crash roots when destinations exist and sources are not already occupied.
  install-plugin
  build-plugin
  capability
  validate --asset /Game/Path/Asset [--asset /Game/Other/Asset] [--runtime commandlet|editor]
  observe --asset /Game/Path/Asset [--runtime commandlet|editor] [--enable-audio-playback for live SoundWave playback probes]
  import --file <quarantined-file> --dest /Game/Folder [--kind auto|static-mesh|skeletal-mesh|animation] [--skeleton /Game/Path/Skeleton] [--replace-existing] [--fbx-combine-meshes true|false] [--fbx-generate-lightmap-uvs true|false] [--fbx-auto-generate-collision true|false] [--fbx-one-convex-hull-per-ucx true|false] [--fbx-import-materials true|false] [--fbx-import-textures true|false] [--fbx-create-physics-asset true|false]
      auto uses UE import factories for textures, audio, and other supported file types; mesh imports keep material and texture import enabled by default and enforce it for FBX mesh kinds.
  author-static-mesh --path /Game/Folder/SM_Name [--profile faceted-column|vfx-flame-shard|vfx-spark-streak] [--material /Game/Folder/M_or_MI] [--accent-material /Game/Folder/M_or_MI] [--sides n] [--radius n] [--height n] [--replace-existing]
      Authors a closed UE-native static mesh with generated geometry, valid source normals/tangents, two UV channels, material slots, simple collision, and lightmap settings without importing a static mesh file.
  author-vehicle-skeletal-mesh --path /Game/Folder/SK_Name [--paint-material /Game/Folder/M_or_MI] [--tire-material /Game/Folder/M_or_MI] [--hub-material /Game/Folder/M_or_MI] [--trim-material /Game/Folder/M_or_MI] [--wheel-radius n] [--wheel-width n] [--wheel-sides n] [--replace-existing]
      Authors a UE-native skeletal car mesh from scratch with body, cabin, wheels, wheel bones, rigid wheel skin weights, a tailpipe socket, material slots, and a generated skeleton asset in the real project.
  author-vehicle-showcase-blueprint --path /Game/Folder/BP_Name --skeletal-mesh /Game/Path/SK_Car --paint-material /Game/Path/M_Paint --tire-material /Game/Path/M_Tire --hub-material /Game/Path/M_Hub --trim-material /Game/Path/M_Trim --niagara-system /Game/Path/NS_Trail --control-rig /Game/Path/CR_Car --engine-sound /Game/Path/SW_Engine --acceleration-sound /Game/Path/SW_Accel --brake-sound /Game/Path/SW_Brake --hard-turn-sound /Game/Path/SW_Turn [--wheel-radius n] [--replace-existing]
      Authors a UE-native Actor Blueprint that assembles the from-scratch skeletal car, animated paint material, Control Rig runtime driver, tailpipe Niagara, and engine/acceleration/brake/hard-turn audio components.
  author-production-material --path /Game/Folder/M_Name [--style hero-sci-fi-panel|oxidized-copper|opal-ceramic|animated-subsurface-car-paint] [--replace-existing] [--restart-editor] [--timeout-seconds n] [--json]
      Uses the visible UE5 editor bridge to create a high-detail procedural material with manually arranged graph lanes, layout scoring, live C++ material validation, rendered graph/preview evidence, and an opened material editor for review.
  author-skeleton-edit --source /Game/Path/SkeletalMesh --path /Game/Folder/SK_Name [--parent-bone BoneName] [--new-bone BoneName] [--renamed-bone BoneName] [--initial-translation x,y,z] [--modified-translation x,y,z] [--tip-translation x,y,z] [--material /Game/Path/Material] [--material-slot-index n] [--replace-existing] [--restart-editor] [--timeout-seconds n] [--json]
      Uses the visible UE5 editor bridge and UE SkeletonModifier to duplicate a skeletal mesh, create/rename/reparent/translate bones, optionally assign a material slot, commit the edited skeleton, record measurements, open the asset editor, and write screenshots/evidence.
  author-material --path /Game/Folder/M_Name [--base-color r,g,b,a] [--roughness n] [--metallic n] [--emissive-color r,g,b,a] [--emissive-strength n] [--opacity n | --opacity-mask n] [--blend-mode opaque|masked|translucent|additive] [--shading-model default-lit|unlit] [--used-with-skeletal-mesh] [--used-with-niagara-sprites] [--used-with-niagara-mesh-particles] [--base-color-texture /Game/Texture] [--base-color-function /Game/MaterialFunction] [--normal-texture /Game/NormalTexture] [--orm-texture /Game/MaskTexture] [--world-position-offset x,y,z] [--replace-existing] [--runtime commandlet|editor]
      Use --runtime editor for production material graphs with textures, emissive/opacity, ORM, WPO, or export planning; UE 5.7 commandlet material graph authoring is intentionally gated.
  author-material-function --path /Game/Folder/MF_Name [--kind default|material-layer|material-layer-blend] [--tint r,g,b,a] [--scale n] [--base-color r,g,b,a] [--roughness n] [--metallic n] [--alpha n] [--replace-existing] --runtime editor
      Requires live editor authoring plus a separate live editor validation reload; UE 5.7 commandlets do not expose material-function editor graph expressions reliably, even for stock engine functions.
  author-material-instance --path /Game/Folder/MI_Name --parent /Game/Folder/M_Name [--base-color r,g,b,a] [--roughness n] [--metallic n] [--emissive-color r,g,b,a] [--opacity n] [--opacity-mask n] [--orm-texture /Game/MaskTexture] [--world-position-offset x,y,z] [--scalar Name=n] [--vector Name=r,g,b,a] [--texture Name=/Game/Texture] [--replace-existing] [--runtime commandlet|editor]
      Use --runtime editor when the parent material was live-authored or when planning export for live-authored material graphs.
  author-widget --path /Game/Folder/WBP_Name [--text "Label"] [--with-controller-buttons] [--with-menu-animation] [--primary-label "Accept"] [--secondary-label "Back"] [--replace-existing]
  author-niagara-system --path /Game/Folder/NS_Name [--emitter-mode empty|default-sprite|stateless-sprite|template|magenta-fire-trail|magenta-fire-trail-mesh] [--emitter-name Name] [--emitter-template /Niagara/DefaultAssets/Templates/Emitters/Fountain.Fountain] [--renderer-material /Game/Folder/M_Material] [--flame-mesh /Game/Folder/SM_FlameShard] [--spark-mesh /Game/Folder/SM_SparkShard] [--replace-existing] [--runtime commandlet|editor]
  author-control-rig --path /Game/Folder/CR_Name [--source /Game/Path/SkeletalMeshOrSkeleton] [--modular] [--include-controls] [--control-target-bone BoneName] [--control-shape-name ShapeName] [--control-shape-translation x,y,z] [--control-shape-rotation pitch,yaw,roll] [--control-shape-scale x,y,z] [--solve-mode root-translation|bone-translation|vehicle-wheel-spin-steer] [--target-bone BoneName] [--translation x,y,z] [--wheel-radius Cm] [--drive-distance Cm] [--steer-degrees Degrees] [--replace-existing]
  repair-static-mesh --asset /Game/Folder/SM_Name [--clear-simple-collision] [--add-box-collision] [--collision-complexity default|simple-and-complex|simple-as-complex|complex-as-simple] [--lightmap-coordinate-index n] [--lightmap-resolution n] [--generate-lightmap-uvs] [--lod-count n] [--lod-percent-triangles 1,0.5,...] [--lod-screen-sizes 1,0.5,...] [--auto-compute-lod-screen-size true|false]
  repair-texture --asset /Game/Folder/T_Name [--normal-map] [--srgb true|false] [--compression default|normal-map|masks|grayscale] [--lod-group world|world-normal-map|ui|effects|character] [--mip-gen-settings from-texture-group|no-mipmaps]
  repair-audio --asset /Game/Folder/SW_Name [--looping true|false] [--attenuation-enabled true|false] [--attenuation-path /Game/Folder/SA_Name] [--attenuation-radius n] [--attenuation-falloff n] [--spatialization true|false] [--concurrency-enabled true|false] [--concurrency-path /Game/Folder/SC_Name] [--max-concurrent n] [--resolution-rule prevent-new|stop-oldest|stop-farthest-then-oldest|stop-lowest-priority|stop-quietest] [--virtualization-mode disabled|play-when-silent|restart|seek-restart]
  plan --asset /Game/Path/Asset [--conflict ask|skip|overwrite] [--runtime commandlet|editor]
      ask is the default. If target UEFN files already exist, the packet reports an overwrite decision prompt and approval must answer --overwrite YES or --overwrite NO.
  approve --packet <packet-id-or-path> [--overwrite YES|NO] [--allow-waivers] [--acknowledge-uefn-validation-required for legacy manual-required packets]
  export --packet <packet-id-or-path>
  verify-uefn --asset /Game/Path/Asset [--asset /Game/Other/Asset] [--packet <packet-id-or-path|latest|all-exported|all-exported-current-content|all-exported-current-hash-backed>] [--packet <another-packet>] [--runtime auto|staging-integrity|remote|reflection|asset-registry|cmdlink-asset-registry] [--timeout-seconds n]
      auto uses the live CmdLink Asset Registry when a UEFN editor is already running; otherwise it reports host staging integrity only. Host staging integrity proves files are present under the configured UEFN Content root with expected SHA-256/size, not UEFN ingestion.
      reflection reads UEFN's generated Verse asset reflection digest and snapshot for the open project and fails closed for packages that UEFN does not reflect. all-exported-current-content filters broad exported history to files that currently exist under the configured UEFN Content path. all-exported-current-hash-backed additionally requires post-export SHA-256/size evidence before selecting a current file.
      asset-registry reads UEFN's current-session generated Asset Registry cache and requires current-session project mount/open log evidence before package checks. It fails closed unless selected package paths are indexed and either nearby class metadata is indexed or the matching UEFN Content .uasset is still hash-backed and contains expected class metadata. It also records Verse reflection/type-generation and native validator registration evidence, but this is still not full Python load_asset behavior.
      cmdlink-asset-registry asks the live UEFN editor's native AssetRegistry.GetByName console command through CmdLink for FAssetData on the mounted project package path. It proves live project registry presence and class identity without starting Python, publishing, or claiming UObject load.
      remote is optional best-effort only. It runs only against an already advertised Python remote-execution node and otherwise remains not proven.
  rollback --manifest <rollback-id-or-path>
  quarantine add --file <downloaded-asset> [--source-url <url>] [--license <text>] [--attribution <text>]
""");
    }

    private static Dictionary<string, List<string>> ParseOptions(string[] args)
        => CliOptions.Parse(args);

    private static string? Get(Dictionary<string, List<string>> options, string key)
        => CliOptions.Get(options, key);

    private static bool Has(Dictionary<string, List<string>> options, string key)
        => CliOptions.Has(options, key);

    private static List<string> GetMany(Dictionary<string, List<string>> options, string key)
        => CliOptions.GetMany(options, key);

    private static int Fail(string message)
    {
        Console.Error.WriteLine(message);
        return 1;
    }

    private static int RetiredUefnBridgeCommand(string command, Dictionary<string, List<string>> options)
    {
        const string message = "Retired UEFN Python bridge command. Use verify-uefn --runtime staging-integrity for host file integrity, --runtime reflection or --runtime asset-registry for UEFN-generated visibility, --runtime cmdlink-asset-registry for live native Asset Registry evidence, or --runtime remote only when an already-open UEFN editor advertises a Python remote node.";
        if (Has(options, "json"))
        {
            var report = new JsonObject
            {
                ["schemaVersion"] = "1.0.0",
                ["tool"] = "CodexUefnTools.Cli",
                ["command"] = command,
                ["status"] = "retired",
                ["proves_uefn_ingestion"] = false,
                ["replacement_runtimes"] = new JsonArray("staging-integrity", "reflection", "asset-registry", "cmdlink-asset-registry", "remote"),
                ["message"] = message
            };
            Console.WriteLine(report.ToJsonString(JsonOptions));
        }
        else
        {
            Console.Error.WriteLine(message);
        }
        return 1;
    }

    private static string WorkspaceRoot()
    {
        var dir = new DirectoryInfo(AppContext.BaseDirectory);
        while (dir is not null)
        {
            if (File.Exists(Path.Combine(dir.FullName, "BuildDoc.md")))
            {
                return dir.FullName;
            }
            dir = dir.Parent;
        }
        return Directory.GetCurrentDirectory();
    }

    private static string StateRoot()
    {
        var root = Path.Combine(WorkspaceRoot(), ".codexuefn");
        Directory.CreateDirectory(root);
        Directory.CreateDirectory(Path.Combine(root, "requests"));
        Directory.CreateDirectory(Path.Combine(root, "reports"));
        Directory.CreateDirectory(Path.Combine(root, "packets"));
        Directory.CreateDirectory(Path.Combine(root, "rollback"));
        Directory.CreateDirectory(Path.Combine(root, "logs"));
        Directory.CreateDirectory(Path.Combine(root, "quarantine"));
        Directory.CreateDirectory(Path.Combine(root, "provenance"));
        Directory.CreateDirectory(Path.Combine(root, "scripts"));
        return root;
    }

    private static string ConfigPath() => Path.Combine(StateRoot(), "config.json");

    private static JsonObject LoadConfig()
    {
        var path = ConfigPath();
        if (!File.Exists(path))
        {
            throw new InvalidOperationException("Tool config is missing. Run 'dotnet run --project src/CodexUefnTools.Cli -- init --sandbox <uproject> --uefn <uefnproject>'.");
        }
        return RuntimeJsonDocuments.LoadConfig(path);
    }

    private static void SaveJson(string path, JsonNode node)
    {
        Directory.CreateDirectory(Path.GetDirectoryName(path)!);
        File.WriteAllText(path, RuntimeJsonDocuments.SerializeForPath(path, node, JsonOptions));
    }

    private static JsonObject? TryLoadJsonObject(string path)
    {
        if (!File.Exists(path))
        {
            return null;
        }

        try
        {
            return RuntimeJsonDocuments.LoadForPath(path);
        }
        catch
        {
            return null;
        }
    }

    private static JsonObject BuildJsonFileSnapshot(string path)
    {
        var snapshot = new JsonObject
        {
            ["path"] = path,
            ["exists"] = !string.IsNullOrWhiteSpace(path) && File.Exists(path)
        };

        if ((bool?)snapshot["exists"] != true)
        {
            return snapshot;
        }

        try
        {
            var info = new FileInfo(path);
            snapshot["last_write_utc"] = info.LastWriteTimeUtc.ToString("O");
            snapshot["size_bytes"] = info.Length;
            var parsed = JsonNode.Parse(File.ReadAllText(path, Encoding.UTF8));
            snapshot["readable"] = true;
            snapshot["json"] = parsed?.DeepClone();
        }
        catch (Exception ex)
        {
            snapshot["readable"] = false;
            snapshot["read_error"] = ex.Message;
        }

        return snapshot;
    }

}
