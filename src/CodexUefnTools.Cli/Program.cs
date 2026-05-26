using System.Diagnostics;
using System.Globalization;
using System.Net.Http;
using System.Net.Sockets;
using System.Security.Cryptography;
using System.Text;
using System.Text.Json;
using System.Text.Json.Nodes;
using System.Text.RegularExpressions;
using System.Xml.Linq;

namespace CodexUefnTools.Cli;

internal static class Program
{
    private static readonly JsonSerializerOptions JsonOptions = new()
    {
        WriteIndented = true
    };

    private const string UefnStartupScriptConfigCommand = "import codex_uefn_verify_startup";
    private const string UefnBridgeConfigStampFileName = "codex_uefn_verify_config_stamp.json";
    private const int UefnHttpVerificationBridgeDefaultPort = 8876;
    private const int UefnHttpVerificationBridgeMaxPort = 8886;
    private const string UefnPythonRemoteExecutionMulticastGroupEndpoint = "239.0.0.1:6766";
    private const string UefnPythonRemoteExecutionMulticastBindAddress = "127.0.0.1";
    private const int UefnPythonRemoteExecutionMulticastPort = 6766;
    private const string UefnValkyrieEditorConfigSection = "[/Script/ValkyrieEditor.ValkyrieEditorConfig]";
    private const string UefnValkyrieLocalPythonPerProjectKey = "EnablePythonLocallyPerProject";
    private const string UefnValkyrieRestrictiveModeKey = "bValkyrieRestrictiveMode";
    private const string UefnValkyrieSaveRestrictiveModeKey = "bSaveValkyrieRestrictiveMode";
    private const string UefnPythonScriptPluginUserSettingsSection = "[/Script/PythonScriptPlugin.PythonScriptPluginUserSettings]";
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

    private sealed record UefnBridgeTrackedFile(string Role, string Path, bool IsRemoteConfig, bool RequiresStartupReload);

    private sealed record BuildDocAuditRequirement(
        string Id,
        string Requirement,
        string Implemented,
        string TestedWithRealUeUefn,
        string Status,
        string RemainingLimitation,
        string[] EvidencePaths);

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
            return command switch
            {
                "discover" => Discover(),
                "init" => Init(options),
                "prepare-uefn-bridge" => PrepareUefnBridge(options),
                "uefn-bridge-command" => UefnBridgeCommand(options),
                "uefn-readiness" => UefnReadiness(options),
                "uefn-python-mode" => UefnPythonMode(options),
                "crash-status" => CrashStatus(options),
                "builddoc-audit" => BuildDocAudit(options),
                "install-plugin" => InstallPlugin(options),
                "build-plugin" => BuildPlugin(options),
                "capability" => RunCommandletMode("Capability", options),
                "validate" => RunAssetMode("Validate", options),
                "observe" => RunAssetMode("Observe", options),
                "import" => ImportAssetFiles(options),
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
                _ => Fail($"Unknown command '{args[0]}'. Run 'codex-uefn help'.")
            };
        }
        catch (Exception ex)
        {
            Console.Error.WriteLine(ex.Message);
            return 1;
        }
    }

    private static void PrintHelp()
    {
        Console.WriteLine("""
Codex UEFN Tools

Commands:
  discover
  init --sandbox <project.uproject> --uefn <project.uefnproject>
  prepare-uefn-bridge
  uefn-bridge-command [--json]
  uefn-readiness [--require-pending-pass] [--pending-path <path>]
  uefn-python-mode [--json] [--backup-only] [--dry-run] [--set-restrictive-mode true|false] [--set-save-restrictive-mode true|false] [--restore <backup-report-or-ini>] [--allow-running-editor-write]
      Guarded diagnostic for UEFN local Valkyrie Python mode settings. It backs up EditorPerProjectUserSettings.ini before any mutation and never treats a settings change as package-load proof; rerun uefn-readiness after reopening UEFN.
  crash-status
  builddoc-audit [--json]
      Emits a BuildDoc requirement truth table from current evidence and exits nonzero until every major requirement is fully proven or explicitly documented as unavailable.
  install-plugin
  build-plugin
  capability
  validate --asset /Game/Path/Asset [--asset /Game/Other/Asset] [--runtime commandlet|editor]
  observe --asset /Game/Path/Asset [--runtime commandlet|editor] [--enable-audio-playback for live SoundWave playback probes]
  import --file <quarantined-file> --dest /Game/Folder [--kind auto|static-mesh|skeletal-mesh|animation] [--skeleton /Game/Path/Skeleton] [--replace-existing] [--fbx-combine-meshes true|false] [--fbx-generate-lightmap-uvs true|false] [--fbx-auto-generate-collision true|false] [--fbx-one-convex-hull-per-ucx true|false] [--fbx-import-materials true|false] [--fbx-import-textures true|false] [--fbx-create-physics-asset true|false]
      auto uses UE import factories for textures, audio, and other supported file types; FBX kinds can be forced for static mesh, skeletal mesh, or animation import.
  author-material --path /Game/Folder/M_Name [--base-color r,g,b,a] [--roughness n] [--metallic n] [--emissive-color r,g,b,a] [--opacity n | --opacity-mask n] [--blend-mode opaque|masked|translucent] [--base-color-texture /Game/Texture] [--base-color-function /Game/MaterialFunction] [--normal-texture /Game/NormalTexture] [--orm-texture /Game/MaskTexture] [--world-position-offset x,y,z] [--replace-existing] [--runtime commandlet|editor]
      Use --runtime editor for production material graphs with textures, emissive/opacity, ORM, WPO, or export planning; UE 5.7 commandlet material graph authoring is intentionally gated.
  author-material-function --path /Game/Folder/MF_Name [--kind default|material-layer|material-layer-blend] [--tint r,g,b,a] [--scale n] [--base-color r,g,b,a] [--roughness n] [--metallic n] [--alpha n] [--replace-existing] --runtime editor
      Requires live editor authoring plus a separate live editor validation reload; UE 5.7 commandlets do not expose material-function editor graph expressions reliably, even for stock engine functions.
  author-material-instance --path /Game/Folder/MI_Name --parent /Game/Folder/M_Name [--base-color r,g,b,a] [--roughness n] [--metallic n] [--emissive-color r,g,b,a] [--opacity n] [--opacity-mask n] [--orm-texture /Game/MaskTexture] [--world-position-offset x,y,z] [--scalar Name=n] [--vector Name=r,g,b,a] [--texture Name=/Game/Texture] [--replace-existing] [--runtime commandlet|editor]
      Use --runtime editor when the parent material was live-authored or when planning export for live-authored material graphs.
  author-widget --path /Game/Folder/WBP_Name [--text "Label"] [--with-controller-buttons] [--with-menu-animation] [--primary-label "Accept"] [--secondary-label "Back"] [--replace-existing]
  author-niagara-system --path /Game/Folder/NS_Name [--emitter-mode empty|default-sprite|stateless-sprite|template] [--emitter-name Name] [--emitter-template /Niagara/DefaultAssets/Templates/Emitters/Fountain.Fountain] [--replace-existing] [--runtime commandlet|editor]
  author-control-rig --path /Game/Folder/CR_Name [--source /Game/Path/SkeletalMeshOrSkeleton] [--modular] [--include-controls] [--control-target-bone BoneName] [--control-shape-name ShapeName] [--control-shape-translation x,y,z] [--control-shape-rotation pitch,yaw,roll] [--control-shape-scale x,y,z] [--solve-mode root-translation|bone-translation] [--target-bone BoneName] [--translation x,y,z] [--replace-existing]
  repair-static-mesh --asset /Game/Folder/SM_Name [--clear-simple-collision] [--add-box-collision] [--collision-complexity default|simple-and-complex|simple-as-complex|complex-as-simple] [--lightmap-coordinate-index n] [--lightmap-resolution n] [--generate-lightmap-uvs] [--lod-count n] [--lod-percent-triangles 1,0.5,...] [--lod-screen-sizes 1,0.5,...] [--auto-compute-lod-screen-size true|false]
  repair-texture --asset /Game/Folder/T_Name [--normal-map] [--srgb true|false] [--compression default|normal-map|masks|grayscale] [--lod-group world|world-normal-map|ui|effects|character] [--mip-gen-settings from-texture-group|no-mipmaps]
  repair-audio --asset /Game/Folder/SW_Name [--looping true|false] [--attenuation-enabled true|false] [--attenuation-path /Game/Folder/SA_Name] [--attenuation-radius n] [--attenuation-falloff n] [--spatialization true|false] [--concurrency-enabled true|false] [--concurrency-path /Game/Folder/SC_Name] [--max-concurrent n] [--resolution-rule prevent-new|stop-oldest|stop-farthest-then-oldest|stop-lowest-priority|stop-quietest] [--virtualization-mode disabled|play-when-silent|restart|seek-restart]
  plan --asset /Game/Path/Asset [--conflict skip|overwrite] [--runtime commandlet|editor]
  approve --packet <packet-id-or-path> [--allow-waivers] [--acknowledge-uefn-validation-required for legacy manual-required packets]
  export --packet <packet-id-or-path>
  verify-uefn --asset /Game/Path/Asset [--asset /Game/Other/Asset] [--packet <packet-id-or-path|latest|all-exported|all-exported-current-content|all-exported-current-hash-backed>] [--packet <another-packet>] [--runtime auto|http-bridge|remote|reflection|asset-registry|manual|pending|pending-status|editor-script|startup|commandlet] [--timeout-seconds n] [--allow-unstable-uefn-launch for fresh UEFN diagnostics]
      auto uses a live UEFN HTTP verification bridge when it is running, then Python remote execution when available; otherwise it queues a manual/live bridge request without launching UEFN.
      reflection reads UEFN's generated Verse asset reflection digest and snapshot for the open project and fails closed for packages that UEFN does not reflect. all-exported-current-content filters broad exported history to files that currently exist under the configured UEFN Content path. all-exported-current-hash-backed additionally requires post-export SHA-256/size evidence before selecting a current file.
      asset-registry reads UEFN's current-session generated Asset Registry cache and requires current-session project mount/open log evidence before package checks. It fails closed unless selected package paths are indexed and either nearby class metadata is indexed or the matching UEFN Content .uasset is still hash-backed and contains expected class metadata. It also records Verse reflection/type-generation and native validator registration evidence, but this is still not full Python load_asset behavior.
      editor-script, startup, and commandlet are explicit diagnostic runtimes only and require --allow-unstable-uefn-launch before starting a closed UEFN process. Use --runtime pending-status [--wait-seconds n] [--poll-seconds n] to inspect the queued bridge result.
  rollback --manifest <rollback-id-or-path>
  quarantine add --file <downloaded-asset> [--source-url <url>] [--license <text>] [--attribution <text>]
""");
    }

    private static Dictionary<string, List<string>> ParseOptions(string[] args)
    {
        var result = new Dictionary<string, List<string>>(StringComparer.OrdinalIgnoreCase);
        for (var i = 0; i < args.Length; i++)
        {
            var token = args[i];
            if (!token.StartsWith("--", StringComparison.Ordinal))
            {
                result.TryAdd("_", []);
                result["_"].Add(token);
                continue;
            }

            var key = token[2..];
            var value = "true";
            var equalsIndex = key.IndexOf('=');
            if (equalsIndex >= 0)
            {
                value = key[(equalsIndex + 1)..];
                key = key[..equalsIndex];
            }
            else if (i + 1 < args.Length && !args[i + 1].StartsWith("--", StringComparison.Ordinal))
            {
                value = args[++i];
            }

            result.TryAdd(key, []);
            result[key].Add(value);
        }
        return result;
    }

    private static string? Get(Dictionary<string, List<string>> options, string key)
        => options.TryGetValue(key, out var values) && values.Count > 0 ? values[^1] : null;

    private static bool Has(Dictionary<string, List<string>> options, string key)
        => options.TryGetValue(key, out var values) && values.Any(v => v.Equals("true", StringComparison.OrdinalIgnoreCase));

    private static List<string> GetMany(Dictionary<string, List<string>> options, string key)
        => options.TryGetValue(key, out var values) ? values : [];

    private static int Fail(string message)
    {
        Console.Error.WriteLine(message);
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
        return JsonNode.Parse(File.ReadAllText(path))!.AsObject();
    }

    private static void SaveJson(string path, JsonNode node)
    {
        Directory.CreateDirectory(Path.GetDirectoryName(path)!);
        File.WriteAllText(path, node.ToJsonString(JsonOptions));
    }

    private static JsonObject? TryLoadJsonObject(string path)
    {
        if (!File.Exists(path))
        {
            return null;
        }

        try
        {
            return JsonNode.Parse(File.ReadAllText(path, Encoding.UTF8))?.AsObject();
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

    private static int BuildDocAudit(Dictionary<string, List<string>> options)
    {
        var generatedAtUtc = DateTimeOffset.UtcNow;
        var id = $"{generatedAtUtc:yyyyMMddHHmmss}-{Guid.NewGuid():N}"[..24];
        var reportPath = Path.Combine(StateRoot(), "reports", $"BuildDocAudit-{id}.json");

        var requirements = new BuildDocAuditRequirement[]
        {
            new(
                "architecture_cli_plugin_sandbox",
                ".NET CLI host, UE plugin/commandlet, sandbox UE project, configured UEFN target, and direct UE-side automation architecture",
                "yes",
                "yes",
                "passed",
                "No known architecture blocker; live-editor-only runtimes are tracked in the affected workflow rows.",
                [
                    "src/CodexUefnTools.Cli/Program.cs",
                    "unreal/CodexAssetAutomation/CodexAssetAutomation.uplugin",
                    "unreal/CodexAssetAutomation/Source/CodexAssetAutomation/Private/CodexAssetAutomationCommandlet.cpp",
                    ".codexuefn/config.json",
                    ".codexuefn/reports/Capability-20260525004039-e2e5d8e9b.json"
                ]),
            new(
                "download_quarantine_provenance",
                "Downloaded asset quarantine, provenance, license metadata, hashes, file type gates, and suspicious-content handling before import/export eligibility",
                "yes",
                "yes",
                "passed",
                "No known quarantine-format blocker for tested formats; new file families still require explicit import support and validation evidence.",
                [
                    ".codexuefn/quarantine/a4194fe1bec3a4e444a517d82690f11fe0a4ba5c996253bdca5a99abd9e389a4/metadata.json",
                    ".codexuefn/reports/ImportAssetsPreflight-20260524163356-f2a12dc4c.json",
                    "skills/downloaded_assets_quarantine/SKILL.md"
                ]),
            new(
                "broad_asset_imports",
                "Broader UE asset import beyond images: textures, OBJ, FBX static/skeletal/animation, GLB/glTF, USD family, Alembic, and audio where UE supports it",
                "yes",
                "yes",
                "passed",
                "Raw source assets with degenerate UVs/collision/lightmaps still require repair and revalidation before export eligibility.",
                [
                    ".codexuefn/reports/ImportAssets-20260524173247-9dbd08fa0.json",
                    ".codexuefn/reports/ImportAssets-20260524233427-667cea186.json",
                    ".codexuefn/reports/ImportAssets-20260524190018-60c00b47a.json",
                    ".codexuefn/reports/ImportAssets-20260524190025-5d3d443be.json",
                    ".codexuefn/reports/ImportAssets-20260524230348-db7aa3092.json",
                    ".codexuefn/reports/ImportAssets-20260524185048-00ec656a5.json"
                ]),
            new(
                "static_mesh_collision_lod_uv_lightmap",
                "Static mesh repair, validation, collision, LOD, UV, lightmap, observation, and export workflows",
                "yes",
                "yes",
                "passed",
                "Fallback lightmap atlas repair is deterministic but should not be used to hide bad authored UVs on production art without review.",
                [
                    ".codexuefn/reports/RepairAssets-20260524233442-76d95a54c.json",
                    ".codexuefn/reports/Validate-20260524233500-019073401.json",
                    ".codexuefn/reports/Observe-20260524233509-c4bd41bea.json",
                    ".codexuefn/reports/ExecuteExport-20260524234104-01c616b45.json",
                    "skills/static_meshes/SKILL.md",
                    "skills/collision/SKILL.md",
                    "skills/lods/SKILL.md",
                    "skills/uvs/SKILL.md",
                    "skills/lightmaps/SKILL.md"
                ]),
            new(
                "textures_materials_material_instances",
                "Texture, material, material function, and material instance creation/editing workflows with validation and observation",
                "yes",
                "yes",
                "passed",
                "Production material graph authoring and material-function validation require the live UE editor runtime; UE 5.7 commandlet material graph persistence remains a documented unavailable path.",
                [
                    ".codexuefn/reports/LiveEditorObserve-20260524115743-80b56b7db.json",
                    ".codexuefn/reports/LiveEditorAuthor-20260524193946-3e20384ee.json",
                    ".codexuefn/reports/LiveEditorValidate-20260524194024-6511e9f44.json",
                    ".codexuefn/reports/ExecuteExport-20260524194016-d47d3f49a.json",
                    "docs/material-authoring-ue57-commandlet-blocker.md",
                    "docs/material-function-authoring-ue57-blocker.md",
                    "skills/materials/SKILL.md",
                    "skills/material_instances/SKILL.md",
                    "skills/textures/SKILL.md"
                ]),
            new(
                "skeletal_meshes_animations",
                "Skeletal mesh, skeleton, skin-weight, animation import, pose sampling, live preview, and validation workflows",
                "yes",
                "yes",
                "passed",
                "Interactive Persona viewport control, full gameplay playback, and golden-clip visual equivalence are not claimed.",
                [
                    ".codexuefn/reports/ImportAssets-20260524190018-60c00b47a.json",
                    ".codexuefn/reports/ImportAssets-20260524224646-34e56551a.json",
                    ".codexuefn/reports/Observe-20260524190125-1afbf8ce6.json",
                    ".codexuefn/reports/LiveEditorObserve-20260524224652-5e4a24981.json",
                    "skills/skeletal_meshes/SKILL.md",
                    "skills/animations/SKILL.md"
                ]),
            new(
                "control_rig_blueprints",
                "Control Rig Blueprint creation and inspection as far as available UE APIs allow",
                "yes",
                "yes",
                "passed_with_documented_limits",
                "Source-backed rigs, modular rigs, FK controls, shape metadata, RigVM graph inspection, and runtime eval are proven; arbitrary production rig systems, module graph assembly, and gameplay integration remain unclaimed and require targeted evidence before use.",
                [
                    ".codexuefn/reports/Validate-20260524222049-538d77448.json",
                    ".codexuefn/reports/Observe-20260524222057-d902943b3.json",
                    ".codexuefn/reports/ExecuteExport-20260524222247-40cc67b97.json",
                    "skills/control_rig/SKILL.md"
                ]),
            new(
                "niagara_vfx",
                "Niagara/VFX authoring, validation, observation, plan override, and export workflows",
                "yes",
                "yes",
                "passed_with_documented_limits",
                "Empty commandlet Niagara and non-empty live-editor stateless sprite workflows are proven; UE 5.7 non-empty commandlet authoring is a documented unavailable path and must fail closed.",
                [
                    ".codexuefn/reports/LiveEditorAuthor-20260524203426-4e6341082.json",
                    ".codexuefn/reports/LiveEditorValidate-20260524203438-e81cc7f8c.json",
                    ".codexuefn/reports/LiveEditorObserve-20260524203500-682b9abbd.json",
                    "docs/niagara-non-empty-authoring-ue57-commandlet-blocker.md",
                    "skills/niagara_vfx/SKILL.md"
                ]),
            new(
                "audio_workflows",
                "Audio import, waveform/spectrogram observation, live playback probes, attenuation, concurrency, virtualization, validation, and export",
                "yes",
                "yes",
                "passed",
                "Subjective audible quality, mix evaluation, and platform output-device capture are not claimed.",
                [
                    ".codexuefn/reports/ImportAssets-20260524230348-db7aa3092.json",
                    ".codexuefn/reports/LiveEditorObserve-20260524230355-4c2e92db5.json",
                    ".codexuefn/reports/RepairAssets-20260525001005-2fcb4f146.json",
                    ".codexuefn/reports/Validate-20260525001022-b68643886.json",
                    ".codexuefn/reports/ExecuteExport-20260525001133-8c8f9a9ca.json",
                    "skills/audio/SKILL.md"
                ]),
            new(
                "widgets_ui_workflows",
                "Widget/UI authoring, validation, live rendering, animation-state observation, controller navigation, Slate focus, and isolated PIE input routing",
                "yes",
                "yes",
                "passed",
                "Physical controller hardware polling is not claimed; current evidence uses synthetic gamepad key events through live Slate/PIE routing.",
                [
                    ".codexuefn/reports/Validate-20260525182829-618deb66d.json",
                    ".codexuefn/reports/LiveEditorObserve-20260525182839-e327b9ee8.json",
                    ".codexuefn/reports/LiveEditorObserve-20260525042358-363684b36.json",
                    "skills/widgets_ui/SKILL.md"
                ]),
            new(
                "observation_measurement_bundles",
                "Visual observation bundles paired with deterministic numeric measurements for mesh/material/audio/widget/control-rig workflows",
                "yes",
                "yes",
                "passed_with_documented_limits",
                "Multi-angle/static and live-render bundles are proven for representative assets; interactive editor overlay manipulation, physical controller capture, and golden-reference deformation comparison remain unclaimed specialized extensions.",
                [
                    ".codexuefn/reports/Observe-20260524141141-a288a0d9e.json",
                    ".codexuefn/reports/Observe-20260524141748-7776831a6.json",
                    ".codexuefn/reports/LiveEditorObserve-20260525042358-363684b36.json",
                    "skills/observation_bundles/SKILL.md"
                ]),
            new(
                "validation_unknown_fail_closed",
                "Validation gates for every asset domain, with unknown never silently becoming pass",
                "yes",
                "yes",
                "passed",
                "New validators must preserve fail-closed semantics and carry unknown/waiver fields into approval packets.",
                [
                    ".codexuefn/reports/Validate-20260524105543-a242ddfd6.json",
                    "skills/validation_repair/SKILL.md"
                ]),
            new(
                "approval_export_rollback",
                "Approval packets, conflict/dependency disclosure, stale approval gates, direct UEFN Content export, rollback manifests, and locked-file handling",
                "yes",
                "yes",
                "passed",
                "Export writes are proven at the host filesystem/package level; in-UEFN package loading is tracked separately.",
                [
                    ".codexuefn/packets/20260524141504-896254dd0.json",
                    ".codexuefn/reports/ExecuteExport-20260525001133-8c8f9a9ca.json",
                    ".codexuefn/rollback/20260524115013-93c65cdb8/rollback.json",
                    "skills/approval_rollback/SKILL.md"
                ]),
            new(
                "uefn_direct_host_staging",
                "Approved `.uasset` packages and dependencies exported directly from UE into the configured UEFN Content directory using UE-side APIs",
                "yes",
                "yes",
                "passed",
                "This proves host staging, package migration, dependency closure, and post-export hashes; it does not prove UEFN loaded every package class.",
                [
                    ".codexuefn/reports/ExecuteExport-20260524172712-4611b8dfa.json",
                    ".codexuefn/reports/ExecuteExport-20260524234104-01c616b45.json",
                    ".codexuefn/reports/ExecuteExport-20260525001133-8c8f9a9ca.json",
                    "skills/uefn_export_import/SKILL.md"
                ]),
            new(
                "uefn_project_ingestion_package_load",
                "UEFN-side project ingestion verification after export, using a verification-only bridge or another real in-UEFN `load_asset` path",
                "partial",
                "partial",
                "blocked_by_unproven_uefn_python_activation_surface",
                    "UEFN-generated Verse reflection proves reflected classes for targeted packets, broad exported-surface coverage, the current configured UEFN Content subset, and a hash-backed current subset with post-export SHA-256/size evidence and zero selected-file host preflight failures. Current-content reflection smokes separate live target files from historical export backlog and assert fail-closed host-preflight/reflection issue codes. UEFN-generated Asset Registry cache verification now requires current-session project mount/open evidence and proves the 32 hash-backed current package paths are indexed in that session; the latest smoke also records Verse reflection/type-generation and native Fort validator registration. 29 packages have class metadata near the indexed package row, and 3 USD material-instance packages use a stricter fallback that requires UEFN cache package-path evidence plus matching post-export hash and expected class metadata in the target Content .uasset. Reflection and Asset Registry cache evidence are still not full package-load APIs. Full package-load verification remains incomplete because the current local UEFN runtime has settings-level Python evidence, but no proven interpreter initialization, Python console/execute-script activation surface, HTTP listener, remote node, or matching load-asset bridge result.",
                [
                    "latest-report:UefnReadiness",
                    "latest-report:VerifyUefn",
                    "latest-report:CrashStatus",
                    ".codexuefn/reports/VerifyUefn-20260526001632-e78099197.json",
                    ".codexuefn/reports/VerifyUefn-20260525214658-193cf6f3d.json",
                    ".codexuefn/reports/VerifyUefn-20260525214116-34392a6de.json",
                    ".codexuefn/reports/VerifyUefn-20260525213513-ae2f57ae4.json",
                    ".codexuefn/reports/VerifyUefn-20260525153109-42517c5d0.json",
                    "docs/uefn-bridge-runtime-evidence-2026-05-25.md",
                    "docs/uefn-publish-validation-boundary.md"
                ]),
            new(
                "crash_monitoring_and_diagnostics",
                "Crash monitoring, logs, diagnostics, current-session crash-loop distinction, and safe guarded runtime modes",
                "yes",
                "yes",
                "passed",
                "Historical crash backlog remains intentionally visible as attention in crash reports; current UEFN liveness must be rechecked before risky diagnostics.",
                [
                    "latest-report:CrashStatus",
                    ".codexuefn/reports/RealSmokeCrashAudit-20260525201458.json",
                    "skills/sandbox_project_safety/SKILL.md"
                ]),
            new(
                "real_regression_smoke",
                "Regression and smoke workflows that launch real UE commandlets/live editor paths or verify real output artifacts",
                "partial",
                "yes",
                "blocked_by_unproven_uefn_python_activation_surface",
                    "Representative real smoke gates exist and pass for many domains, including broad all-exported, current-content, current hash-backed UEFN reflection, and current hash-backed Asset Registry cache smokes that verify current-session UEFN-generated output, project mount/open evidence, target-content selection, selected-file hash preflight, cache-indexed package paths, class metadata evidence, native validator registration evidence, and fail-closed issue classification. The full UEFN ingestion smoke remains non-passing until a real in-UEFN activation surface executes the HTTP/manual bridge or another actual load-asset path produces a matching package-load verification report.",
                [
                    "scripts/run-real-smoke.ps1",
                    ".codexuefn/reports/VerifyUefn-20260526001632-e78099197.json",
                    ".codexuefn/reports/RealSmokeCrashAudit-20260525201458.json",
                    ".codexuefn/reports/RealSmokeCrashAudit-20260525174641.json",
                    ".codexuefn/reports/VerifyUefn-20260525214658-193cf6f3d.json",
                    ".codexuefn/reports/RealSmokeCrashAudit-20260525174058.json",
                    ".codexuefn/reports/VerifyUefn-20260525214116-34392a6de.json",
                    ".codexuefn/reports/RealSmokeCrashAudit-20260525173457.json",
                    ".codexuefn/reports/VerifyUefn-20260525213513-ae2f57ae4.json",
                    ".codexuefn/reports/RealSmokeCrashAudit-20260525144609.json",
                    ".codexuefn/reports/UefnReadiness-20260525184745-34ada5ffa.json",
                    ".codexuefn/reports/VerifyUefnPendingStatus-20260525184908-62c088dd7.json"
                ]),
            new(
                "skill_files",
                "Domain-specific SKILL.md files for all 20 required BuildDoc workflow areas, aligned to tested limits and stop rules",
                "yes",
                "yes",
                "passed",
                "Skill evidence must stay current as new smoke reports supersede old ones.",
                [
                    "scripts/check-skill-contract.ps1",
                    "skills/sandbox_project_safety/SKILL.md",
                    "skills/uefn_export_import/SKILL.md",
                    "skills/widgets_ui/SKILL.md",
                    "skills/downloaded_assets_quarantine/SKILL.md"
                ]),
            new(
                "out_of_scope_boundaries",
                "Out-of-scope boundaries: no autonomous full level design, no Verse device authoring, no unapproved live UEFN edits, no external DCC dependency, no UEFN publishing requirement",
                "yes",
                "yes",
                "passed",
                "UEFN publishing/Creator Portal checks are explicitly out of scope; UEFN ingestion verification remains in scope.",
                [
                    "BuildDoc.md",
                    "docs/uefn-publish-validation-boundary.md"
                ])
        };

        var rows = new JsonArray();
        foreach (var requirement in requirements)
        {
            rows.Add(BuildBuildDocAuditRow(requirement));
        }

        var nonPassingIds = new JsonArray();
        var completionBlockingIds = new JsonArray();
        var documentedLimitIds = new JsonArray();
        var missingEvidenceIds = new JsonArray();
        var statusCounts = new JsonObject();
        var implementedCounts = new JsonObject();
        var testedCounts = new JsonObject();

        foreach (var rowNode in rows)
        {
            var row = rowNode!.AsObject();
            var status = (string?)row["status"] ?? "unknown";
            var implemented = (string?)row["implemented"] ?? "unknown";
            var tested = (string?)row["tested_with_real_ue_uefn"] ?? "unknown";
            var completionBlocking = (bool?)row["completion_blocking"] == true;

            IncrementJsonCount(statusCounts, status);
            IncrementJsonCount(implementedCounts, implemented);
            IncrementJsonCount(testedCounts, tested);

            if (!string.Equals(status, "passed", StringComparison.OrdinalIgnoreCase))
            {
                nonPassingIds.Add((string?)row["id"] ?? "unknown");
            }

            if (status.Contains("documented", StringComparison.OrdinalIgnoreCase))
            {
                documentedLimitIds.Add((string?)row["id"] ?? "unknown");
            }

            if (completionBlocking)
            {
                completionBlockingIds.Add((string?)row["id"] ?? "unknown");
            }

            if ((int?)row["missing_evidence_count"] > 0)
            {
                missingEvidenceIds.Add((string?)row["id"] ?? "unknown");
            }
        }

        var completionReady = completionBlockingIds.Count == 0 && missingEvidenceIds.Count == 0;
        var report = new JsonObject
        {
            ["mode"] = "builddoc_audit",
            ["status"] = completionReady ? "passed" : "attention",
            ["completion_ready"] = completionReady,
            ["generated_at_utc"] = generatedAtUtc.ToString("O"),
            ["source"] = "BuildDoc.md",
            ["truth_table_fields"] = new JsonArray("implemented", "tested_with_real_ue_uefn", "evidence", "remaining_limitation"),
            ["accepted_statuses"] = new JsonArray("passed", "passed_with_documented_limits", "documented_unavailable"),
            ["completion_rule"] = "The project is not complete until every row has an accepted status, completion_blocking=false, and missing_evidence_count=0.",
            ["summary"] = new JsonObject
            {
                ["requirement_count"] = rows.Count,
                ["status_counts"] = statusCounts,
                ["implemented_counts"] = implementedCounts,
                ["tested_with_real_ue_uefn_counts"] = testedCounts,
                ["non_passed_requirement_count"] = nonPassingIds.Count,
                ["completion_blocking_requirement_count"] = completionBlockingIds.Count,
                ["documented_limit_requirement_count"] = documentedLimitIds.Count,
                ["missing_evidence_requirement_count"] = missingEvidenceIds.Count
            },
            ["non_passed_requirement_ids"] = nonPassingIds,
            ["completion_blocking_requirement_ids"] = completionBlockingIds,
            ["documented_limit_requirement_ids"] = documentedLimitIds,
            ["missing_evidence_requirement_ids"] = missingEvidenceIds,
            ["requirements"] = rows
        };

        SaveJson(reportPath, report);

        if (Has(options, "json"))
        {
            Console.WriteLine(report.ToJsonString(JsonOptions));
        }
        else
        {
            Console.WriteLine($"BuildDoc audit: {(completionReady ? "passed" : "attention")}");
            Console.WriteLine($"Requirements: {rows.Count}; completion-blocking: {completionBlockingIds.Count}; non-passed: {nonPassingIds.Count}; missing-evidence rows: {missingEvidenceIds.Count}");

            foreach (var rowNode in rows)
            {
                var row = rowNode!.AsObject();
                var status = (string?)row["status"] ?? "unknown";
                if ((bool?)row["completion_blocking"] != true
                    && (int?)row["missing_evidence_count"] == 0)
                {
                    continue;
                }

                Console.WriteLine($"- {row["id"]}: {status}; blocking={row["completion_blocking"]}; implemented={row["implemented"]}; real_ue_uefn={row["tested_with_real_ue_uefn"]}; limitation={row["remaining_limitation"]}");
            }
        }

        Console.WriteLine($"Report: {reportPath}");
        return completionReady ? 0 : 1;
    }

    private static JsonObject BuildBuildDocAuditRow(BuildDocAuditRequirement requirement)
    {
        var evidence = new JsonArray();
        foreach (var evidencePath in requirement.EvidencePaths)
        {
            evidence.Add(BuildBuildDocAuditEvidenceEntry(evidencePath));
        }

        var missingEvidenceCount = evidence
            .Select(entry => (bool?)entry?["exists"] == true ? 0 : 1)
            .Sum();
        var effectiveStatus = missingEvidenceCount > 0 && string.Equals(requirement.Status, "passed", StringComparison.OrdinalIgnoreCase)
            ? "evidence_missing"
            : requirement.Status;
        var completionBlocking = missingEvidenceCount > 0 || !IsBuildDocAuditStatusAccepted(effectiveStatus);

        return new JsonObject
        {
            ["id"] = requirement.Id,
            ["requirement"] = requirement.Requirement,
            ["implemented"] = requirement.Implemented,
            ["tested_with_real_ue_uefn"] = requirement.TestedWithRealUeUefn,
            ["status"] = effectiveStatus,
            ["declared_status"] = requirement.Status,
            ["completion_blocking"] = completionBlocking,
            ["missing_evidence_count"] = missingEvidenceCount,
            ["remaining_limitation"] = requirement.RemainingLimitation,
            ["evidence"] = evidence
        };
    }

    private static bool IsBuildDocAuditStatusAccepted(string status)
        => status.Equals("passed", StringComparison.OrdinalIgnoreCase)
            || status.Equals("passed_with_documented_limits", StringComparison.OrdinalIgnoreCase)
            || status.Equals("documented_unavailable", StringComparison.OrdinalIgnoreCase);

    private static JsonObject BuildBuildDocAuditEvidenceEntry(string evidencePath)
    {
        var entry = new JsonObject
        {
            ["selector"] = evidencePath
        };

        var resolvedPath = evidencePath.StartsWith("latest-report:", StringComparison.OrdinalIgnoreCase)
            ? ResolveLatestReportSelector(evidencePath["latest-report:".Length..])
            : ResolveBuildDocEvidencePath(evidencePath);
        entry["path"] = resolvedPath ?? "";

        var exists = !string.IsNullOrWhiteSpace(resolvedPath)
            && (File.Exists(resolvedPath) || Directory.Exists(resolvedPath));
        entry["exists"] = exists;

        if (!exists || string.IsNullOrWhiteSpace(resolvedPath))
        {
            return entry;
        }

        if (File.Exists(resolvedPath))
        {
            var info = new FileInfo(resolvedPath);
            entry["kind"] = "file";
            entry["last_write_utc"] = info.LastWriteTimeUtc.ToString("O");
            entry["size_bytes"] = info.Length;

            if (string.Equals(info.Extension, ".json", StringComparison.OrdinalIgnoreCase))
            {
                var parsed = TryLoadJsonObject(resolvedPath);
                entry["json_readable"] = parsed is not null;
                if (parsed is not null)
                {
                    entry["json_status"] = (string?)parsed["status"] ?? "";
                    entry["json_mode"] = (string?)parsed["mode"] ?? "";
                    entry["issue_count"] = (parsed["issues"] as JsonArray)?.Count ?? 0;
                    entry["warning_count"] = (parsed["warnings"] as JsonArray)?.Count ?? 0;
                }
            }
        }
        else
        {
            var info = new DirectoryInfo(resolvedPath);
            entry["kind"] = "directory";
            entry["last_write_utc"] = info.LastWriteTimeUtc.ToString("O");
        }

        return entry;
    }

    private static string ResolveBuildDocEvidencePath(string evidencePath)
    {
        if (Path.IsPathRooted(evidencePath))
        {
            return evidencePath;
        }

        var normalized = evidencePath.Replace('/', Path.DirectorySeparatorChar);
        return Path.GetFullPath(Path.Combine(WorkspaceRoot(), normalized));
    }

    private static string? ResolveLatestReportSelector(string reportPrefix)
    {
        var prefix = reportPrefix.Trim();
        if (string.IsNullOrWhiteSpace(prefix)
            || prefix.Any(c => c == '*' || c == '?' || c == Path.DirectorySeparatorChar || c == Path.AltDirectorySeparatorChar))
        {
            return null;
        }

        var reportsDir = Path.Combine(StateRoot(), "reports");
        if (!Directory.Exists(reportsDir))
        {
            return null;
        }

        return Directory.EnumerateFiles(reportsDir, $"{prefix}-*.json")
            .OrderByDescending(File.GetLastWriteTimeUtc)
            .FirstOrDefault();
    }

    private static void IncrementJsonCount(JsonObject counts, string key)
    {
        if (counts.TryGetPropertyValue(key, out var existing) && existing is not null)
        {
            counts[key] = existing.GetValue<int>() + 1;
            return;
        }

        counts[key] = 1;
    }

    private static int CrashStatus(Dictionary<string, List<string>> options)
    {
        var generatedAtUtc = DateTimeOffset.UtcNow;
        var id = $"{generatedAtUtc:yyyyMMddHHmmss}-{Guid.NewGuid():N}"[..24];
        var config = TryLoadConfig();
        var crashRoots = ResolveUnrealCrashDumpRoots(config).ToList();
        var configRoots = ResolveUnrealCrashReportClientConfigRoots(config).ToList();
        var crashDirectories = EnumerateUnrealCrashDumpDirectories(crashRoots).ToList();
        var latestCrash = crashDirectories.OrderByDescending(x => x.LastWriteUtc).FirstOrDefault();
        var latestUefnCrash = crashDirectories
            .Where(IsUefnCrash)
            .OrderByDescending(x => x.LastWriteUtc)
            .FirstOrDefault();
        var latestAudit = ReadLatestSmokeCrashAudit();
        var latestAuditGeneratedUtc = TryParseDateTimeOffset((string?)latestAudit?["generated_at_utc"]);
        var latestAuditStatus = (string?)latestAudit?["status"];
        var latestAuditNewOrChangedCount = (latestAudit?["new_or_changed_crash_dump_directories"] as JsonArray)?.Count;
        var latestCrashAfterLatestAudit = latestCrash is not null
            && latestAuditGeneratedUtc.HasValue
            && latestCrash.LastWriteUtc > latestAuditGeneratedUtc.Value.UtcDateTime;
        var runningUnrealEditorProcesses = BuildRunningProcessDiagnosticsByProcessName("UnrealEditor");
        var runningUnrealEditorCmdProcesses = BuildRunningProcessDiagnosticsByProcessName("UnrealEditor-Cmd");
        var runningUefnProcesses = BuildRunningProcessDiagnosticsByProcessName("UnrealEditorFortnite-Win64-Shipping");
        var currentSession = BuildCurrentCrashSessionSummary(runningUefnProcesses, crashDirectories, generatedAtUtc);

        string status;
        string interpretation;
        if (latestCrashAfterLatestAudit)
        {
            status = "failed";
            interpretation = "A real Unreal crash dump directory is newer than the latest smoke crash audit. Treat this as a new crash until a fresh audited run proves otherwise.";
        }
        else if (latestCrash is null)
        {
            status = "passed";
            interpretation = "No real Unreal crash dump directories were found under the configured crash roots.";
        }
        else if (latestAudit is null)
        {
            status = "unknown";
            interpretation = "Historical real crash dump directories exist, but no smoke crash audit report was found. Unknown does not count as pass.";
        }
        else if (!string.Equals(latestAuditStatus, "passed", StringComparison.OrdinalIgnoreCase) || latestAuditNewOrChangedCount is null or > 0)
        {
            status = "attention";
            interpretation = "Historical real crash dump directories exist and the latest smoke crash audit is not a clean pass.";
        }
        else
        {
            status = "attention";
            interpretation = "Historical real crash dump directories exist. The latest smoke crash audit found no new or changed dumps in its regression window, but this is not a clean no-crash state.";
        }

        var reportPath = Path.Combine(StateRoot(), "reports", $"CrashStatus-{id}.json");
        var report = new JsonObject
        {
            ["schema_version"] = "1.1.0",
            ["report_type"] = "crash_status",
            ["status"] = status,
            ["generated_at_utc"] = generatedAtUtc.ToString("O"),
            ["interpretation"] = interpretation,
            ["config_loaded"] = config is not null,
            ["policy"] = "Real crash dumps require a Saved/Crashes directory entry with CrashContext.runtime-xml, UEMinidump.dmp, or a crash log. Config-only CrashReportClient UECC directories are diagnostic and do not by themselves prove a crash.",
            ["crash_dump_roots"] = BuildPathRows(crashRoots),
            ["crash_dump_count"] = crashDirectories.Count,
            ["historical_crash_dump_backlog"] = crashDirectories.Count > 0,
            ["latest_real_crash"] = latestCrash is null ? null : BuildCrashDirectoryRow(latestCrash),
            ["latest_real_crash_runtime_evidence"] = latestCrash is null ? null : BuildCrashRuntimeEvidence(latestCrash),
            ["latest_real_uefn_crash"] = latestUefnCrash is null ? null : BuildCrashDirectoryRow(latestUefnCrash),
            ["latest_real_uefn_crash_runtime_evidence"] = latestUefnCrash is null ? null : BuildCrashRuntimeEvidence(latestUefnCrash),
            ["latest_smoke_crash_audit"] = BuildLatestSmokeCrashAuditSummary(latestAudit),
            ["clean_regression_window_since_latest_smoke_audit"] = latestCrash is not null
                && latestAudit is not null
                && string.Equals(latestAuditStatus, "passed", StringComparison.OrdinalIgnoreCase)
                && latestAuditNewOrChangedCount == 0
                && !latestCrashAfterLatestAudit,
            ["latest_real_crash_after_latest_smoke_audit"] = latestCrashAfterLatestAudit,
            ["current_crash_loop_assessment"] = currentSession["crash_loop_assessment"]?.DeepClone(),
            ["current_crash_question_summary"] = BuildCurrentCrashQuestionSummary(currentSession, latestUefnCrash),
            ["current_session"] = currentSession,
            ["running_processes"] = new JsonObject
            {
                ["unreal_editor"] = runningUnrealEditorProcesses,
                ["unreal_editor_cmd"] = runningUnrealEditorCmdProcesses,
                ["uefn_editor"] = runningUefnProcesses
            },
            ["crash_dump_directories"] = new JsonArray(crashDirectories
                .OrderByDescending(x => x.LastWriteUtc)
                .Select(x => BuildCrashDirectoryRow(x))
                .ToArray()),
            ["crash_report_client_config_roots"] = BuildPathRows(configRoots),
            ["crash_report_client_config_directories"] = new JsonArray(EnumerateCrashReportClientConfigDirectories(configRoots)
                .OrderByDescending(x => (string?)x["last_write_utc"])
                .Take(50)
                .ToArray())
        };

        SaveJson(reportPath, report);
        Console.WriteLine($"Crash status: {status}");
        Console.WriteLine($"Interpretation: {interpretation}");
        var currentSessionSummary = (string?)currentSession["summary"];
        if (!string.IsNullOrWhiteSpace(currentSessionSummary))
        {
            Console.WriteLine($"Current session: {currentSessionSummary}");
        }
        if (currentSession["crash_loop_assessment"] is JsonObject crashLoopAssessment)
        {
            var crashLoopStatus = (string?)crashLoopAssessment["status"];
            var crashLoopSummary = (string?)crashLoopAssessment["summary"];
            if (!string.IsNullOrWhiteSpace(crashLoopStatus) && !string.IsNullOrWhiteSpace(crashLoopSummary))
            {
                Console.WriteLine($"Crash-loop assessment: {crashLoopStatus}: {crashLoopSummary}");
            }
        }
        if (latestCrash is not null)
        {
            Console.WriteLine($"Latest real crash: {latestCrash.FullName} ({latestCrash.LastWriteUtc:O})");
            if (!string.IsNullOrWhiteSpace(latestCrash.ErrorMessage))
            {
                Console.WriteLine($"Latest error: {latestCrash.ErrorMessage.Split('\n')[0].Trim()}");
            }
        }
        if (latestUefnCrash is not null)
        {
            var evidence = BuildCrashRuntimeEvidence(latestUefnCrash);
            Console.WriteLine($"Latest UEFN crash classification: {(string?)evidence["classification"]}");
            Console.WriteLine($"Latest UEFN crash evidence: {(string?)evidence["summary"]}");
        }
        Console.WriteLine($"Report: {reportPath}");
        return status.Equals("passed", StringComparison.OrdinalIgnoreCase) ? 0 : 1;
    }

    private static JsonObject BuildCurrentCrashQuestionSummary(JsonObject currentSession, UnrealCrashDirectory? latestUefnCrash)
    {
        var assessment = currentSession["crash_loop_assessment"] as JsonObject;
        var assessmentStatus = (string?)assessment?["status"];
        var currentSessionCrashLoopDetected = (bool?)assessment?["current_session_crash_loop_detected"];
        var historicalRepeatedUefnCrashesDetected = (bool?)assessment?["historical_repeated_uefn_crashes_detected"] == true;
        var latestCrashAfterProcessStart = (bool?)assessment?["latest_real_uefn_crash_after_latest_running_process_start"] == true;
        var summary = assessmentStatus switch
        {
            "not_currently_crash_looping" => "Historical UEFN crash dumps exist, but the running UEFN editor is responding and no UEFN crash dump is newer than its process start.",
            "current_session_crash_detected" => "A UEFN crash dump is newer than the latest running UEFN process start; treat the current session as crashed until rechecked.",
            "running_not_all_responding" => "A UEFN process is present but not all processes report responding; this is a current liveness problem even without a newer crash dump.",
            "not_running_current_loop_unknown" => "UEFN is not currently running, so active crash-loop status cannot be inferred from process liveness.",
            _ => "Current UEFN crash-loop status is unknown; inspect current_session and crash_loop_assessment."
        };

        return new JsonObject
        {
            ["currently_crash_looping"] = currentSessionCrashLoopDetected,
            ["current_crash_loop_status"] = assessmentStatus,
            ["historical_repeated_uefn_crashes_detected"] = historicalRepeatedUefnCrashesDetected,
            ["latest_real_uefn_crash_after_latest_running_process_start"] = latestCrashAfterProcessStart,
            ["latest_real_uefn_crash_utc"] = latestUefnCrash?.LastWriteUtc.ToString("O"),
            ["latest_real_uefn_crash_path"] = latestUefnCrash?.FullName,
            ["latest_real_uefn_crash_error"] = latestUefnCrash?.ErrorMessage,
            ["answer"] = summary
        };
    }

    private static JsonObject BuildCurrentCrashSessionSummary(
        JsonArray runningUefnProcesses,
        IReadOnlyList<UnrealCrashDirectory> crashDirectories,
        DateTimeOffset generatedAtUtc)
    {
        var uefnCrashDirectories = crashDirectories
            .Where(x => string.Equals(x.ExecutableName, "UnrealEditorFortnite-Win64-Shipping", StringComparison.OrdinalIgnoreCase))
            .OrderByDescending(x => x.LastWriteUtc)
            .ToList();
        var latestUefnCrash = uefnCrashDirectories
            .FirstOrDefault();
        var latestRunningUefnStartUtc = TryGetLatestProcessStartUtc(runningUefnProcesses);
        var respondingCount = CountRespondingProcesses(runningUefnProcesses);
        var latestUefnCrashAfterRunningStart = latestUefnCrash is not null
            && latestRunningUefnStartUtc.HasValue
            && latestUefnCrash.LastWriteUtc > latestRunningUefnStartUtc.Value.UtcDateTime;
        var recentWindowStartUtc = generatedAtUtc.UtcDateTime.AddHours(-CrashStatusRecentWindowHours);
        var recentUefnCrashes = uefnCrashDirectories
            .Where(x => x.LastWriteUtc >= recentWindowStartUtc)
            .ToList();

        string status;
        string summary;
        string crashLoopStatus;
        string crashLoopSummary;
        JsonNode? currentSessionCrashLoopDetected;
        if (runningUefnProcesses.Count == 0)
        {
            status = "no_running_uefn_editor";
            summary = "No UEFN editor process is currently running; crash-loop status cannot be inferred from process liveness.";
            crashLoopStatus = "not_running_current_loop_unknown";
            crashLoopSummary = "UEFN is not currently running. Historical crash dumps may exist, but there is no live editor process to classify as actively crash-looping.";
            currentSessionCrashLoopDetected = null;
        }
        else if (latestUefnCrashAfterRunningStart)
        {
            status = "current_session_crash_suspected";
            summary = "A UEFN crash dump is newer than the latest running UEFN process start; treat the current session as suspect.";
            crashLoopStatus = "current_session_crash_detected";
            crashLoopSummary = "A UEFN crash dump is newer than the latest running UEFN process start, so the current editor session has produced a real crash dump.";
            currentSessionCrashLoopDetected = JsonValue.Create(true);
        }
        else if (respondingCount == runningUefnProcesses.Count)
        {
            status = "running_uefn_responding_no_newer_crash";
            summary = "UEFN is currently running and responding, and no UEFN crash dump is newer than the running process start.";
            crashLoopStatus = "not_currently_crash_looping";
            crashLoopSummary = "UEFN is running and responding, and no UEFN crash dump is newer than the running process start.";
            currentSessionCrashLoopDetected = JsonValue.Create(false);
        }
        else
        {
            status = "running_uefn_not_all_responding";
            summary = "At least one UEFN process is running but not responding; inspect the editor before continuing automated verification.";
            crashLoopStatus = "running_not_all_responding";
            crashLoopSummary = "UEFN has a live process but not every process reports responding. This is a current-session liveness problem, but no newer crash dump proves an active crash loop.";
            currentSessionCrashLoopDetected = JsonValue.Create(false);
        }

        var crashLoopAssessment = new JsonObject
        {
            ["status"] = crashLoopStatus,
            ["summary"] = crashLoopSummary,
            ["current_session_crash_loop_detected"] = currentSessionCrashLoopDetected,
            ["historical_repeated_uefn_crashes_detected"] = uefnCrashDirectories.Count > 1,
            ["historical_real_uefn_crash_count"] = uefnCrashDirectories.Count,
            ["recent_window_hours"] = CrashStatusRecentWindowHours,
            ["recent_real_uefn_crash_count"] = recentUefnCrashes.Count,
            ["recent_window_start_utc"] = recentWindowStartUtc.ToString("O"),
            ["latest_running_uefn_process_start_utc"] = latestRunningUefnStartUtc?.ToString("O"),
            ["latest_real_uefn_crash_utc"] = latestUefnCrash?.LastWriteUtc.ToString("O"),
            ["latest_real_uefn_crash_after_latest_running_process_start"] = latestUefnCrashAfterRunningStart,
            ["recent_real_uefn_crashes"] = new JsonArray(recentUefnCrashes
                .Take(8)
                .Select(BuildCrashDirectoryRow)
                .ToArray())
        };

        return new JsonObject
        {
            ["status"] = status,
            ["summary"] = summary,
            ["crash_loop_assessment"] = crashLoopAssessment,
            ["running_uefn_process_count"] = runningUefnProcesses.Count,
            ["responding_uefn_process_count"] = respondingCount,
            ["latest_running_uefn_process_start_utc"] = latestRunningUefnStartUtc?.ToString("O"),
            ["latest_real_uefn_crash_utc"] = latestUefnCrash?.LastWriteUtc.ToString("O"),
            ["latest_real_uefn_crash_name"] = latestUefnCrash?.Name,
            ["latest_real_uefn_crash_after_latest_running_process_start"] = latestUefnCrashAfterRunningStart,
            ["historical_uefn_crash_backlog"] = latestUefnCrash is not null
        };
    }

    private static DateTimeOffset? TryGetLatestProcessStartUtc(JsonArray processes)
    {
        DateTimeOffset? latest = null;
        foreach (var process in processes.OfType<JsonObject>())
        {
            var parsed = TryParseDateTimeOffset((string?)process["start_time_utc"]);
            if (parsed.HasValue && (!latest.HasValue || parsed.Value > latest.Value))
            {
                latest = parsed.Value;
            }
        }

        return latest;
    }

    private static int CountRespondingProcesses(JsonArray processes)
    {
        var count = 0;
        foreach (var process in processes.OfType<JsonObject>())
        {
            if ((bool?)process["responding"] == true)
            {
                count++;
            }
        }

        return count;
    }

    private sealed record UnrealCrashDirectory(
        string Root,
        string Name,
        string FullName,
        DateTime LastWriteUtc,
        bool HasCrashContext,
        bool HasMinidump,
        int LogFileCount,
        string? CrashType,
        string? ErrorMessage,
        string? GameName,
        string? ExecutableName,
        string? EngineMode);

    private static JsonObject? TryLoadConfig()
    {
        var path = ConfigPath();
        if (!File.Exists(path))
        {
            return null;
        }

        try
        {
            return JsonNode.Parse(File.ReadAllText(path))?.AsObject();
        }
        catch
        {
            return null;
        }
    }

    private static IEnumerable<string> ResolveUnrealCrashDumpRoots(JsonObject? config)
    {
        var roots = new List<string>();
        var localAppData = Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData);
        if (!string.IsNullOrWhiteSpace(localAppData))
        {
            roots.Add(Path.Combine(localAppData, "CrashReportClient", "Saved", "Crashes"));
            roots.Add(Path.Combine(localAppData, "UnrealEditorFortnite", "Saved", "Crashes"));
        }

        AddProjectSavedRoot(roots, (string?)config?["sandboxRoot"], "Crashes");
        AddProjectSavedRoot(roots, (string?)config?["uefnRoot"], "Crashes");

        return roots
            .Where(path => !string.IsNullOrWhiteSpace(path))
            .Select(Path.GetFullPath)
            .Distinct(StringComparer.OrdinalIgnoreCase);
    }

    private static IEnumerable<string> ResolveUnrealCrashReportClientConfigRoots(JsonObject? config)
    {
        var roots = new List<string>();
        AddProjectSavedRoot(roots, (string?)config?["sandboxRoot"], Path.Combine("Config", "CrashReportClient"));
        AddProjectSavedRoot(roots, (string?)config?["uefnRoot"], Path.Combine("Config", "CrashReportClient"));
        return roots
            .Where(path => !string.IsNullOrWhiteSpace(path))
            .Select(Path.GetFullPath)
            .Distinct(StringComparer.OrdinalIgnoreCase);
    }

    private static void AddProjectSavedRoot(List<string> roots, string? projectRoot, string savedRelativePath)
    {
        if (string.IsNullOrWhiteSpace(projectRoot))
        {
            return;
        }
        roots.Add(Path.Combine(projectRoot, "Saved", savedRelativePath));
    }

    private static IEnumerable<UnrealCrashDirectory> EnumerateUnrealCrashDumpDirectories(IEnumerable<string> roots)
    {
        foreach (var root in roots.Where(Directory.Exists))
        {
            IEnumerable<string> directories;
            try
            {
                directories = Directory.EnumerateDirectories(root);
            }
            catch
            {
                continue;
            }

            foreach (var directory in directories)
            {
                var crashContextPath = Path.Combine(directory, "CrashContext.runtime-xml");
                var minidumpPath = Path.Combine(directory, "UEMinidump.dmp");
                var logFileCount = CountCrashLogFiles(directory);
                var hasCrashContext = File.Exists(crashContextPath);
                var hasMinidump = File.Exists(minidumpPath);
                if (!hasCrashContext && !hasMinidump && logFileCount == 0)
                {
                    continue;
                }

                var context = hasCrashContext ? ReadCrashContext(crashContextPath) : new JsonObject();
                yield return new UnrealCrashDirectory(
                    root,
                    Path.GetFileName(directory),
                    directory,
                    Directory.GetLastWriteTimeUtc(directory),
                    hasCrashContext,
                    hasMinidump,
                    logFileCount,
                    (string?)context["crash_type"],
                    (string?)context["error_message"],
                    (string?)context["game_name"],
                    (string?)context["executable_name"],
                    (string?)context["engine_mode"]);
            }
        }
    }

    private static int CountCrashLogFiles(string directory)
    {
        try
        {
            return Directory.EnumerateFiles(directory)
                .Count(file => string.Equals(Path.GetExtension(file), ".log", StringComparison.OrdinalIgnoreCase)
                    || string.Equals(Path.GetExtension(file), ".txt", StringComparison.OrdinalIgnoreCase));
        }
        catch
        {
            return 0;
        }
    }

    private static JsonObject ReadCrashContext(string path)
    {
        var result = new JsonObject();
        try
        {
            var doc = XDocument.Load(path);
            result["crash_type"] = FirstCrashContextValue(doc, "CrashType");
            result["error_message"] = FirstCrashContextValue(doc, "ErrorMessage");
            result["game_name"] = FirstCrashContextValue(doc, "GameName");
            result["executable_name"] = FirstCrashContextValue(doc, "ExecutableName");
            result["engine_mode"] = FirstCrashContextValue(doc, "EngineMode");
            result["engine_version"] = FirstCrashContextValue(doc, "EngineVersion");
            result["build_version"] = FirstCrashContextValue(doc, "BuildVersion");
            result["command_line"] = FirstCrashContextValue(doc, "CommandLine");
            result["process_id"] = FirstCrashContextValue(doc, "ProcessId");
            result["seconds_since_start"] = FirstCrashContextValue(doc, "SecondsSinceStart");
        }
        catch (Exception ex)
        {
            result["parse_error"] = ex.Message;
        }
        return result;
    }

    private static string? FirstCrashContextValue(XDocument doc, string elementName)
    {
        return doc.Descendants(elementName)
            .Select(element => element.Value.Trim())
            .FirstOrDefault(value => !string.IsNullOrWhiteSpace(value));
    }

    private static JsonObject BuildCrashDirectoryRow(UnrealCrashDirectory crash)
    {
        return new JsonObject
        {
            ["root"] = crash.Root,
            ["name"] = crash.Name,
            ["full_name"] = crash.FullName,
            ["last_write_utc"] = crash.LastWriteUtc.ToString("O"),
            ["has_crash_context"] = crash.HasCrashContext,
            ["has_minidump"] = crash.HasMinidump,
            ["log_file_count"] = crash.LogFileCount,
            ["crash_type"] = crash.CrashType,
            ["error_message"] = crash.ErrorMessage,
            ["game_name"] = crash.GameName,
            ["executable_name"] = crash.ExecutableName,
            ["engine_mode"] = crash.EngineMode
        };
    }

    private static bool IsUefnCrash(UnrealCrashDirectory crash)
        => string.Equals(crash.ExecutableName, "UnrealEditorFortnite-Win64-Shipping", StringComparison.OrdinalIgnoreCase)
            || crash.FullName.Contains("UnrealEditorFortnite", StringComparison.OrdinalIgnoreCase);

    private static JsonObject BuildCrashRuntimeEvidence(UnrealCrashDirectory crash)
    {
        var contextPath = Path.Combine(crash.FullName, "CrashContext.runtime-xml");
        var context = File.Exists(contextPath) ? ReadCrashContext(contextPath) : new JsonObject();
        var commandLine = (string?)context["command_line"];
        var logPaths = EnumerateCrashLogPaths(crash.FullName).Take(CrashRuntimeEvidenceMaxLogs).ToList();
        var matches = new JsonArray();
        var evidence = new JsonObject
        {
            ["crash_directory"] = crash.FullName,
            ["crash_context_path"] = File.Exists(contextPath) ? contextPath : null,
            ["crash_context_read"] = File.Exists(contextPath),
            ["crash_log_paths"] = new JsonArray(logPaths.Select(path => (JsonNode)path).ToArray()),
            ["executable_name"] = crash.ExecutableName,
            ["engine_mode"] = crash.EngineMode,
            ["engine_version"] = (string?)context["engine_version"],
            ["build_version"] = (string?)context["build_version"],
            ["process_id"] = (string?)context["process_id"],
            ["seconds_since_start"] = (string?)context["seconds_since_start"],
            ["command_line"] = commandLine,
            ["command_line_available_in_crash_context"] = !string.IsNullOrWhiteSpace(commandLine),
            ["error_message"] = crash.ErrorMessage,
            ["access_violation"] = ContainsNormalized(crash.ErrorMessage, "exception_access_violation"),
            ["python_script_plugin_mounted_log"] = false,
            ["python_enabled_log"] = false,
            ["python_enabled_via_user_settings_log"] = false,
            ["python_lifecycle_dynamic_config_logged"] = false,
            ["python_interpreter_initialized_log"] = false,
            ["startup_script_logged"] = false,
            ["codex_bridge_logged"] = false,
            ["http_bridge_logged"] = false,
            ["python_remote_execution_logged"] = false,
            ["execute_python_script_marker_logged"] = false,
            ["execute_python_script_marker_in_command_line"] = CommandLineContainsSwitch(commandLine, "-ExecutePythonScript"),
            ["python_commandlet_marker_in_command_line"] = ContainsNormalized(commandLine, "pythonscriptcommandlet")
                || ContainsNormalized(commandLine, "-run=pythonscript"),
            ["matches"] = matches
        };

        foreach (var logPath in logPaths)
        {
            ScanCrashLogEvidence(logPath, evidence, matches);
        }

        evidence["classification"] = ClassifyCrashRuntimeEvidence(crash, evidence);
        evidence["direct_script_cause_proven_by_this_crash_folder"] =
            (bool?)evidence["execute_python_script_marker_in_command_line"] == true
            || (bool?)evidence["execute_python_script_marker_logged"] == true;
        evidence["bridge_activation_proven_by_this_crash_folder"] =
            (bool?)evidence["codex_bridge_logged"] == true
            || (bool?)evidence["http_bridge_logged"] == true
            || (bool?)evidence["startup_script_logged"] == true;
        evidence["summary"] = BuildCrashRuntimeEvidenceSummary(crash, evidence);
        return evidence;
    }

    private static IEnumerable<string> EnumerateCrashLogPaths(string crashDirectory)
    {
        if (string.IsNullOrWhiteSpace(crashDirectory) || !Directory.Exists(crashDirectory))
        {
            yield break;
        }

        IEnumerable<string> files;
        try
        {
            files = Directory.EnumerateFiles(crashDirectory)
                .Where(file => string.Equals(Path.GetExtension(file), ".log", StringComparison.OrdinalIgnoreCase)
                    || string.Equals(Path.GetExtension(file), ".txt", StringComparison.OrdinalIgnoreCase))
                .OrderByDescending(File.GetLastWriteTimeUtc)
                .ToList();
        }
        catch
        {
            yield break;
        }

        foreach (var file in files)
        {
            yield return file;
        }
    }

    private static void ScanCrashLogEvidence(string logPath, JsonObject evidence, JsonArray matches)
    {
        try
        {
            using var stream = new FileStream(logPath, FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete);
            using var reader = new StreamReader(stream, Encoding.UTF8, detectEncodingFromByteOrderMarks: true);
            var lineNumber = 0;
            string? line;
            while ((line = reader.ReadLine()) is not null)
            {
                lineNumber++;
                var text = NormalizeEvidenceText(line);
                if (text.Contains("mounting engine plugin pythonscriptplugin", StringComparison.Ordinal))
                {
                    SetCrashEvidenceFlag(evidence, matches, logPath, lineNumber, line, "python_script_plugin_mounted_log");
                }
                if (text.Contains("logpython:", StringComparison.Ordinal)
                    && text.Contains("python enabled", StringComparison.Ordinal))
                {
                    SetCrashEvidenceFlag(evidence, matches, logPath, lineNumber, line, "python_enabled_log");
                    if (text.Contains("pythonscriptpluginusersettings", StringComparison.Ordinal)
                        || text.Contains("user settings", StringComparison.Ordinal))
                    {
                        SetCrashEvidenceFlag(evidence, matches, logPath, lineNumber, line, "python_enabled_via_user_settings_log");
                    }
                }
                if (text.Contains("engine.python.ispythonlifecycledynamic:1", StringComparison.Ordinal))
                {
                    SetCrashEvidenceFlag(evidence, matches, logPath, lineNumber, line, "python_lifecycle_dynamic_config_logged");
                }
                if (text.Contains("logpython:", StringComparison.Ordinal)
                    && (text.Contains("using python", StringComparison.Ordinal)
                        || text.Contains("python interpreter", StringComparison.Ordinal)
                        || text.Contains("initialized", StringComparison.Ordinal)))
                {
                    SetCrashEvidenceFlag(evidence, matches, logPath, lineNumber, line, "python_interpreter_initialized_log");
                }
                if (text.Contains("running start-up script", StringComparison.Ordinal)
                    || text.Contains("python start-up scripts", StringComparison.Ordinal)
                    || text.Contains("startupscripts", StringComparison.Ordinal)
                    || text.Contains("init_unreal.py", StringComparison.Ordinal)
                    || text.Contains("codex_uefn_verify_startup", StringComparison.Ordinal))
                {
                    SetCrashEvidenceFlag(evidence, matches, logPath, lineNumber, line, "startup_script_logged");
                }
                if (text.Contains("codex_uefn", StringComparison.Ordinal))
                {
                    SetCrashEvidenceFlag(evidence, matches, logPath, lineNumber, line, "codex_bridge_logged");
                }
                if (text.Contains("codex_uefn_verify_http_bridge", StringComparison.Ordinal)
                    || text.Contains("codex uefn http", StringComparison.Ordinal)
                    || text.Contains("http bridge", StringComparison.Ordinal))
                {
                    SetCrashEvidenceFlag(evidence, matches, logPath, lineNumber, line, "http_bridge_logged");
                }
                if (text.Contains("logpythonremoteexecution", StringComparison.Ordinal)
                    || text.Contains("pythonremote", StringComparison.Ordinal)
                    || text.Contains("python remote execution", StringComparison.Ordinal))
                {
                    SetCrashEvidenceFlag(evidence, matches, logPath, lineNumber, line, "python_remote_execution_logged");
                }
                if (text.Contains("-executepythonscript", StringComparison.Ordinal)
                    || text.Contains("executepythonscript", StringComparison.Ordinal)
                    || text.Contains("execute python script", StringComparison.Ordinal))
                {
                    SetCrashEvidenceFlag(evidence, matches, logPath, lineNumber, line, "execute_python_script_marker_logged");
                }
            }
        }
        catch (Exception ex)
        {
            AddCrashEvidenceMatch(matches, logPath, 0, "read_error", ex.Message);
        }
    }

    private static void SetCrashEvidenceFlag(JsonObject evidence, JsonArray matches, string path, int lineNumber, string line, string label)
    {
        evidence[label] = true;
        AddCrashEvidenceMatch(matches, path, lineNumber, label, line);
    }

    private static void AddCrashEvidenceMatch(JsonArray matches, string path, int lineNumber, string label, string line)
    {
        if (matches.Count >= CrashRuntimeEvidenceMaxMatches)
        {
            return;
        }
        matches.Add(new JsonObject
        {
            ["path"] = path,
            ["line_number"] = lineNumber,
            ["label"] = label,
            ["text"] = Truncate(line.Trim(), 700)
        });
    }

    private static string ClassifyCrashRuntimeEvidence(UnrealCrashDirectory crash, JsonObject evidence)
    {
        var uefn = IsUefnCrash(crash);
        var directScript = (bool?)evidence["execute_python_script_marker_in_command_line"] == true
            || (bool?)evidence["execute_python_script_marker_logged"] == true;
        var pythonCommandlet = (bool?)evidence["python_commandlet_marker_in_command_line"] == true;
        var bridge = (bool?)evidence["codex_bridge_logged"] == true
            || (bool?)evidence["http_bridge_logged"] == true
            || (bool?)evidence["startup_script_logged"] == true;
        var pythonEnabled = (bool?)evidence["python_enabled_log"] == true;
        var pythonInitialized = (bool?)evidence["python_interpreter_initialized_log"] == true;

        if (uefn && directScript)
        {
            return "uefn_direct_execute_python_script_crash_evidence";
        }
        if (uefn && pythonCommandlet)
        {
            return "uefn_python_commandlet_crash_evidence";
        }
        if (uefn && bridge)
        {
            return "uefn_bridge_or_startup_script_marker_present_in_crash_log";
        }
        if (uefn && pythonEnabled && !pythonInitialized)
        {
            return "uefn_python_enabled_without_interpreter_initialization_evidence";
        }
        if (uefn)
        {
            return "uefn_crash_without_bridge_activation_evidence";
        }
        if (directScript)
        {
            return "unreal_direct_execute_python_script_crash_evidence";
        }
        return "unreal_crash_evidence";
    }

    private static string BuildCrashRuntimeEvidenceSummary(UnrealCrashDirectory crash, JsonObject evidence)
    {
        var uefn = IsUefnCrash(crash);
        var directScript = (bool?)evidence["direct_script_cause_proven_by_this_crash_folder"] == true;
        var bridge = (bool?)evidence["bridge_activation_proven_by_this_crash_folder"] == true;
        var pythonEnabled = (bool?)evidence["python_enabled_log"] == true;
        var pythonInitialized = (bool?)evidence["python_interpreter_initialized_log"] == true;
        var accessViolation = (bool?)evidence["access_violation"] == true;

        if (uefn && directScript)
        {
            return "This UEFN crash folder contains direct ExecutePythonScript evidence, so it is unsafe as a production verification runtime.";
        }
        if (uefn && pythonEnabled && !pythonInitialized && !bridge)
        {
            return accessViolation
                ? "This UEFN crash folder proves an access violation and settings-level Python enablement, but it does not prove Python interpreter initialization, Codex bridge startup, or HTTP bridge activation."
                : "This UEFN crash folder proves settings-level Python enablement, but it does not prove Python interpreter initialization, Codex bridge startup, or HTTP bridge activation.";
        }
        if (uefn && !bridge)
        {
            return "This UEFN crash folder does not contain Codex bridge, startup-script, or HTTP bridge activation evidence.";
        }
        return "Crash folder evidence was captured; inspect classification and matches for runtime markers.";
    }

    private static bool ContainsNormalized(string? value, string needle)
        => !string.IsNullOrWhiteSpace(value)
            && NormalizeEvidenceText(value).Contains(NormalizeEvidenceText(needle), StringComparison.Ordinal);

    private static IReadOnlyDictionary<string, DateTime> SnapshotUnrealCrashDumpDirectories(JsonObject? config)
    {
        var snapshot = new Dictionary<string, DateTime>(StringComparer.OrdinalIgnoreCase);
        foreach (var crash in EnumerateUnrealCrashDumpDirectories(ResolveUnrealCrashDumpRoots(config)))
        {
            snapshot[crash.FullName] = crash.LastWriteUtc;
        }
        return snapshot;
    }

    private static JsonObject BuildUnrealCrashDumpDelta(JsonObject? config, IReadOnlyDictionary<string, DateTime> baseline)
    {
        var current = EnumerateUnrealCrashDumpDirectories(ResolveUnrealCrashDumpRoots(config))
            .OrderByDescending(x => x.LastWriteUtc)
            .ToList();
        var changed = current
            .Where(crash => !baseline.TryGetValue(crash.FullName, out var previousWriteUtc)
                || crash.LastWriteUtc > previousWriteUtc)
            .Select(BuildCrashDirectoryRow)
            .ToArray();

        return new JsonObject
        {
            ["baseline_crash_dump_count"] = baseline.Count,
            ["current_crash_dump_count"] = current.Count,
            ["new_or_changed_crash_dump_count"] = changed.Length,
            ["new_or_changed_crash_dump_directories"] = new JsonArray(changed),
            ["latest_crash_dump"] = current.Count == 0 ? null : BuildCrashDirectoryRow(current[0])
        };
    }

    private static JsonArray BuildPathRows(IEnumerable<string> paths)
    {
        return new JsonArray(paths.Select(path => new JsonObject
        {
            ["path"] = path,
            ["exists"] = Directory.Exists(path)
        }).ToArray());
    }

    private static IEnumerable<JsonObject> EnumerateCrashReportClientConfigDirectories(IEnumerable<string> roots)
    {
        foreach (var root in roots.Where(Directory.Exists))
        {
            IEnumerable<string> directories;
            try
            {
                directories = Directory.EnumerateDirectories(root, "UECC-*");
            }
            catch
            {
                continue;
            }

            foreach (var directory in directories)
            {
                var crashContextPath = Path.Combine(directory, "CrashContext.runtime-xml");
                var minidumpPath = Path.Combine(directory, "UEMinidump.dmp");
                var logFileCount = CountCrashLogFiles(directory);
                yield return new JsonObject
                {
                    ["root"] = root,
                    ["name"] = Path.GetFileName(directory),
                    ["full_name"] = directory,
                    ["last_write_utc"] = Directory.GetLastWriteTimeUtc(directory).ToString("O"),
                    ["has_crash_context"] = File.Exists(crashContextPath),
                    ["has_minidump"] = File.Exists(minidumpPath),
                    ["log_file_count"] = logFileCount,
                    ["diagnostic_only"] = !File.Exists(crashContextPath) && !File.Exists(minidumpPath) && logFileCount == 0
                };
            }
        }
    }

    private static JsonObject? ReadLatestSmokeCrashAudit()
    {
        var reportsDir = Path.Combine(StateRoot(), "reports");
        if (!Directory.Exists(reportsDir))
        {
            return null;
        }

        var path = Directory.EnumerateFiles(reportsDir, "RealSmokeCrashAudit-*.json")
            .OrderByDescending(File.GetLastWriteTimeUtc)
            .FirstOrDefault();
        if (path is null)
        {
            return null;
        }

        try
        {
            var audit = JsonNode.Parse(File.ReadAllText(path))?.AsObject();
            if (audit is not null)
            {
                audit["report_path"] = path;
            }
            return audit;
        }
        catch
        {
            return new JsonObject
            {
                ["report_path"] = path,
                ["status"] = "unreadable"
            };
        }
    }

    private static JsonObject? BuildLatestSmokeCrashAuditSummary(JsonObject? audit)
    {
        if (audit is null)
        {
            return null;
        }

        var newOrChanged = audit["new_or_changed_crash_dump_directories"] as JsonArray;
        return new JsonObject
        {
            ["report_path"] = (string?)audit["report_path"],
            ["status"] = (string?)audit["status"],
            ["run_id"] = (string?)audit["run_id"],
            ["generated_at_utc"] = (string?)audit["generated_at_utc"],
            ["context"] = (string?)audit["context"],
            ["baseline_crash_dump_count"] = (int?)audit["baseline_crash_dump_count"],
            ["current_crash_dump_count"] = (int?)audit["current_crash_dump_count"],
            ["new_or_changed_crash_dump_count"] = newOrChanged?.Count
        };
    }

    private static DateTimeOffset? TryParseDateTimeOffset(string? value)
    {
        return DateTimeOffset.TryParse(value, CultureInfo.InvariantCulture, DateTimeStyles.AssumeUniversal, out var parsed)
            ? parsed.ToUniversalTime()
            : null;
    }

    private static JsonArray BuildRunningProcessDiagnosticsByProcessName(string processName)
    {
        var processes = new JsonArray();
        try
        {
            foreach (var process in Process.GetProcessesByName(processName))
            {
                using (process)
                {
                    var item = new JsonObject
                    {
                        ["process_id"] = process.Id,
                        ["process_name"] = process.ProcessName
                    };
                    try
                    {
                        item["start_time_utc"] = process.StartTime.ToUniversalTime().ToString("O");
                    }
                    catch (Exception ex) when (ex is InvalidOperationException or System.ComponentModel.Win32Exception)
                    {
                        item["start_time_unavailable"] = ex.GetType().Name;
                    }
                    try
                    {
                        item["responding"] = process.Responding;
                    }
                    catch (Exception ex) when (ex is InvalidOperationException or System.ComponentModel.Win32Exception)
                    {
                        item["responding_unavailable"] = ex.GetType().Name;
                    }
                    try
                    {
                        item["main_window_title"] = process.MainWindowTitle;
                    }
                    catch (Exception ex) when (ex is InvalidOperationException or System.ComponentModel.Win32Exception)
                    {
                        item["main_window_title_unavailable"] = ex.GetType().Name;
                    }
                    processes.Add(item);
                }
            }
        }
        catch
        {
            // Best effort host diagnostics; crash-status still reports filesystem evidence.
        }
        return processes;
    }

    private static int Discover()
    {
        var result = new JsonObject
        {
            ["workspace"] = WorkspaceRoot(),
            ["unrealEditorCmd"] = new JsonArray(FindFiles(
                [@"C:\Program Files\Epic Games", @"C:\Program Files\Unreal Engine", @"C:\Program Files (x86)\Epic Games"],
                "UnrealEditor-Cmd.exe").Select(x => JsonValue.Create(x)).ToArray()),
            ["unrealProjects"] = new JsonArray(FindFiles([Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.MyDocuments), "Unreal Projects")], "*.uproject").Select(x => JsonValue.Create(x)).ToArray()),
            ["uefnProjects"] = new JsonArray(FindFiles([Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.MyDocuments), "Fortnite Projects")], "*.uefnproject").Select(x => JsonValue.Create(x)).ToArray()),
            ["epicManifests"] = ReadEpicManifests()
        };
        Console.WriteLine(result.ToJsonString(JsonOptions));
        return 0;
    }

    private static IEnumerable<string> FindFiles(IEnumerable<string> roots, string pattern)
    {
        foreach (var root in roots.Where(Directory.Exists))
        {
            IEnumerable<string> files;
            try
            {
                files = Directory.EnumerateFiles(root, pattern, SearchOption.AllDirectories);
            }
            catch
            {
                continue;
            }

            foreach (var file in files)
            {
                yield return Path.GetFullPath(file);
            }
        }
    }

    private static JsonArray ReadEpicManifests()
    {
        var array = new JsonArray();
        var manifestRoot = @"C:\ProgramData\Epic\EpicGamesLauncher\Data\Manifests";
        if (!Directory.Exists(manifestRoot))
        {
            return array;
        }

        foreach (var file in Directory.EnumerateFiles(manifestRoot, "*.item"))
        {
            try
            {
                var json = JsonNode.Parse(File.ReadAllText(file))!.AsObject();
                array.Add(new JsonObject
                {
                    ["displayName"] = (string?)json["DisplayName"],
                    ["appName"] = (string?)json["AppName"],
                    ["installLocation"] = (string?)json["InstallLocation"],
                    ["appVersionString"] = (string?)json["AppVersionString"],
                    ["manifest"] = file
                });
            }
            catch
            {
                // Ignore malformed launcher metadata.
            }
        }
        return array;
    }

    private static int Init(Dictionary<string, List<string>> options)
    {
        var sandbox = Path.GetFullPath(Get(options, "sandbox") ?? FindFiles([Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.MyDocuments), "Unreal Projects")], "*.uproject").FirstOrDefault() ?? "");
        var uefn = Path.GetFullPath(Get(options, "uefn") ?? FindFiles([Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.MyDocuments), "Fortnite Projects")], "*.uefnproject").FirstOrDefault() ?? "");
        var editorCmd = Path.GetFullPath(Get(options, "editor-cmd") ?? Get(options, "ue-cmd") ?? FindFiles([@"C:\Program Files\Epic Games"], "UnrealEditor-Cmd.exe").FirstOrDefault() ?? "");

        if (!File.Exists(sandbox) || !sandbox.EndsWith(".uproject", StringComparison.OrdinalIgnoreCase))
        {
            return Fail($"Sandbox .uproject not found: {sandbox}");
        }
        if (!File.Exists(uefn) || !uefn.EndsWith(".uefnproject", StringComparison.OrdinalIgnoreCase))
        {
            return Fail($"UEFN .uefnproject not found: {uefn}");
        }
        if (!File.Exists(editorCmd))
        {
            return Fail($"UnrealEditor-Cmd.exe not found: {editorCmd}");
        }

        var uefnRoot = Path.GetDirectoryName(uefn)!;
        var uefnContent = Path.Combine(uefnRoot, "Content");
        if (!Directory.Exists(uefnContent))
        {
            return Fail($"UEFN Content folder not found: {uefnContent}");
        }

        var config = new JsonObject
        {
            ["schemaVersion"] = "1.0.0",
            ["workspace"] = WorkspaceRoot(),
            ["sandboxProject"] = sandbox,
            ["sandboxRoot"] = Path.GetDirectoryName(sandbox),
            ["unrealEditorCmd"] = editorCmd,
            ["unrealEditorExe"] = ResolveSiblingExecutable(editorCmd, "UnrealEditor.exe"),
            ["engineRoot"] = Directory.GetParent(Directory.GetParent(Directory.GetParent(editorCmd)!.FullName)!.FullName)!.FullName,
            ["uefnProject"] = uefn,
            ["uefnRoot"] = uefnRoot,
            ["uefnContentPath"] = uefnContent,
            ["unrealEditorFortniteExe"] = ResolveDefaultUefnEditorExe(),
            ["createdUtc"] = DateTimeOffset.UtcNow.ToString("O")
        };
        SaveJson(ConfigPath(), config);
        Console.WriteLine($"Wrote {ConfigPath()}");
        return 0;
    }

    private static int PrepareUefnBridge(Dictionary<string, List<string>> options)
    {
        var config = LoadConfig();
        var id = $"{DateTimeOffset.UtcNow:yyyyMMddHHmmss}-{Guid.NewGuid():N}"[..24];
        var reportPath = Path.Combine(StateRoot(), "reports", $"PrepareUefnBridge-{id}.json");
        var uefnProjectPath = (string?)config["uefnProject"] ?? throw new InvalidOperationException("config.uefnProject is missing");
        var uefnExe = ResolveUefnEditorExe(config);
        var pythonProjectAlreadyEnabled = EnsureUefnProjectPythonEnabled(config);
        var localProjectPythonUserSetting = EnsureUefnLocalProjectPythonUserSetting(config);
        var remoteConfigPath = EnsureUefnPythonRemoteExecutionConfig(config);
        var revisionControlIgnore = EnsureUefnBridgeRevisionControlIgnore(config);
        var configVerification = BuildUefnPythonConfigVerification(config, remoteConfigPath);
        var userRemoteConfigPath = ResolveUefnPythonUserConfigPath();
        var userConfigVerification = BuildUefnPythonConfigVerification(config, userRemoteConfigPath);
        var legacyUserRemoteConfigPath = ResolveUefnPythonLegacyUserConfigPath();
        var legacyUserConfigVerification = BuildUefnPythonConfigVerification(config, legacyUserRemoteConfigPath);
        var configVerified =
            string.Equals((string?)configVerification["status"], "passed", StringComparison.OrdinalIgnoreCase)
            && string.Equals((string?)userConfigVerification["status"], "passed", StringComparison.OrdinalIgnoreCase)
            && string.Equals((string?)legacyUserConfigVerification["status"], "passed", StringComparison.OrdinalIgnoreCase);
        var startupBridgePath = EnsureUefnStartupVerificationBridge(config);
        var pythonDir = Path.GetDirectoryName(startupBridgePath) ?? "";
        var initPath = Path.Combine(pythonDir, "init_unreal.py");
        var startupScriptPath = Path.Combine(pythonDir, "codex_uefn_verify_startup.py");
        var manualBridgeScriptPath = Path.Combine(pythonDir, "codex_uefn_verify_manual.py");
        var httpBridgeScriptPath = Path.Combine(pythonDir, "codex_uefn_verify_http_bridge.py");
        var activationProbeScriptPath = BuildUefnPythonActivationProbeScriptPath(config);
        var activationProbeStatusPath = BuildUefnPythonActivationProbeStatusPath(config);
        var packageInitPath = BuildUefnBridgePackageInitPath(config);
        var manualBridgeStartCommand = BuildUefnManualBridgeStartCommand(config);
        var packageBridgePythonConsoleCommand = BuildUefnPackageBridgePythonConsoleCommand(config);
        var manualBridgePythonConsoleCommand = BuildUefnManualBridgePythonConsoleCommand(config);
        var manualBridgeUnrealConsoleCommand = BuildUefnManualBridgeUnrealConsoleCommand(config);
        var httpBridgePythonConsoleCommand = BuildUefnHttpBridgePythonConsoleCommand(config);
        var httpBridgeUnrealConsoleCommand = BuildUefnHttpBridgeUnrealConsoleCommand(config);
        var activationProbePythonConsoleCommand = BuildUefnPythonActivationProbePythonConsoleCommand(config);
        var activationProbeUnrealConsoleCommand = BuildUefnPythonActivationProbeUnrealConsoleCommand(config);
        var operatorActivationGuidance = BuildUefnBridgeOperatorActivationGuidance(config);
        var callbackPolicy = BuildUefnBridgeCallbackPolicy(uefnExe);
        var syntaxChecks = BuildUefnPythonSyntaxChecks(
            config,
            [
                ("startup_bridge_module", startupBridgePath),
                ("startup_script", startupScriptPath),
                ("startup_init_unreal", initPath),
                ("package_bridge_init", packageInitPath),
                ("python_activation_probe_script", activationProbeScriptPath),
                ("manual_bridge_script", manualBridgeScriptPath),
                ("http_verification_bridge_script", httpBridgeScriptPath)
            ]);
        var syntaxPassed = PythonSyntaxChecksPassed(syntaxChecks);
        var runningUefnProcesses = GetRunningProcessIdsByExecutableName(uefnExe);
        var runtimeDiagnostics = BuildUefnVerificationHostRuntimeDiagnostics(config, uefnExe);
        var pythonActivationSurface = BuildUefnPythonActivationSurfaceDiagnostics(config, uefnExe, runtimeDiagnostics);
        var pythonActivationStatus = ((string?)pythonActivationSurface["status"] ?? "").Trim();
        var fullPackageLoadVerificationAvailable = (bool?)pythonActivationSurface["full_package_load_verification_available"] == true;
        var pythonRemoteExecutionSocketStatus = ((string?)runtimeDiagnostics["python_remote_execution_socket_status"] ?? "").Trim();
        var pythonRemoteExecutionSocketBound = (bool?)runtimeDiagnostics["python_remote_execution_socket_bound_by_uefn"] == true;
        var localProjectPythonSettingReloadRequired = (bool?)runtimeDiagnostics["local_project_python_user_setting_reload_required"] == true;
        var nextActions = new JsonArray();
        if (fullPackageLoadVerificationAvailable)
        {
            nextActions.Add("A bridge-capable UEFN runtime is already proven. Run verify-uefn --packet <packet-id-or-path> --runtime http-bridge, or pending-status for an already queued request.");
        }
        else if (localProjectPythonSettingReloadRequired)
        {
            nextActions.Add("Restart or reopen the configured UEFN project so it can load the current local per-project Python permission and bridge config.");
            nextActions.Add("After the reopen, rerun uefn-readiness; do not run bridge commands until interpreter initialization, a running HTTP bridge, a Python remote node, or another real in-editor activation surface is proven.");
        }
        else if (string.Equals(pythonActivationStatus, "python_enabled_interpreter_not_initialized", StringComparison.OrdinalIgnoreCase))
        {
            nextActions.Add("Do not run package/manual/HTTP bridge commands as if this editor is bridge-ready; current live evidence is settings-level Python without interpreter initialization.");
            nextActions.Add("Find or enable a real in-editor Python activation surface, then rerun uefn-readiness before package-load verification.");
            nextActions.Add("Use verify-uefn --runtime reflection only as partial UEFN-generated visibility evidence until full package-load verification is available.");
        }
        else if (string.Equals(pythonActivationStatus, "python_available_activation_not_observed", StringComparison.OrdinalIgnoreCase))
        {
            nextActions.Add("Start the HTTP or package bridge from a real loaded-editor Python surface, then rerun verify-uefn with --runtime http-bridge or pending-status.");
        }
        else if (string.Equals(pythonActivationStatus, "python_probe_observed_bridge_not_started", StringComparison.OrdinalIgnoreCase))
        {
            nextActions.Add("The minimal Python activation probe ran in this UEFN session. Start httpBridgePythonConsoleCommand or packageBridgePythonConsoleCommand from the same Python surface, then run verify-uefn --packet <packet-id-or-path> --runtime http-bridge.");
        }
        else if (string.Equals(pythonActivationStatus, "needs_open_uefn_editor", StringComparison.OrdinalIgnoreCase))
        {
            nextActions.Add("Open the configured UEFN project, then rerun uefn-readiness before using the generated bridge commands.");
        }
        else
        {
            nextActions.Add("UEFN Python activation is not proven; do not treat bridge preparation as UEFN ingestion verification.");
        }
        if (((int?)runtimeDiagnostics["running_uefn_process_count"] ?? 0) > 0
            && !pythonRemoteExecutionSocketBound)
        {
            nextActions.Add("Do not use Python remote execution for this live UEFN session until pythonRemoteExecutionSocketStatus reports bound_by_uefn; UdpMessaging alone is not enough.");
        }
        var issues = new JsonArray();
        if (!syntaxPassed)
        {
            issues.Add(new JsonObject
            {
                ["severity"] = "error",
                ["code"] = "uefn.bridge_python_syntax_failed",
                ["message"] = "UEFN startup bridge Python failed syntax compilation with the UEFN-bundled Python runtime."
            });
        }
        if (!configVerified)
        {
            issues.Add(new JsonObject
            {
                ["severity"] = "error",
                ["code"] = "uefn.bridge_config_verification_failed",
                ["message"] = "UEFN project Python bridge config was written but did not read back with all required settings."
            });
        }
        if (!UefnBridgeRevisionControlIgnorePassed(revisionControlIgnore))
        {
            issues.Add(new JsonObject
            {
                ["severity"] = "error",
                ["code"] = "uefn.bridge_revision_control_ignore_failed",
                ["message"] = "UEFN .urcignore could not be aligned to keep verification-only Content/Python bridge files out of UEFN revision control."
            });
        }

        var report = new JsonObject
        {
            ["schemaVersion"] = "1.0.0",
            ["tool"] = "CodexUefnTools.Cli",
            ["mode"] = "prepare_uefn_bridge",
            ["status"] = syntaxPassed && configVerified && UefnBridgeRevisionControlIgnorePassed(revisionControlIgnore) ? "completed" : "failed",
            ["createdUtc"] = DateTimeOffset.UtcNow.ToString("O"),
            ["uefnProject"] = uefnProjectPath,
            ["pythonProjectAlreadyEnabled"] = pythonProjectAlreadyEnabled,
            ["localProjectPythonUserSetting"] = localProjectPythonUserSetting,
            ["remoteExecutionConfigPath"] = remoteConfigPath,
            ["remoteExecutionUserConfigPath"] = userRemoteConfigPath,
            ["remoteExecutionLegacyUserConfigPath"] = legacyUserRemoteConfigPath,
            ["configVerification"] = configVerification,
            ["userConfigVerification"] = userConfigVerification,
            ["legacyUserConfigVerification"] = legacyUserConfigVerification,
            ["revisionControlIgnore"] = revisionControlIgnore,
            ["startupBridgePath"] = startupBridgePath,
            ["startupScriptPath"] = startupScriptPath,
            ["startupInitPath"] = initPath,
            ["packageBridgeInitPath"] = packageInitPath,
            ["pythonActivationProbeScriptPath"] = activationProbeScriptPath,
            ["pythonActivationProbeStatusPath"] = activationProbeStatusPath,
            ["pythonActivationProbeStatus"] = BuildJsonFileSnapshot(activationProbeStatusPath),
            ["manualBridgeScriptPath"] = manualBridgeScriptPath,
            ["httpBridgeScriptPath"] = httpBridgeScriptPath,
            ["manualBridgeStartCommand"] = manualBridgeStartCommand,
            ["packageBridgePythonConsoleCommand"] = packageBridgePythonConsoleCommand,
            ["manualBridgePythonConsoleCommand"] = manualBridgePythonConsoleCommand,
            ["manualBridgeUnrealConsoleCommand"] = manualBridgeUnrealConsoleCommand,
            ["httpBridgePythonConsoleCommand"] = httpBridgePythonConsoleCommand,
            ["httpBridgeUnrealConsoleCommand"] = httpBridgeUnrealConsoleCommand,
            ["pythonActivationProbePythonConsoleCommand"] = activationProbePythonConsoleCommand,
            ["pythonActivationProbeUnrealConsoleCommand"] = activationProbeUnrealConsoleCommand,
            ["operatorActivationGuidance"] = operatorActivationGuidance,
            ["bridgeCallbackPolicy"] = callbackPolicy,
            ["pythonSyntaxChecks"] = syntaxChecks,
            ["remoteExecutionSettings"] = new JsonObject
            {
                ["section"] = "/Script/PythonScriptPlugin.PythonScriptPluginSettings",
                ["bRemoteExecution"] = true,
                ["RemoteExecutionMulticastGroupEndpoint"] = UefnPythonRemoteExecutionMulticastGroupEndpoint,
                ["RemoteExecutionMulticastBindAddress"] = UefnPythonRemoteExecutionMulticastBindAddress,
                ["RemoteExecutionMulticastTtl"] = 0,
                ["bRunPipInstallOnStartup"] = false,
                ["additionalPath"] = string.IsNullOrWhiteSpace((string?)config["uefnContentPath"])
                    ? null
                    : ToUnrealConfigPath(Path.Combine((string?)config["uefnContentPath"] ?? "", "Python")),
                ["startupScriptFile"] = "codex_uefn_verify_startup.py",
                ["startupScriptCommand"] = UefnStartupScriptConfigCommand
            },
            ["runningUefnProcessIds"] = runningUefnProcesses,
            ["runtimeDiagnostics"] = runtimeDiagnostics,
            ["pythonActivationStatus"] = pythonActivationStatus,
            ["fullPackageLoadVerificationAvailable"] = fullPackageLoadVerificationAvailable,
            ["pythonRemoteExecutionSocketStatus"] = pythonRemoteExecutionSocketStatus,
            ["pythonRemoteExecutionSocketBoundByUefn"] = pythonRemoteExecutionSocketBound,
            ["pythonActivationSurface"] = pythonActivationSurface,
            ["requiresEditorRestart"] = (bool?)runtimeDiagnostics["restart_required_for_running_processes"] == true,
            ["issues"] = issues,
            ["nextActions"] = nextActions,
            ["nextVerificationCommand"] = "verify-uefn --packet <packet-id-or-path> --runtime auto",
            ["manualBridgeInstructions"] = new JsonArray
            {
                "These commands are generated for a real loaded-editor Python surface; bridge preparation alone does not prove UEFN package ingestion.",
                "If the UEFN command surface is uncertain, run pythonActivationProbePythonConsoleCommand or pythonActivationProbeUnrealConsoleCommand first and rerun uefn-readiness; a current-session probe only proves Python input reached UEFN, not package-load verification.",
                "Run httpBridgePythonConsoleCommand, packageBridgePythonConsoleCommand, or manualBridgePythonConsoleCommand only after uefn-readiness proves Python interpreter initialization, a running HTTP bridge, a Python remote node, or another real in-editor activation surface.",
                "If readiness remains settings-only, keep package-load verification failed closed and use verify-uefn --runtime reflection only as partial UEFN-generated visibility evidence."
            }
        };
        SaveJson(reportPath, report);
        Console.WriteLine(reportPath);
        if (!syntaxPassed || !configVerified || !UefnBridgeRevisionControlIgnorePassed(revisionControlIgnore))
        {
            return 1;
        }
        if (runningUefnProcesses.Count > 0)
        {
            Console.WriteLine(fullPackageLoadVerificationAvailable
                ? "UEFN is already running and bridge-capable runtime evidence is available; run verify-uefn with http-bridge or pending-status."
                : $"UEFN is already running, but bridge activation is not proven ({pythonActivationStatus}). Do not run package/manual/HTTP bridge commands until uefn-readiness proves interpreter initialization, a running HTTP bridge, a Python remote node, or another real in-editor activation surface.");
        }
        return 0;
    }

    private static int UefnBridgeCommand(Dictionary<string, List<string>> options)
    {
        var config = LoadConfig();
        var id = $"{DateTimeOffset.UtcNow:yyyyMMddHHmmss}-{Guid.NewGuid():N}"[..24];
        var reportPath = Path.Combine(StateRoot(), "reports", $"UefnBridgeCommand-{id}.json");
        var uefnProjectPath = (string?)config["uefnProject"] ?? throw new InvalidOperationException("config.uefnProject is missing");
        var uefnContentPath = (string?)config["uefnContentPath"] ?? throw new InvalidOperationException("config.uefnContentPath is missing");
        var uefnExe = ResolveUefnEditorExe(config);
        var pythonProjectAlreadyEnabled = EnsureUefnProjectPythonEnabled(config);
        var localProjectPythonUserSetting = EnsureUefnLocalProjectPythonUserSetting(config);
        var remoteConfigPath = EnsureUefnPythonRemoteExecutionConfig(config);
        var revisionControlIgnore = EnsureUefnBridgeRevisionControlIgnore(config);
        var configVerification = BuildUefnPythonConfigVerification(config, remoteConfigPath);
        var userRemoteConfigPath = ResolveUefnPythonUserConfigPath();
        var userConfigVerification = BuildUefnPythonConfigVerification(config, userRemoteConfigPath);
        var legacyUserRemoteConfigPath = ResolveUefnPythonLegacyUserConfigPath();
        var legacyUserConfigVerification = BuildUefnPythonConfigVerification(config, legacyUserRemoteConfigPath);
        var startupBridgePath = EnsureUefnStartupVerificationBridge(config);
        var pythonDir = Path.GetDirectoryName(startupBridgePath) ?? Path.Combine(uefnContentPath, "Python");
        var startupScriptPath = Path.Combine(pythonDir, "codex_uefn_verify_startup.py");
        var initPath = Path.Combine(pythonDir, "init_unreal.py");
        var manualBridgeScriptPath = Path.Combine(pythonDir, "codex_uefn_verify_manual.py");
        var httpBridgeScriptPath = Path.Combine(pythonDir, "codex_uefn_verify_http_bridge.py");
        var activationProbeScriptPath = BuildUefnPythonActivationProbeScriptPath(config);
        var activationProbeStatusPath = BuildUefnPythonActivationProbeStatusPath(config);
        var packageInitPath = BuildUefnBridgePackageInitPath(config);
        var httpBridgeStatusPath = Path.Combine(pythonDir, "codex_uefn_verify_http_bridge_status.json");
        var pendingPath = Path.Combine(pythonDir, "codex_uefn_verify_pending.json");
        var bridgeStatusPath = Path.Combine(pythonDir, "codex_uefn_verify_bridge_status.json");
        var manualBridgeStartCommand = BuildUefnManualBridgeStartCommand(config);
        var packageBridgePythonConsoleCommand = BuildUefnPackageBridgePythonConsoleCommand(config);
        var manualBridgePythonConsoleCommand = BuildUefnManualBridgePythonConsoleCommand(config);
        var manualBridgeUnrealConsoleCommand = BuildUefnManualBridgeUnrealConsoleCommand(config);
        var httpBridgePythonConsoleCommand = BuildUefnHttpBridgePythonConsoleCommand(config);
        var httpBridgeUnrealConsoleCommand = BuildUefnHttpBridgeUnrealConsoleCommand(config);
        var activationProbePythonConsoleCommand = BuildUefnPythonActivationProbePythonConsoleCommand(config);
        var activationProbeUnrealConsoleCommand = BuildUefnPythonActivationProbeUnrealConsoleCommand(config);
        var operatorActivationGuidance = BuildUefnBridgeOperatorActivationGuidance(config);
        var callbackPolicy = BuildUefnBridgeCallbackPolicy(uefnExe);
        var syntaxChecks = BuildUefnPythonSyntaxChecks(
            config,
            [
                ("startup_bridge_module", startupBridgePath),
                ("startup_script", startupScriptPath),
                ("startup_init_unreal", initPath),
                ("package_bridge_init", packageInitPath),
                ("python_activation_probe_script", activationProbeScriptPath),
                ("manual_bridge_script", manualBridgeScriptPath),
                ("http_verification_bridge_script", httpBridgeScriptPath)
            ]);
        var syntaxPassed = PythonSyntaxChecksPassed(syntaxChecks);
        var configVerified =
            string.Equals((string?)configVerification["status"], "passed", StringComparison.OrdinalIgnoreCase)
            && string.Equals((string?)userConfigVerification["status"], "passed", StringComparison.OrdinalIgnoreCase)
            && string.Equals((string?)legacyUserConfigVerification["status"], "passed", StringComparison.OrdinalIgnoreCase);
        var runningUefnProcesses = GetRunningProcessIdsByExecutableName(uefnExe);
        var runtimeDiagnostics = BuildUefnVerificationHostRuntimeDiagnostics(config, uefnExe);
        var pythonActivationSurface = BuildUefnPythonActivationSurfaceDiagnostics(config, uefnExe, runtimeDiagnostics);
        var pythonActivationStatus = ((string?)pythonActivationSurface["status"] ?? "").Trim();
        var pythonInterpreterNotInitialized = string.Equals(
            pythonActivationStatus,
            "python_enabled_interpreter_not_initialized",
            StringComparison.OrdinalIgnoreCase);
        var pythonActivationNotObserved = string.Equals(
            pythonActivationStatus,
            "python_available_activation_not_observed",
            StringComparison.OrdinalIgnoreCase);
        var manualBridgeActivation = BuildUefnManualBridgeActivation(runtimeDiagnostics);
        var manualBridgeActivationStatus = ((string?)manualBridgeActivation["status"] ?? "").Trim();
        var manualBridgeCanActivate = (bool?)manualBridgeActivation["can_activate_in_current_editor"] == true;
        var fullPackageLoadVerificationAvailable = (bool?)pythonActivationSurface["full_package_load_verification_available"] == true;
        var pythonRemoteExecutionSocketStatus = ((string?)runtimeDiagnostics["python_remote_execution_socket_status"] ?? "").Trim();
        var pythonRemoteExecutionSocketBound = (bool?)runtimeDiagnostics["python_remote_execution_socket_bound_by_uefn"] == true;
        var localProjectPythonSettingReloadRequired = (bool?)runtimeDiagnostics["local_project_python_user_setting_reload_required"] == true;
        var nextActions = new JsonArray();
        if (fullPackageLoadVerificationAvailable)
        {
            nextActions.Add("Run verify-uefn --packet <packet-id-or-path> --runtime http-bridge for live package-load verification, or pending-status to audit an already queued request.");
        }
        else if (localProjectPythonSettingReloadRequired)
        {
            nextActions.Add("The local UEFN per-project Python permission was written after the current editor process started; restart/reopen the configured UEFN project before treating this session as Python-capable.");
            nextActions.Add("After the reopen, rerun uefn-readiness and require Python interpreter initialization or a running HTTP/manual bridge before package-load verification can pass.");
        }
        else if (manualBridgeCanActivate)
        {
            nextActions.Add("Run packageBridgePythonConsoleCommand or httpBridgePythonConsoleCommand only from a UEFN console/output-log executor that is explicitly in Python mode, then rerun readiness before claiming bridge activation.");
            nextActions.Add("Then run: verify-uefn --packet <packet-id-or-path> --runtime http-bridge");
            nextActions.Add("If using the one-shot pending verifier instead of HTTP, run manualBridgePythonConsoleCommand in a proven Python-mode console surface, then run: verify-uefn --runtime pending-status --wait-seconds 30 --poll-seconds 2");
        }
        else if (pythonInterpreterNotInitialized)
        {
            nextActions.Add("Current UEFN log evidence proves the Python setting is enabled and the target project is loaded, but it does not prove the Python interpreter initialized.");
            nextActions.Add("Do not run the bridge command as if this editor is bridge-ready; find or enable a real in-editor Python activation surface first, then rerun uefn-readiness.");
            nextActions.Add("Use verify-uefn --runtime reflection only as partial UEFN-generated visibility evidence until full package-load verification is available.");
        }
        else if (pythonActivationNotObserved)
        {
            nextActions.Add("Current UEFN log evidence proves Python is initialized/enabled and the target project is loaded, but it does not prove the Codex bridge has executed.");
            nextActions.Add("Start httpBridgePythonConsoleCommand or manualBridgePythonConsoleCommand from a real in-editor Python surface; if none is exposed, keep full package-load verification failed closed.");
        }
        else if (string.Equals(pythonActivationStatus, "python_probe_observed_bridge_not_started", StringComparison.OrdinalIgnoreCase))
        {
            nextActions.Add("The minimal Python activation probe ran in the current UEFN session. Start httpBridgePythonConsoleCommand or packageBridgePythonConsoleCommand from the same Python surface, then rerun verify-uefn with --runtime http-bridge.");
        }
        else if (string.Equals(pythonActivationStatus, "needs_open_uefn_editor", StringComparison.OrdinalIgnoreCase))
        {
            nextActions.Add("No live UEFN editor is available for package-load verification; open the configured project before running the bridge command.");
            nextActions.Add("Then start the HTTP/manual bridge from a real in-editor Python activation surface.");
        }
        else if (string.Equals(pythonActivationStatus, "not_proven", StringComparison.OrdinalIgnoreCase))
        {
            nextActions.Add("UEFN Python activation is not proven from host evidence; do not treat bridge preparation as UEFN ingestion verification.");
        }
        if (((int?)runtimeDiagnostics["running_uefn_process_count"] ?? 0) > 0
            && !pythonRemoteExecutionSocketBound)
        {
            nextActions.Add("Do not use Python remote execution for this live UEFN session until pythonRemoteExecutionSocketStatus reports bound_by_uefn; UdpMessaging alone is not enough.");
        }
        var issues = new JsonArray();
        if (!syntaxPassed)
        {
            issues.Add(new JsonObject
            {
                ["severity"] = "error",
                ["code"] = "uefn.bridge_python_syntax_failed",
                ["message"] = "UEFN bridge Python failed syntax compilation with the UEFN-bundled Python runtime."
            });
        }
        if (!configVerified)
        {
            issues.Add(new JsonObject
            {
                ["severity"] = "error",
                ["code"] = "uefn.bridge_config_verification_failed",
                ["message"] = "UEFN project Python bridge config was written but did not read back with all required settings."
            });
        }
        if (!UefnBridgeRevisionControlIgnorePassed(revisionControlIgnore))
        {
            issues.Add(new JsonObject
            {
                ["severity"] = "error",
                ["code"] = "uefn.bridge_revision_control_ignore_failed",
                ["message"] = "UEFN .urcignore could not be aligned to keep verification-only Content/Python bridge files out of UEFN revision control."
            });
        }

        var report = new JsonObject
        {
            ["schemaVersion"] = "1.0.0",
            ["tool"] = "CodexUefnTools.Cli",
            ["mode"] = "uefn_bridge_command",
            ["status"] = syntaxPassed && configVerified && UefnBridgeRevisionControlIgnorePassed(revisionControlIgnore) ? "passed" : "failed",
            ["createdUtc"] = DateTimeOffset.UtcNow.ToString("O"),
            ["uefnProject"] = uefnProjectPath,
            ["uefnContentPath"] = uefnContentPath,
            ["pythonProjectAlreadyEnabled"] = pythonProjectAlreadyEnabled,
            ["localProjectPythonUserSetting"] = localProjectPythonUserSetting,
            ["remoteExecutionConfigPath"] = remoteConfigPath,
            ["remoteExecutionUserConfigPath"] = userRemoteConfigPath,
            ["remoteExecutionLegacyUserConfigPath"] = legacyUserRemoteConfigPath,
            ["configVerification"] = configVerification,
            ["userConfigVerification"] = userConfigVerification,
            ["legacyUserConfigVerification"] = legacyUserConfigVerification,
            ["revisionControlIgnore"] = revisionControlIgnore,
            ["startupBridgePath"] = startupBridgePath,
            ["startupScriptPath"] = startupScriptPath,
            ["startupInitPath"] = initPath,
            ["packageBridgeInitPath"] = packageInitPath,
            ["pythonActivationProbeScriptPath"] = activationProbeScriptPath,
            ["pythonActivationProbeStatusPath"] = activationProbeStatusPath,
            ["pythonActivationProbeStatus"] = BuildJsonFileSnapshot(activationProbeStatusPath),
            ["manualBridgeScriptPath"] = manualBridgeScriptPath,
            ["httpBridgeScriptPath"] = httpBridgeScriptPath,
            ["httpBridgeStatusPath"] = httpBridgeStatusPath,
            ["httpBridgeStatusExists"] = File.Exists(httpBridgeStatusPath),
            ["pendingRequestPath"] = pendingPath,
            ["pendingRequestExists"] = File.Exists(pendingPath),
            ["bridgeStatusPath"] = bridgeStatusPath,
            ["bridgeStatusExists"] = File.Exists(bridgeStatusPath),
            ["manualBridgeStartCommand"] = manualBridgeStartCommand,
            ["packageBridgePythonConsoleCommand"] = packageBridgePythonConsoleCommand,
            ["manualBridgePythonConsoleCommand"] = manualBridgePythonConsoleCommand,
            ["manualBridgeUnrealConsoleCommand"] = manualBridgeUnrealConsoleCommand,
            ["httpBridgePythonConsoleCommand"] = httpBridgePythonConsoleCommand,
            ["httpBridgeUnrealConsoleCommand"] = httpBridgeUnrealConsoleCommand,
            ["pythonActivationProbePythonConsoleCommand"] = activationProbePythonConsoleCommand,
            ["pythonActivationProbeUnrealConsoleCommand"] = activationProbeUnrealConsoleCommand,
            ["operatorActivationGuidance"] = operatorActivationGuidance,
            ["bridgeCallbackPolicy"] = callbackPolicy,
            ["pythonSyntaxChecks"] = syntaxChecks,
            ["runningUefnProcessIds"] = runningUefnProcesses,
            ["runtimeDiagnostics"] = runtimeDiagnostics,
            ["pythonActivationStatus"] = pythonActivationStatus,
            ["manualBridgeActivationStatus"] = manualBridgeActivationStatus,
            ["manualBridgeActivation"] = manualBridgeActivation,
            ["fullPackageLoadVerificationAvailable"] = fullPackageLoadVerificationAvailable,
            ["pythonRemoteExecutionSocketStatus"] = pythonRemoteExecutionSocketStatus,
            ["pythonRemoteExecutionSocketBoundByUefn"] = pythonRemoteExecutionSocketBound,
            ["pythonActivationSurface"] = pythonActivationSurface,
            ["issues"] = issues,
            ["nextActions"] = nextActions
        };
        SaveJson(reportPath, report);

        if (Has(options, "json"))
        {
            Console.WriteLine(report.ToJsonString(JsonOptions));
        }
        else
        {
            Console.WriteLine($"Report: {reportPath}");
            Console.WriteLine($"Manual Python console command: {manualBridgePythonConsoleCommand}");
            Console.WriteLine($"Manual UE console command: {manualBridgeUnrealConsoleCommand}");
            Console.WriteLine($"Package Python console command: {packageBridgePythonConsoleCommand}");
            Console.WriteLine($"Inline Python fallback: {manualBridgeStartCommand}");
            Console.WriteLine($"HTTP bridge Python console command: {httpBridgePythonConsoleCommand}");
            Console.WriteLine($"HTTP bridge UE console command: {httpBridgeUnrealConsoleCommand}");
            Console.WriteLine($"Python activation probe command: {activationProbePythonConsoleCommand}");
            Console.WriteLine($"Python activation probe UE command: {activationProbeUnrealConsoleCommand}");
            Console.WriteLine($"UEFN Python activation status: {pythonActivationStatus}");
            Console.WriteLine($"Manual bridge activation status: {manualBridgeActivationStatus}");
            Console.WriteLine($"Full package-load verification available: {fullPackageLoadVerificationAvailable}");
            Console.WriteLine($"Python remote-execution socket: {pythonRemoteExecutionSocketStatus} (bound by UEFN: {pythonRemoteExecutionSocketBound})");
            if (string.Equals(pythonActivationStatus, "python_enabled_interpreter_not_initialized", StringComparison.OrdinalIgnoreCase))
            {
                Console.WriteLine("UEFN has the Python setting enabled and the project loaded, but the log does not prove the Python interpreter initialized; no bridge-capable Python surface has run yet.");
            }
            else if (string.Equals(pythonActivationStatus, "python_available_activation_not_observed", StringComparison.OrdinalIgnoreCase))
            {
                Console.WriteLine("UEFN Python is initialized/enabled and the project is loaded, but no Codex bridge marker/listener has executed yet.");
            }
            else if (string.Equals(pythonActivationStatus, "python_probe_observed_bridge_not_started", StringComparison.OrdinalIgnoreCase))
            {
                Console.WriteLine("The minimal UEFN Python activation probe ran, but the full verification bridge has not started yet.");
            }
            Console.WriteLine($"Pending request: {pendingPath}");
            Console.WriteLine($"Bridge status: {bridgeStatusPath}");
            Console.WriteLine("Next actions:");
            foreach (var action in nextActions)
            {
                var actionText = action?.GetValue<string>();
                if (!string.IsNullOrWhiteSpace(actionText))
                {
                    Console.WriteLine($"- {actionText}");
                }
            }
        }

        return syntaxPassed && configVerified && UefnBridgeRevisionControlIgnorePassed(revisionControlIgnore) ? 0 : 1;
    }

    private static int UefnReadiness(Dictionary<string, List<string>> options)
    {
        var config = LoadConfig();
        var id = $"{DateTimeOffset.UtcNow:yyyyMMddHHmmss}-{Guid.NewGuid():N}"[..24];
        var reportPath = Path.Combine(StateRoot(), "reports", $"UefnReadiness-{id}.json");
        var issues = new JsonArray();
        var warnings = new JsonArray();
        var checks = new JsonArray();
        var paths = new JsonObject();

        void AddIssue(string code, string message)
        {
            issues.Add(new JsonObject
            {
                ["severity"] = "error",
                ["code"] = code,
                ["message"] = message
            });
        }

        void AddWarning(string code, string message)
        {
            warnings.Add(new JsonObject
            {
                ["severity"] = "warning",
                ["code"] = code,
                ["message"] = message
            });
        }

        void AddPathCheck(string name, string? path, bool shouldBeFile, bool required)
        {
            var exists = !string.IsNullOrWhiteSpace(path)
                && (shouldBeFile ? File.Exists(path) : Directory.Exists(path));
            checks.Add(new JsonObject
            {
                ["name"] = name,
                ["path"] = path,
                ["kind"] = shouldBeFile ? "file" : "directory",
                ["required"] = required,
                ["passed"] = exists
            });
            if (required && !exists)
            {
                AddIssue(
                    $"uefn.readiness_{name}_missing",
                    $"{name} is missing or inaccessible: {path}");
            }
        }

        var uefnProjectPath = (string?)config["uefnProject"];
        var uefnRoot = (string?)config["uefnRoot"];
        var contentPath = (string?)config["uefnContentPath"];
        paths["uefn_project"] = uefnProjectPath;
        paths["uefn_root"] = uefnRoot;
        paths["uefn_content_path"] = contentPath;
        AddPathCheck("uefn_project", uefnProjectPath, shouldBeFile: true, required: true);
        AddPathCheck("uefn_root", uefnRoot, shouldBeFile: false, required: true);
        AddPathCheck("uefn_content_path", contentPath, shouldBeFile: false, required: true);

        string? uefnExe = null;
        try
        {
            uefnExe = ResolveUefnEditorExe(config);
            paths["uefn_executable"] = uefnExe;
            AddPathCheck("uefn_executable", uefnExe, shouldBeFile: true, required: true);
        }
        catch (Exception ex)
        {
            AddIssue("uefn.readiness_uefn_executable_unresolved", ex.Message);
        }

        string? uefnPython = null;
        try
        {
            uefnPython = ResolveUefnPythonExe(config);
            paths["uefn_python"] = uefnPython;
            var pythonIsSpecificExecutable = Path.IsPathFullyQualified(uefnPython) && File.Exists(uefnPython);
            checks.Add(new JsonObject
            {
                ["name"] = "uefn_python",
                ["path"] = uefnPython,
                ["kind"] = "file",
                ["required"] = true,
                ["passed"] = pythonIsSpecificExecutable
            });
            if (!pythonIsSpecificExecutable)
            {
                AddIssue(
                    "uefn.readiness_uefn_python_missing",
                    $"UEFN-bundled Python could not be resolved to an existing python.exe: {uefnPython}");
            }
        }
        catch (Exception ex)
        {
            AddIssue("uefn.readiness_uefn_python_unresolved", ex.Message);
        }

        string? remoteExecutionPath = null;
        try
        {
            remoteExecutionPath = ResolveUefnRemoteExecutionPath(config);
            paths["remote_execution_py"] = remoteExecutionPath;
            AddPathCheck("remote_execution_py", remoteExecutionPath, shouldBeFile: true, required: true);
        }
        catch (Exception ex)
        {
            AddIssue("uefn.readiness_remote_execution_missing", ex.Message);
        }

        var projectPythonEnabled = ReadUefnProjectPythonEnabled(config);
        checks.Add(new JsonObject
        {
            ["name"] = "project_python_enabled",
            ["passed"] = projectPythonEnabled == true,
            ["value"] = projectPythonEnabled
        });
        if (projectPythonEnabled != true)
        {
            AddIssue(
                "uefn.readiness_project_python_not_enabled",
                "UEFN project Python is not enabled in the .uefnproject file.");
        }

        var localProjectPythonSetting = BuildUefnLocalProjectPythonUserSettingDiagnostics(config);
        checks.Add(new JsonObject
        {
            ["name"] = "local_project_python_enabled",
            ["passed"] = (bool?)localProjectPythonSetting["enabled"] == true,
            ["value"] = (bool?)localProjectPythonSetting["enabled"],
            ["status"] = (string?)localProjectPythonSetting["status"],
            ["path"] = (string?)localProjectPythonSetting["settings_path"],
            ["project_id"] = (string?)localProjectPythonSetting["project_id"],
            ["raw_line"] = (string?)localProjectPythonSetting["raw_line"]
        });
        if ((bool?)localProjectPythonSetting["enabled"] != true)
        {
            var issue = ((string?)localProjectPythonSetting["issue"] ?? "").Trim();
            AddIssue(
                "uefn.readiness_local_project_python_not_enabled",
                issue.Length > 0
                    ? issue
                    : "UEFN local per-project Python is not enabled for the configured project.");
        }

        var revisionControlIgnore = BuildUefnBridgeRevisionControlIgnoreStatus(config);
        paths["uefn_revision_control_ignore"] = (string?)revisionControlIgnore["path"];
        checks.Add(new JsonObject
        {
            ["name"] = "uefn_bridge_urcignore",
            ["path"] = (string?)revisionControlIgnore["path"],
            ["kind"] = "file",
            ["required"] = false,
            ["passed"] = UefnBridgeRevisionControlIgnorePassed(revisionControlIgnore),
            ["status"] = (string?)revisionControlIgnore["status"],
            ["covers_content_python"] = (bool?)revisionControlIgnore["covers_content_python"]
        });
        if (!UefnBridgeRevisionControlIgnorePassed(revisionControlIgnore))
        {
            AddWarning(
                "uefn.readiness_bridge_urcignore_missing",
                "UEFN .urcignore does not yet ignore the verification-only Content/Python bridge files. Run prepare-uefn-bridge or uefn-bridge-command to align it.");
        }

        var remoteConfigPath = ResolveUefnPythonRemoteExecutionConfigPath(config);
        paths["remote_execution_config"] = remoteConfigPath;
        var configVerification = BuildUefnPythonConfigVerification(config, remoteConfigPath);
        var userRemoteConfigPath = ResolveUefnPythonUserConfigPath();
        paths["user_remote_execution_config"] = userRemoteConfigPath;
        var userConfigVerification = BuildUefnPythonConfigVerification(config, userRemoteConfigPath);
        var legacyUserRemoteConfigPath = ResolveUefnPythonLegacyUserConfigPath();
        paths["legacy_user_remote_execution_config"] = legacyUserRemoteConfigPath;
        var legacyUserConfigVerification = BuildUefnPythonConfigVerification(config, legacyUserRemoteConfigPath);
        var userConfigMissingAllowed = UefnTransientUserConfigMissingIsAllowed(
            userConfigVerification,
            configVerification,
            legacyUserConfigVerification);
        if (!UefnPythonConfigVerificationPassed(configVerification)
            || (!UefnPythonConfigVerificationPassed(userConfigVerification) && !userConfigMissingAllowed)
            || !UefnPythonConfigVerificationPassed(legacyUserConfigVerification))
        {
            AddIssue(
                "uefn.readiness_bridge_config_failed",
                "UEFN Python remote-execution/startup config did not read back with every required setting in project, user, and legacy user config.");
        }
        if (userConfigMissingAllowed)
        {
            AddWarning(
                "uefn.readiness_transient_user_engine_config_removed",
                "UEFN removed the runtime user Engine.ini bridge section/file after launch; durable project config and legacy user DefaultEngine.ini still contain the required bridge settings.");
        }

        var startupBridgePath = string.IsNullOrWhiteSpace(contentPath)
            ? ""
            : Path.Combine(contentPath, "Python", "codex_uefn_verify_bridge.py");
        var startupScriptPath = string.IsNullOrWhiteSpace(contentPath)
            ? ""
            : Path.Combine(contentPath, "Python", "codex_uefn_verify_startup.py");
        var initPath = string.IsNullOrWhiteSpace(contentPath)
            ? ""
            : Path.Combine(contentPath, "Python", "init_unreal.py");
        var packageInitPath = string.IsNullOrWhiteSpace(contentPath)
            ? ""
            : Path.Combine(contentPath, "Python", "codex_uefn_verify", "__init__.py");
        var activationProbeScriptPath = BuildUefnPythonActivationProbeScriptPath(config);
        var activationProbeStatusPath = BuildUefnPythonActivationProbeStatusPath(config);
        var manualBridgeScriptPath = string.IsNullOrWhiteSpace(contentPath)
            ? ""
            : Path.Combine(contentPath, "Python", "codex_uefn_verify_manual.py");
        var httpBridgeScriptPath = string.IsNullOrWhiteSpace(contentPath)
            ? ""
            : Path.Combine(contentPath, "Python", "codex_uefn_verify_http_bridge.py");
        var httpBridgeStatusPath = string.IsNullOrWhiteSpace(contentPath)
            ? ""
            : Path.Combine(contentPath, "Python", "codex_uefn_verify_http_bridge_status.json");
        paths["startup_bridge"] = startupBridgePath;
        paths["startup_script"] = startupScriptPath;
        paths["startup_init"] = initPath;
        paths["package_bridge_init"] = packageInitPath;
        paths["python_activation_probe_script"] = activationProbeScriptPath;
        paths["python_activation_probe_status"] = activationProbeStatusPath;
        paths["manual_bridge_script"] = manualBridgeScriptPath;
        paths["http_bridge_script"] = httpBridgeScriptPath;
        paths["http_bridge_status"] = httpBridgeStatusPath;
        AddPathCheck("startup_bridge", startupBridgePath, shouldBeFile: true, required: true);
        AddPathCheck("startup_script", startupScriptPath, shouldBeFile: true, required: true);
        AddPathCheck("startup_init", initPath, shouldBeFile: true, required: true);
        AddPathCheck("package_bridge_init", packageInitPath, shouldBeFile: true, required: true);
        AddPathCheck("python_activation_probe_script", activationProbeScriptPath, shouldBeFile: true, required: true);
        AddPathCheck("manual_bridge_script", manualBridgeScriptPath, shouldBeFile: true, required: true);
        AddPathCheck("http_bridge_script", httpBridgeScriptPath, shouldBeFile: true, required: true);

        var syntaxChecks = BuildUefnPythonSyntaxChecks(
            config,
            [
                ("startup_bridge_module", startupBridgePath),
                ("startup_script", startupScriptPath),
                ("startup_init_unreal", initPath),
                ("package_bridge_init", packageInitPath),
                ("python_activation_probe_script", activationProbeScriptPath),
                ("manual_bridge_script", manualBridgeScriptPath),
                ("http_verification_bridge_script", httpBridgeScriptPath)
            ]);
        if (!PythonSyntaxChecksPassed(syntaxChecks))
        {
            AddIssue(
                "uefn.readiness_bridge_python_syntax_failed",
                "UEFN startup bridge Python failed syntax compilation with the configured Python runtime.");
        }

        JsonObject? runtimeDiagnostics = null;
        var manualBridgeActivation = new JsonObject
        {
            ["status"] = "not_evaluated",
            ["can_run_in_current_editor"] = false,
            ["reason"] = "UEFN runtime diagnostics were not available."
        };
        var manualBridgeCanRunInCurrentEditor = false;
        var manualBridgeCanActivateInCurrentEditor = false;
        var startupOrRemoteRestartRequired = false;
        if (!string.IsNullOrWhiteSpace(uefnExe))
        {
            runtimeDiagnostics = BuildUefnVerificationHostRuntimeDiagnostics(config, uefnExe);
            manualBridgeActivation = BuildUefnManualBridgeActivation(runtimeDiagnostics);
            manualBridgeCanRunInCurrentEditor = (bool?)manualBridgeActivation["can_run_in_current_editor"] == true;
            manualBridgeCanActivateInCurrentEditor = (bool?)manualBridgeActivation["can_activate_in_current_editor"] == true;
            startupOrRemoteRestartRequired = (bool?)runtimeDiagnostics["restart_required_for_running_processes"] == true;
            if (startupOrRemoteRestartRequired)
            {
                var restartReason = ((string?)runtimeDiagnostics["restart_reason"] ?? "").Trim();
                if (manualBridgeCanRunInCurrentEditor || manualBridgeCanActivateInCurrentEditor)
                {
                        AddWarning(
                        "uefn.readiness_manual_bridge_available_current_editor",
                        manualBridgeCanRunInCurrentEditor
                            ? "Startup/remote auto bridge activation requires an editor restart, but the live UEFN log proves Python is initialized/enabled and the configured project is loaded. Use the manual Python-console bridge in the current editor instead of launching a fresh UEFN probe."
                            : "Startup/remote auto bridge activation requires an editor restart, but current evidence still does not prove an initialized Python surface. Keep package-load verification failed closed until a running bridge, Python remote node, or completed matching pending report exists.");
                }
                else
                {
                    AddIssue(
                        "uefn.readiness_requires_editor_restart",
                        string.IsNullOrWhiteSpace(restartReason)
                            ? "A running UEFN editor started before the latest bridge/config files and must be restarted before bridge verification can run."
                            : restartReason);
                }
            }
        }

        var pendingSummary = BuildUefnReadinessPendingSummary(config, options, AddIssue, AddWarning);
        var httpBridgeProbe = ProbeUefnHttpVerificationBridge(TimeSpan.FromMilliseconds(500));
        var httpBridgeReady = string.Equals((string?)httpBridgeProbe["status"], "running", StringComparison.OrdinalIgnoreCase);
        var httpBridgeRuntimeState = string.IsNullOrWhiteSpace(uefnExe)
            ? new JsonObject
            {
                ["state"] = "uefn_executable_unresolved",
                ["http_bridge_running"] = httpBridgeReady,
                ["probe"] = httpBridgeProbe.DeepClone(),
                ["status_file"] = BuildJsonFileSnapshot(httpBridgeStatusPath)
            }
            : BuildUefnHttpBridgeRuntimeState(config, uefnExe, httpBridgeProbe, runtimeDiagnostics);
        var pythonActivationSurface = BuildUefnPythonActivationSurfaceDiagnostics(config, uefnExe ?? "", runtimeDiagnostics, httpBridgeProbe);
        var pythonActivationStatus = ((string?)pythonActivationSurface["status"] ?? "").Trim();
        var pythonInterpreterNotInitialized = string.Equals(
            pythonActivationStatus,
            "python_enabled_interpreter_not_initialized",
            StringComparison.OrdinalIgnoreCase);
        var pythonActivationNotObserved = string.Equals(
            pythonActivationStatus,
            "python_available_activation_not_observed",
            StringComparison.OrdinalIgnoreCase);
        var pythonActivationProbeObserved = string.Equals(
            pythonActivationStatus,
            "python_probe_observed_bridge_not_started",
            StringComparison.OrdinalIgnoreCase);
        var runningRuntimeProcessCount = runtimeDiagnostics is null ? 0 : (int?)runtimeDiagnostics["running_uefn_process_count"] ?? 0;
        var runtimeMessageBusReady = runtimeDiagnostics is not null && (bool?)runtimeDiagnostics["remote_execution_message_bus_ready"] == true;
        var runtimePythonRemoteSocketBound = runtimeDiagnostics is not null && (bool?)runtimeDiagnostics["python_remote_execution_socket_bound_by_uefn"] == true;
        var verseMessageServerDiagnostics = runtimeDiagnostics?["verse_message_server"] as JsonObject ?? new JsonObject();
        var verseMessageServerActive = string.Equals(
            (string?)verseMessageServerDiagnostics["status"],
            "verse_message_server_active",
            StringComparison.OrdinalIgnoreCase);
        if (verseMessageServerActive)
        {
            AddWarning(
                "uefn.readiness_verse_message_server_not_python_bridge",
                "The running UEFN editor exposes a Verse message server, proving live UEFN/Verse session activity, but this is not a Python interpreter, Python remote node, HTTP verification bridge, or package-load verifier.");
        }
        if (runningRuntimeProcessCount > 0
            && runtimeMessageBusReady
            && !runtimePythonRemoteSocketBound)
        {
            AddWarning(
                "uefn.readiness_python_remote_execution_socket_not_bound",
                "The running UEFN editor has Unreal message-bus evidence, but it is not bound to the configured Python remote-execution multicast port. Treat remote execution as unavailable until UEFN binds that socket or the HTTP/manual verifier is started inside UEFN.");
        }
        if (string.Equals(pythonActivationStatus, "python_enabled_interpreter_not_initialized", StringComparison.OrdinalIgnoreCase))
        {
            AddWarning(
                "uefn.readiness_python_interpreter_not_initialized",
                "UEFN has the Python setting enabled and the configured project loaded, but the live log does not show Python interpreter initialization, the startup-script runner, a Codex bridge marker, an HTTP listener, or a Python remote-execution marker. This is not ready for full package-load verification until a real in-editor Python activation surface runs.");
        }
        else if (string.Equals(pythonActivationStatus, "python_available_activation_not_observed", StringComparison.OrdinalIgnoreCase))
        {
            AddWarning(
                "uefn.readiness_python_activation_not_observed",
                "UEFN Python is initialized/enabled and the configured project is loaded, but no Codex startup/init/manual bridge marker, HTTP listener, or Python remote-execution marker has been observed in the live UEFN session. This is ready for manual bridge activation, not a completed UEFN ingestion verification.");
        }
        else if (string.Equals(pythonActivationStatus, "not_proven", StringComparison.OrdinalIgnoreCase))
        {
            AddWarning(
                "uefn.readiness_python_activation_not_proven",
                "UEFN Python activation could not be proven from the available host/runtime evidence. Do not treat readiness as UEFN package-load verification.");
        }
        else if (pythonActivationProbeObserved)
        {
            AddWarning(
                "uefn.readiness_python_probe_observed_bridge_not_started",
                "The minimal UEFN Python activation probe ran in the current session, but no HTTP bridge, Codex bridge marker, Python remote node, or completed package-load verification report exists yet.");
        }
        var httpBridgeState = (string?)httpBridgeRuntimeState["state"] ?? "";
        if (string.Equals(httpBridgeState, "no_live_uefn_editor", StringComparison.OrdinalIgnoreCase))
        {
            AddWarning(
                "uefn.readiness_no_live_uefn_editor",
                "No live UEFN editor process is running, so UEFN-side Python load verification cannot run until the configured project is open.");
        }
        else if (string.Equals(httpBridgeState, "stale_status_no_listener", StringComparison.OrdinalIgnoreCase))
        {
            AddWarning(
                "uefn.readiness_http_bridge_status_stale",
                "A UEFN HTTP bridge status file exists, but no localhost bridge listener responded. Treat the status as stale until the bridge is started again in the current UEFN editor.");
        }
        var requirePendingPass = Has(options, "require-pending-pass");
        if (requirePendingPass && (bool?)pendingSummary["passed"] != true)
        {
            AddIssue(
                "uefn.readiness_pending_verification_not_passed",
                "A passing queued startup verification was required but is missing, incomplete, or failed.");
        }
        var hostPreflightStatus = issues.Count == 0 ? "passed" : "failed";
        var pendingVerificationPassed = (bool?)pendingSummary["passed"] == true;
        var packageLoadVerificationRuntimeAvailable = httpBridgeReady || pendingVerificationPassed;
        var packageLoadVerificationReadinessStatus = issues.Count > 0
            ? "blocked_by_host_preflight"
            : pendingVerificationPassed
                ? "passed_pending_report"
                : httpBridgeReady
                    ? "http_bridge_running"
                    : manualBridgeCanRunInCurrentEditor || manualBridgeCanActivateInCurrentEditor
                        ? "manual_bridge_activation_required"
                        : pythonActivationProbeObserved
                            ? "python_probe_observed_bridge_not_started"
                        : pythonInterpreterNotInitialized
                            ? "python_interpreter_not_initialized"
                            : pythonActivationNotObserved
                                ? "python_activation_not_observed"
                                : runningRuntimeProcessCount <= 0
                                    ? "needs_open_uefn_editor"
                                    : "not_available";
        var topLevelStatus = issues.Count > 0
            ? "failed"
            : packageLoadVerificationRuntimeAvailable
                ? "passed"
                : "attention";
        var packageLoadVerificationBlockingDiagnostics = new JsonArray();
        var packageLoadVerificationBlockingDiagnosticCodes = new JsonArray();
        var packageLoadVerificationBlockingDiagnosticCodeSet = new HashSet<string>(StringComparer.OrdinalIgnoreCase);

        void AddPackageLoadVerificationBlockingDiagnostic(string severity, string code, string message)
        {
            if (string.IsNullOrWhiteSpace(code) || !packageLoadVerificationBlockingDiagnosticCodeSet.Add(code))
            {
                return;
            }

            packageLoadVerificationBlockingDiagnostics.Add(new JsonObject
            {
                ["severity"] = severity,
                ["code"] = code,
                ["message"] = message
            });
            packageLoadVerificationBlockingDiagnosticCodes.Add(code);
        }

        void AddPackageLoadVerificationBlockingDiagnosticFrom(JsonObject diagnostic)
        {
            var code = ((string?)diagnostic["code"] ?? "").Trim();
            if (string.IsNullOrWhiteSpace(code) || !packageLoadVerificationBlockingDiagnosticCodeSet.Add(code))
            {
                return;
            }

            packageLoadVerificationBlockingDiagnostics.Add(diagnostic.DeepClone());
            packageLoadVerificationBlockingDiagnosticCodes.Add(code);
        }

        foreach (var issue in issues.OfType<JsonObject>())
        {
            AddPackageLoadVerificationBlockingDiagnosticFrom(issue);
        }

        var packageLoadRelevantWarningCodes = new HashSet<string>(StringComparer.OrdinalIgnoreCase)
        {
            "uefn.readiness_pending_not_passed",
            "uefn.readiness_python_remote_execution_socket_not_bound",
            "uefn.readiness_python_interpreter_not_initialized",
            "uefn.readiness_python_activation_not_observed",
            "uefn.readiness_python_activation_not_proven",
            "uefn.readiness_python_probe_observed_bridge_not_started",
            "uefn.readiness_verse_message_server_not_python_bridge",
            "uefn.readiness_no_live_uefn_editor",
            "uefn.readiness_http_bridge_status_stale"
        };
        foreach (var warning in warnings.OfType<JsonObject>())
        {
            var code = ((string?)warning["code"] ?? "").Trim();
            if (packageLoadRelevantWarningCodes.Contains(code))
            {
                AddPackageLoadVerificationBlockingDiagnosticFrom(warning);
            }
        }

        if (!packageLoadVerificationRuntimeAvailable)
        {
            switch (packageLoadVerificationReadinessStatus)
            {
                case "manual_bridge_activation_required":
                    AddPackageLoadVerificationBlockingDiagnostic(
                        "warning",
                        "uefn.readiness_manual_bridge_activation_required",
                        "Host preflight passed and the current editor has initialized Python evidence for running the manual bridge, but no HTTP bridge listener or completed in-UEFN verification report exists yet.");
                    break;
                case "python_probe_observed_bridge_not_started":
                    AddPackageLoadVerificationBlockingDiagnostic(
                        "warning",
                        "uefn.readiness_python_probe_observed_bridge_not_started",
                        "The minimal UEFN Python activation probe ran in the current session, but the full verification bridge has not run yet.");
                    break;
                case "needs_open_uefn_editor":
                    AddPackageLoadVerificationBlockingDiagnostic(
                        "warning",
                        "uefn.readiness_no_live_uefn_editor",
                        "No live UEFN editor process is running, so UEFN-side package-load verification cannot run.");
                    break;
                case "not_available":
                    AddPackageLoadVerificationBlockingDiagnostic(
                        "warning",
                        "uefn.readiness_package_load_runtime_not_available",
                        "Host preflight passed, but no HTTP bridge, completed pending report, manual bridge path, initialized Python interpreter, or live UEFN package-load runtime is available.");
                    break;
            }
        }

        var nextActions = new JsonArray();
        if (issues.OfType<JsonObject>().Any(issue => string.Equals((string?)issue["code"], "uefn.readiness_requires_editor_restart", StringComparison.OrdinalIgnoreCase)))
        {
            nextActions.Add("Restart or open the configured UEFN project so it can load the current Python bridge config.");
            if (pythonInterpreterNotInitialized)
            {
                nextActions.Add("After the reopen, rerun uefn-readiness; do not run bridge commands unless the report proves Python interpreter initialization, a running HTTP bridge, a Python remote node, or another real in-editor activation surface.");
                nextActions.Add("Use verify-uefn --runtime reflection only as partial UEFN-generated visibility evidence while the editor remains settings-only.");
            }
            else if (manualBridgeCanRunInCurrentEditor || manualBridgeCanActivateInCurrentEditor || pythonActivationNotObserved)
            {
                nextActions.Add("If no Python remote node appears after the reopen, start the HTTP/manual bridge only from a proven in-editor Python activation surface.");
            }
            else
            {
                nextActions.Add("After the reopen, rerun uefn-readiness and require a concrete runtime surface before package-load verification can pass.");
            }
            nextActions.Add("After restart, run: verify-uefn --runtime pending-status --wait-seconds 30 --poll-seconds 2");
        }
        else if (httpBridgeReady && (bool?)pendingSummary["passed"] != true)
        {
            nextActions.Add("Run: verify-uefn --packet <packet-id-or-path> --runtime http-bridge");
            nextActions.Add("Use pending-status only for an already queued startup/manual request.");
        }
        else if (manualBridgeCanRunInCurrentEditor && (bool?)pendingSummary["passed"] != true)
        {
            nextActions.Add("Run httpBridgePythonConsoleCommand in the currently open UEFN Python-mode console surface to start the live HTTP verifier.");
            nextActions.Add("Then run: verify-uefn --packet <packet-id-or-path> --runtime http-bridge");
            nextActions.Add("Run manualBridgePythonConsoleCommand only in a Python-mode surface, or manualBridgeUnrealConsoleCommand only in the default Cmd/UE console command box.");
            nextActions.Add("Then run: verify-uefn --runtime pending-status --wait-seconds 30 --poll-seconds 2");
            if (startupOrRemoteRestartRequired)
            {
                nextActions.Add("Restart UEFN only if you want startup/remote auto bridge activation instead of the manual console bridge.");
            }
        }
        else if (manualBridgeCanActivateInCurrentEditor && (bool?)pendingSummary["passed"] != true)
        {
            nextActions.Add("Run packageBridgePythonConsoleCommand or httpBridgePythonConsoleCommand only from a UEFN console/output-log executor explicitly switched to Python mode; a default Cmd/UE console paste is not evidence that the Python command failed.");
            nextActions.Add("Then run: verify-uefn --packet <packet-id-or-path> --runtime http-bridge");
            nextActions.Add("If using a one-shot pending request instead of HTTP, run manualBridgePythonConsoleCommand in a proven Python-mode surface, then run: verify-uefn --runtime pending-status --wait-seconds 30 --poll-seconds 2");
            if (startupOrRemoteRestartRequired)
            {
                nextActions.Add("Restart UEFN only if you want startup/remote auto bridge activation instead of the manual console bridge.");
            }
        }
        else if (pythonInterpreterNotInitialized && (bool?)pendingSummary["passed"] != true)
        {
            nextActions.Add("Do not run the bridge command as if this editor is bridge-ready; current live evidence is only settings-level Python, not interpreter initialization.");
            nextActions.Add("Find or enable a real in-editor Python activation surface for this UEFN build, then rerun uefn-readiness and start the HTTP/manual bridge only after interpreter initialization is observed.");
            nextActions.Add("Use verify-uefn --runtime reflection only as partial UEFN-generated visibility evidence until full package-load verification is available.");
        }
        else if (pythonActivationNotObserved && (bool?)pendingSummary["passed"] != true)
        {
            nextActions.Add("UEFN Python appears initialized, but no Codex bridge, HTTP listener, or Python remote-execution marker has run in this session.");
            nextActions.Add("Start the HTTP/manual bridge from a real in-editor Python surface, then run: verify-uefn --packet <packet-id-or-path> --runtime http-bridge");
            nextActions.Add("Use pending-status only to audit an already queued startup/manual request.");
        }
        else if (pythonActivationProbeObserved && (bool?)pendingSummary["passed"] != true)
        {
            nextActions.Add("The minimal Python activation probe ran in this UEFN session, so run httpBridgePythonConsoleCommand or packageBridgePythonConsoleCommand from the same Python surface.");
            nextActions.Add("Then run: verify-uefn --packet <packet-id-or-path> --runtime http-bridge");
            nextActions.Add("If the full bridge still fails, inspect pythonActivationProbeStatus and httpBridgeStatusPath instead of repeating fresh UEFN launches.");
        }
        else if (issues.Count == 0 && (bool?)pendingSummary["passed"] != true)
        {
            nextActions.Add("Open the configured UEFN project and run httpBridgePythonConsoleCommand only from a UEFN Python-mode console surface to start the live HTTP verifier.");
            nextActions.Add("Run verify-uefn --packet <packet-id-or-path> --runtime http-bridge, or use --runtime auto to queue a pending request when no live bridge is running.");
            nextActions.Add("Inspect the result with: verify-uefn --runtime pending-status --wait-seconds 30 --poll-seconds 2");
        }

        var report = new JsonObject
        {
            ["schemaVersion"] = "1.0.0",
            ["tool"] = "CodexUefnTools.Cli",
            ["mode"] = "uefn_readiness",
            ["status"] = topLevelStatus,
            ["hostPreflightStatus"] = hostPreflightStatus,
            ["packageLoadVerificationReadiness"] = new JsonObject
            {
                ["status"] = packageLoadVerificationReadinessStatus,
                ["runtime_available_now"] = packageLoadVerificationRuntimeAvailable,
                ["pending_verification_passed"] = pendingVerificationPassed,
                ["http_bridge_running"] = httpBridgeReady,
                ["verse_message_server_active"] = verseMessageServerActive,
                ["verse_message_server_is_package_load_runtime"] = false,
                ["manual_bridge_can_run_in_current_editor"] = manualBridgeCanRunInCurrentEditor,
                ["manual_bridge_can_activate_in_current_editor"] = manualBridgeCanActivateInCurrentEditor,
                ["python_activation_status"] = pythonActivationStatus,
                ["blocking_diagnostic_count"] = packageLoadVerificationBlockingDiagnostics.Count,
                ["blocking_diagnostic_codes"] = packageLoadVerificationBlockingDiagnosticCodes,
                ["blocking_diagnostics"] = packageLoadVerificationBlockingDiagnostics,
                ["reason"] = packageLoadVerificationReadinessStatus switch
                {
                    "passed_pending_report" => "A queued in-UEFN verification report has already passed with matching provenance.",
                    "http_bridge_running" => "The verification-only HTTP bridge is reachable for immediate package-load verification.",
                    "manual_bridge_activation_required" => "Host preflight passed and the current editor has initialized Python evidence for running the manual bridge, but the bridge has not run yet.",
                    "python_probe_observed_bridge_not_started" => "Host preflight passed and the minimal Python activation probe ran in this UEFN session, but the full verifier bridge has not run yet.",
                    "python_interpreter_not_initialized" => "Host preflight passed, but the live UEFN log only proves settings-level Python and not interpreter initialization.",
                    "python_activation_not_observed" => "Host preflight passed, but no Codex bridge, HTTP listener, or Python remote-execution marker has run inside UEFN.",
                    "needs_open_uefn_editor" => "Host preflight passed, but no live UEFN editor is available for package-load verification.",
                    "blocked_by_host_preflight" => "Host preflight has blocking issues that must be fixed before UEFN package-load verification can run.",
                    _ => "Host preflight passed, but no currently usable UEFN package-load verification runtime is available."
                }
            },
            ["generatedUtc"] = DateTimeOffset.UtcNow.ToString("O"),
            ["paths"] = paths,
            ["checks"] = checks,
            ["configVerification"] = configVerification,
            ["userConfigVerification"] = userConfigVerification,
            ["legacyUserConfigVerification"] = legacyUserConfigVerification,
            ["revisionControlIgnore"] = revisionControlIgnore,
            ["localProjectPythonUserSetting"] = localProjectPythonSetting,
            ["pythonSyntaxChecks"] = syntaxChecks,
            ["manualBridgeStartCommand"] = BuildUefnManualBridgeStartCommand(config),
            ["packageBridgePythonConsoleCommand"] = BuildUefnPackageBridgePythonConsoleCommand(config),
            ["packageBridgeInitPath"] = BuildUefnBridgePackageInitPath(config),
            ["pythonActivationProbePythonConsoleCommand"] = BuildUefnPythonActivationProbePythonConsoleCommand(config),
            ["pythonActivationProbeUnrealConsoleCommand"] = BuildUefnPythonActivationProbeUnrealConsoleCommand(config),
            ["pythonActivationProbeScriptPath"] = activationProbeScriptPath,
            ["pythonActivationProbeStatusPath"] = activationProbeStatusPath,
            ["pythonActivationProbeStatus"] = BuildJsonFileSnapshot(activationProbeStatusPath),
            ["manualBridgePythonConsoleCommand"] = BuildUefnManualBridgePythonConsoleCommand(config),
            ["manualBridgeUnrealConsoleCommand"] = BuildUefnManualBridgeUnrealConsoleCommand(config),
            ["manualBridgeScriptPath"] = BuildUefnManualBridgeScriptPath(config),
            ["httpBridgePythonConsoleCommand"] = BuildUefnHttpBridgePythonConsoleCommand(config),
            ["httpBridgeUnrealConsoleCommand"] = BuildUefnHttpBridgeUnrealConsoleCommand(config),
            ["operatorActivationGuidance"] = BuildUefnBridgeOperatorActivationGuidance(config),
            ["httpBridgeScriptPath"] = BuildUefnHttpBridgeScriptPath(config),
            ["httpBridgeStatusPath"] = BuildUefnHttpBridgeStatusPath(config),
            ["httpBridgeStatusExists"] = !string.IsNullOrWhiteSpace(httpBridgeStatusPath) && File.Exists(httpBridgeStatusPath),
            ["httpBridgeProbe"] = httpBridgeProbe.DeepClone(),
            ["httpBridgeRuntimeState"] = httpBridgeRuntimeState,
            ["verseMessageServer"] = verseMessageServerDiagnostics.DeepClone(),
            ["pythonActivationSurface"] = pythonActivationSurface,
            ["bridgeCallbackPolicy"] = string.IsNullOrWhiteSpace(uefnExe) ? new JsonObject() : BuildUefnBridgeCallbackPolicy(uefnExe),
            ["runtimeDiagnostics"] = runtimeDiagnostics ?? new JsonObject(),
            ["manualBridgeActivation"] = manualBridgeActivation,
            ["verificationRuntimePath"] = new JsonObject
            {
                ["status"] = httpBridgeReady
                    ? "http_bridge_running"
                    : manualBridgeCanRunInCurrentEditor
                    ? "manual_current_editor_available"
                    : startupOrRemoteRestartRequired
                    ? "startup_or_remote_restart_required"
                    : pythonActivationProbeObserved
                    ? "python_probe_observed_bridge_not_started"
                    : pythonInterpreterNotInitialized
                    ? "python_interpreter_not_initialized"
                    : pythonActivationNotObserved
                    ? "python_activation_not_observed"
                    : "auto_or_pending_available",
                ["http_bridge_running"] = httpBridgeReady,
                ["manual_bridge_can_run_in_current_editor"] = manualBridgeCanRunInCurrentEditor,
                ["startup_or_remote_requires_restart"] = startupOrRemoteRestartRequired,
                ["python_activation_status"] = pythonActivationStatus,
                ["verse_message_server_active"] = verseMessageServerActive,
                ["verse_message_server_is_package_load_runtime"] = false,
                ["requires_editor_restart_for_manual_console"] = (bool?)manualBridgeActivation["requires_editor_restart_for_manual_console"] == true
            },
            ["pending"] = pendingSummary,
            ["requirePendingPass"] = requirePendingPass,
            ["issues"] = issues,
            ["warnings"] = warnings,
            ["nextActions"] = nextActions
        };

        SaveJson(reportPath, report);
        Console.WriteLine(reportPath);
        return string.Equals(topLevelStatus, "passed", StringComparison.OrdinalIgnoreCase) ? 0 : 1;
    }

    private static int UefnPythonMode(Dictionary<string, List<string>> options)
    {
        var config = LoadConfig();
        var id = $"{DateTimeOffset.UtcNow:yyyyMMddHHmmss}-{Guid.NewGuid():N}"[..24];
        var reportPath = Path.Combine(StateRoot(), "reports", $"UefnPythonMode-{id}.json");
        var settingsPath = ResolveUefnEditorPerProjectUserSettingsPath();
        var uefnExe = ResolveUefnEditorExe(config);
        var runningUefnProcesses = GetRunningProcessIdsByExecutableName(uefnExe);
        var dryRun = Has(options, "dry-run");
        var backupOnly = Has(options, "backup-only");
        var allowRunningEditorWrite = Has(options, "allow-running-editor-write");
        var restoreOption = Get(options, "restore");
        var restrictiveModeOption = Get(options, "set-restrictive-mode") ?? Get(options, "restrictive-mode");
        var saveRestrictiveModeOption = Get(options, "set-save-restrictive-mode") ?? Get(options, "save-restrictive-mode");
        var mutationRequested = !string.IsNullOrWhiteSpace(restoreOption)
            || !string.IsNullOrWhiteSpace(restrictiveModeOption)
            || !string.IsNullOrWhiteSpace(saveRestrictiveModeOption);
        var before = BuildUefnLocalEditorPythonModeDiagnostics();
        var issues = new JsonArray();
        var warnings = new JsonArray();
        var requestedChanges = new JsonObject();
        var changed = false;
        var backupPath = "";
        var restoreSourcePath = "";

        void AddIssue(string code, string message)
        {
            issues.Add(new JsonObject
            {
                ["severity"] = "error",
                ["code"] = code,
                ["message"] = message
            });
        }

        void AddWarning(string code, string message)
        {
            warnings.Add(new JsonObject
            {
                ["severity"] = "warning",
                ["code"] = code,
                ["message"] = message
            });
        }

        if (runningUefnProcesses.Count > 0 && mutationRequested && !dryRun && !allowRunningEditorWrite)
        {
            AddIssue(
                "uefn.python_mode_running_editor_write_refused",
                "UEFN is currently running. This command refuses to mutate local Python mode settings while the editor is open unless --allow-running-editor-write is provided. Close/reopen UEFN for a clean experiment.");
        }

        if ((mutationRequested || backupOnly) && !File.Exists(settingsPath) && string.IsNullOrWhiteSpace(restoreOption))
        {
            AddIssue(
                "uefn.python_mode_settings_missing",
                $"UEFN EditorPerProjectUserSettings.ini is missing and no restore source was provided: {settingsPath}");
        }

        if (!string.IsNullOrWhiteSpace(restrictiveModeOption))
        {
            requestedChanges[UefnValkyrieRestrictiveModeKey] = ParseBoolOption(restrictiveModeOption, "--set-restrictive-mode");
        }
        if (!string.IsNullOrWhiteSpace(saveRestrictiveModeOption))
        {
            requestedChanges[UefnValkyrieSaveRestrictiveModeKey] = ParseBoolOption(saveRestrictiveModeOption, "--set-save-restrictive-mode");
        }

        if (issues.Count == 0 && (mutationRequested || backupOnly) && File.Exists(settingsPath) && !dryRun)
        {
            var backupDir = Path.Combine(StateRoot(), "backups", "uefn-python-mode", id);
            Directory.CreateDirectory(backupDir);
            backupPath = Path.Combine(backupDir, "EditorPerProjectUserSettings.ini");
            File.Copy(settingsPath, backupPath, overwrite: true);
        }

        if (issues.Count == 0 && !string.IsNullOrWhiteSpace(restoreOption))
        {
            restoreSourcePath = ResolveUefnPythonModeRestoreSource(restoreOption);
            if (!File.Exists(restoreSourcePath))
            {
                AddIssue(
                    "uefn.python_mode_restore_source_missing",
                    $"Restore source does not exist or could not be resolved to an ini backup: {restoreOption}");
            }
            else if (!dryRun)
            {
                Directory.CreateDirectory(Path.GetDirectoryName(settingsPath) ?? StateRoot());
                File.Copy(restoreSourcePath, settingsPath, overwrite: true);
                changed = true;
            }
        }
        else if (issues.Count == 0 && requestedChanges.Count > 0)
        {
            var lines = File.Exists(settingsPath)
                ? File.ReadAllLines(settingsPath, Encoding.UTF8).ToList()
                : [];
            foreach (var change in requestedChanges)
            {
                var value = change.Value?.GetValue<bool>() == true ? "True" : "False";
                changed |= SetIniScalarValue(lines, UefnValkyrieEditorConfigSection, change.Key, value);
            }
            if (!dryRun && changed)
            {
                WriteAllLinesIfChanged(settingsPath, lines);
            }
        }

        var after = BuildUefnLocalEditorPythonModeDiagnostics();
        JsonObject runtimeDiagnostics;
        try
        {
            runtimeDiagnostics = BuildUefnVerificationHostRuntimeDiagnostics(config, uefnExe);
        }
        catch (Exception ex)
        {
            runtimeDiagnostics = new JsonObject
            {
                ["status"] = "unavailable",
                ["error"] = ex.Message
            };
        }
        var recentRestrictiveModeExperiment = BuildRecentUefnRestrictiveModeExperimentAssessment(
            (bool?)after[UefnValkyrieRestrictiveModeKey],
            settingsPath);

        if (mutationRequested)
        {
            AddWarning(
                "uefn.python_mode_experiment_requires_reopen_and_runtime_proof",
                "Changing UEFN local Python mode settings is only an experiment. It cannot prove package-load verification until the configured UEFN project is reopened and uefn-readiness shows Python interpreter initialization, an HTTP bridge, or a completed pending bridge report.");
        }
        if (string.Equals(
                (string?)recentRestrictiveModeExperiment["status"],
                "requested_false_reverted_to_true_after_reopen",
                StringComparison.OrdinalIgnoreCase))
        {
            AddWarning(
                "uefn.python_mode_restrictive_mode_reverted_after_reopen",
                "The most recent successful restrictive-mode experiment requested bValkyrieRestrictiveMode=False, but the current UEFN settings read True. Treat this flag as not user-persistent in this install until UEFN evidence proves otherwise.");
        }
        if ((bool?)recentRestrictiveModeExperiment["untestedDurableRestrictiveModeVariant"] == true)
        {
            AddWarning(
                "uefn.python_mode_save_restrictive_variant_untested",
                "The previous restrictive-mode False experiment did not also request bSaveValkyrieRestrictiveMode=True. That durable-save variant remains an unproven diagnostic only, and still cannot prove package-load verification without reopened-editor bridge evidence.");
        }

        var status = issues.Count > 0
            ? (runningUefnProcesses.Count > 0 && mutationRequested && !dryRun && !allowRunningEditorWrite ? "blocked_running_editor" : "failed")
            : dryRun && mutationRequested
                ? "dry_run"
            : !string.IsNullOrWhiteSpace(restoreOption) && changed
                ? "restored_reopen_required"
            : requestedChanges.Count > 0 && changed
                ? "changed_reopen_required"
            : backupOnly
                ? "backup_created"
            : "checked";

        var report = new JsonObject
        {
            ["schemaVersion"] = "1.0.0",
            ["tool"] = "CodexUefnTools.Cli",
            ["mode"] = "uefn_python_mode",
            ["status"] = status,
            ["createdUtc"] = DateTimeOffset.UtcNow.ToString("O"),
            ["settingsPath"] = settingsPath,
            ["settingsExists"] = File.Exists(settingsPath),
            ["uefnProject"] = (string?)config["uefnProject"],
            ["uefnExecutable"] = uefnExe,
            ["runningUefnProcessIds"] = runningUefnProcesses.DeepClone(),
            ["runningUefnProcessCount"] = runningUefnProcesses.Count,
            ["dryRun"] = dryRun,
            ["backupOnly"] = backupOnly,
            ["allowRunningEditorWrite"] = allowRunningEditorWrite,
            ["mutationRequested"] = mutationRequested,
            ["changed"] = changed && !dryRun,
            ["backupPath"] = backupPath,
            ["restoreSourcePath"] = restoreSourcePath,
            ["requestedChanges"] = requestedChanges,
            ["before"] = before,
            ["after"] = after,
            ["runtimeDiagnostics"] = runtimeDiagnostics,
            ["recentRestrictiveModeExperiment"] = recentRestrictiveModeExperiment,
            ["requiresUefnReopenBeforeEffect"] = mutationRequested,
            ["settingsChangeCanProvePythonInitialization"] = false,
            ["proofRequiredAfterExperiment"] = "Rerun uefn-readiness after reopening the configured UEFN project. Treat the experiment as successful only if Python interpreter initialization, a running HTTP bridge, or a completed in-UEFN package-load bridge report is observed.",
            ["issues"] = issues,
            ["warnings"] = warnings
        };

        SaveJson(reportPath, report);
        if (Has(options, "json"))
        {
            Console.WriteLine(report.ToJsonString(JsonOptions));
        }
        else
        {
            Console.WriteLine(reportPath);
            Console.WriteLine($"Status: {status}");
            Console.WriteLine($"Settings: {settingsPath}");
            if (!string.IsNullOrWhiteSpace(backupPath))
            {
                Console.WriteLine($"Backup: {backupPath}");
            }
            if (runningUefnProcesses.Count > 0)
            {
                Console.WriteLine($"Running UEFN processes: {string.Join(", ", runningUefnProcesses.Select(processId => processId?.ToString()).Where(text => !string.IsNullOrWhiteSpace(text)))}");
            }
            if (mutationRequested)
            {
                Console.WriteLine("Any settings change requires reopening the configured UEFN project and proving interpreter/bridge activation before package-load verification can pass.");
            }
            var recentExperimentStatus = (string?)recentRestrictiveModeExperiment["status"];
            if (string.Equals(recentExperimentStatus, "requested_false_reverted_to_true_after_reopen", StringComparison.OrdinalIgnoreCase))
            {
                Console.WriteLine("Recent restrictive-mode experiment: requested False, current settings are True after reopen.");
            }
        }

        return issues.Count == 0 ? 0 : 1;
    }

    private static JsonObject BuildUefnReadinessPendingSummary(
        JsonObject config,
        Dictionary<string, List<string>> options,
        Action<string, string> addIssue,
        Action<string, string> addWarning)
    {
        var contentPath = (string?)config["uefnContentPath"] ?? "";
        var requirePendingPass = Has(options, "require-pending-pass");
        var pendingPathOption = Get(options, "pending-path") ?? Get(options, "pending");
        var pendingPath = string.IsNullOrWhiteSpace(pendingPathOption) && !string.IsNullOrWhiteSpace(contentPath)
            ? Path.Combine(contentPath, "Python", "codex_uefn_verify_pending.json")
            : pendingPathOption ?? "";
        if (!string.IsNullOrWhiteSpace(pendingPath) && !Path.IsPathRooted(pendingPath))
        {
            pendingPath = Path.GetFullPath(Path.Combine(WorkspaceRoot(), pendingPath));
        }

        var summary = new JsonObject
        {
            ["required"] = requirePendingPass,
            ["path"] = pendingPath,
            ["exists"] = !string.IsNullOrWhiteSpace(pendingPath) && File.Exists(pendingPath),
            ["passed"] = false
        };

        if (string.IsNullOrWhiteSpace(pendingPath))
        {
            if (requirePendingPass)
            {
                addIssue(
                    "uefn.readiness_pending_path_unresolved",
                    "A passing pending startup verification was required, but the pending request path could not be resolved.");
            }
            else
            {
                addWarning(
                    "uefn.readiness_pending_path_unresolved",
                    "The pending startup verification path could not be resolved.");
            }
            return summary;
        }

        if (!File.Exists(pendingPath))
        {
            if (requirePendingPass)
            {
                addIssue(
                    "uefn.readiness_pending_missing",
                    $"A passing pending startup verification was required, but no pending request exists at {pendingPath}.");
            }
            else
            {
                addWarning(
                    "uefn.readiness_pending_missing",
                    $"No queued startup verification request exists at {pendingPath}.");
            }
            return summary;
        }

        JsonObject? pending = null;
        try
        {
            pending = JsonNode.Parse(File.ReadAllText(pendingPath))?.AsObject();
        }
        catch (Exception ex)
        {
            var message = $"Queued startup verification JSON could not be read: {ex.Message}";
            if (requirePendingPass)
            {
                addIssue("uefn.readiness_pending_unreadable", message);
            }
            else
            {
                addWarning("uefn.readiness_pending_unreadable", message);
            }
        }

        if (pending is null)
        {
            return summary;
        }

        summary["request"] = pending.DeepClone();
        var pendingStatus = ((string?)pending["status"] ?? "").Trim().ToLowerInvariant();
        var pendingSyntaxStatus = ((string?)pending["python_syntax_status"] ?? "").Trim().ToLowerInvariant();
        summary["status"] = pendingStatus;
        summary["python_syntax_status"] = pendingSyntaxStatus;
        summary["request_id"] = (string?)pending["request_id"];

        if (pendingSyntaxStatus == "failed")
        {
            var message = "The queued startup verifier or bridge failed syntax compilation before UEFN startup verification could run.";
            if (requirePendingPass)
            {
                addIssue("uefn.readiness_pending_python_syntax_failed", message);
            }
            else
            {
                addWarning("uefn.readiness_pending_python_syntax_failed", message);
            }
        }

        var linkedReportPath = (string?)pending["report_path"] ?? "";
        JsonObject? linkedReport = null;
        if (!string.IsNullOrWhiteSpace(linkedReportPath) && File.Exists(linkedReportPath))
        {
            try
            {
                linkedReport = JsonNode.Parse(File.ReadAllText(linkedReportPath))?.AsObject();
            }
            catch (Exception ex)
            {
                var message = $"Linked UEFN verification report could not be read: {ex.Message}";
                if (requirePendingPass)
                {
                    addIssue("uefn.readiness_pending_report_unreadable", message);
                }
                else
                {
                    addWarning("uefn.readiness_pending_report_unreadable", message);
                }
            }
        }

        var linkedStatus = (string?)linkedReport?["status"] ?? "";
        var linkedPendingProvenancePassed = PendingStartupReportProvenancePassed(
            pending,
            linkedReport,
            pendingPath,
            out var linkedPendingProvenanceReason);
        var linked = new JsonObject
        {
            ["path"] = linkedReportPath,
            ["exists"] = !string.IsNullOrWhiteSpace(linkedReportPath) && File.Exists(linkedReportPath),
            ["status"] = linkedStatus,
            ["runtime"] = (string?)linkedReport?["runtime"],
            ["bridge_mode"] = (string?)linkedReport?["bridge"]?["mode"],
            ["request_id"] = (string?)linkedReport?["bridge"]?["request_id"],
            ["pending_file"] = (string?)linkedReport?["bridge"]?["pending_file"],
            ["issue_count"] = linkedReport?["issues"] is JsonArray linkedIssues ? linkedIssues.Count : null,
            ["pending_provenance_passed"] = linkedPendingProvenancePassed,
            ["pending_provenance_reason"] = linkedPendingProvenanceReason
        };
        summary["linked_report"] = linked;

        var passed = pendingStatus == "completed"
                     && string.Equals(linkedStatus, "passed", StringComparison.OrdinalIgnoreCase)
                     && linkedPendingProvenancePassed;
        summary["passed"] = passed;
        if (pendingStatus == "completed"
            && string.Equals(linkedStatus, "passed", StringComparison.OrdinalIgnoreCase)
            && !linkedPendingProvenancePassed)
        {
            var message = $"The linked report is passed but does not prove it came from the queued UEFN startup bridge: {linkedPendingProvenanceReason}";
            if (requirePendingPass)
            {
                addIssue("uefn.readiness_pending_report_provenance_failed", message);
            }
            else
            {
                addWarning("uefn.readiness_pending_report_provenance_failed", message);
            }
        }
        if (!passed && !requirePendingPass)
        {
            addWarning(
                "uefn.readiness_pending_not_passed",
                string.IsNullOrWhiteSpace(pendingStatus)
                    ? "Queued startup verification has no status yet."
                    : $"Queued startup verification status is '{pendingStatus}', linked report status is '{linkedStatus}'.");
        }

        return summary;
    }

    private static bool EnsureUefnProjectPythonEnabled(JsonObject config)
    {
        var uefnProjectPath = (string?)config["uefnProject"] ?? throw new InvalidOperationException("config.uefnProject is missing");
        var project = JsonNode.Parse(File.ReadAllText(uefnProjectPath))!.AsObject();
        var dataSets = project["dataSets"] as JsonObject;
        var experimental = dataSets?["experimental"] as JsonObject;
        var pythonExperimental = experimental?["pythonExperimental"] as JsonObject;
        if (pythonExperimental is null && project["pythonExperimental"] is JsonObject topLevelPythonExperimental)
        {
            pythonExperimental = topLevelPythonExperimental;
        }
        if (pythonExperimental is null)
        {
            dataSets ??= new JsonObject();
            project["dataSets"] = dataSets;
            experimental ??= new JsonObject();
            dataSets["experimental"] = experimental;
            pythonExperimental = new JsonObject();
            experimental["pythonExperimental"] = pythonExperimental;
        }

        var alreadyEnabled = (bool?)pythonExperimental["bEnablePythonForProject"] == true;
        if (!alreadyEnabled)
        {
            pythonExperimental["bEnablePythonForProject"] = true;
            SaveJson(uefnProjectPath, project);
        }
        return alreadyEnabled;
    }

    private static string EnsureUefnPythonRemoteExecutionConfig(JsonObject config)
    {
        var defaultEnginePath = ResolveUefnPythonRemoteExecutionConfigPath(config);
        EnsureUefnPythonSettingsConfig(config, defaultEnginePath, "127.0.0.1");
        var userDefaultEnginePath = ResolveUefnPythonUserConfigPath();
        EnsureUefnPythonSettingsConfig(config, userDefaultEnginePath, "127.0.0.1");
        var legacyUserDefaultEnginePath = ResolveUefnPythonLegacyUserConfigPath();
        EnsureUefnPythonSettingsConfig(config, legacyUserDefaultEnginePath, "127.0.0.1");
        return defaultEnginePath;
    }

    private static void EnsureUefnPythonSettingsConfig(JsonObject config, string defaultEnginePath, string multicastBindAddress)
    {
        var configDir = Path.GetDirectoryName(defaultEnginePath) ?? throw new InvalidOperationException("Unable to resolve UEFN Config directory.");
        Directory.CreateDirectory(configDir);
        UpsertIniSection(
            defaultEnginePath,
            "[/Script/PythonScriptPlugin.PythonScriptPluginSettings]",
            [
                ("bRemoteExecution", "True"),
                ("RemoteExecutionMulticastGroupEndpoint", UefnPythonRemoteExecutionMulticastGroupEndpoint),
                ("RemoteExecutionMulticastBindAddress", multicastBindAddress),
                ("RemoteExecutionSendBufferSizeBytes", "2097152"),
                ("RemoteExecutionReceiveBufferSizeBytes", "2097152"),
                ("RemoteExecutionMulticastTtl", "0"),
                ("bRunPipInstallOnStartup", "False")
            ]);
        var contentPath = (string?)config["uefnContentPath"];
        if (!string.IsNullOrWhiteSpace(contentPath))
        {
            var pythonDir = Path.Combine(contentPath, "Python");
            UpsertIniArrayValue(
                defaultEnginePath,
                "[/Script/PythonScriptPlugin.PythonScriptPluginSettings]",
                "+AdditionalPaths",
                $"(Path=\"{ToUnrealConfigPath(pythonDir)}\")");
            foreach (var legacyStartupScript in UefnLegacyStartupScriptConfigValues)
            {
                RemoveIniArrayValue(
                    defaultEnginePath,
                    "[/Script/PythonScriptPlugin.PythonScriptPluginSettings]",
                    "+StartupScripts",
                    legacyStartupScript);
            }
            UpsertIniArrayValue(
                defaultEnginePath,
                "[/Script/PythonScriptPlugin.PythonScriptPluginSettings]",
                "+StartupScripts",
                UefnStartupScriptConfigCommand);
        }
    }

    private static JsonObject BuildUefnPythonConfigVerification(JsonObject config, string defaultEnginePath)
    {
        const string section = "[/Script/PythonScriptPlugin.PythonScriptPluginSettings]";
        var checks = new JsonArray();
        var status = "passed";
        var configExists = File.Exists(defaultEnginePath);
        var lines = configExists
            ? File.ReadAllLines(defaultEnginePath, Encoding.UTF8).ToList()
            : [];
        var sectionIndex = lines.FindIndex(line => string.Equals(line.Trim(), section, StringComparison.OrdinalIgnoreCase));
        var sectionLines = new List<string>();
        if (sectionIndex >= 0)
        {
            var endIndex = sectionIndex + 1;
            while (endIndex < lines.Count && !IsIniSectionHeader(lines[endIndex]))
            {
                endIndex++;
            }
            sectionLines = lines
                .Skip(sectionIndex + 1)
                .Take(endIndex - sectionIndex - 1)
                .Select(line => line.Trim())
                .Where(line => !string.IsNullOrWhiteSpace(line))
                .ToList();
        }

        void AddCheck(string name, string expectedLine, bool passed)
        {
            if (!passed)
            {
                status = "failed";
            }
            checks.Add(new JsonObject
            {
                ["name"] = name,
                ["expected"] = expectedLine,
                ["passed"] = passed
            });
        }

        bool HasLine(string expectedLine)
            => sectionLines.Any(line => string.Equals(line, expectedLine, StringComparison.OrdinalIgnoreCase));

        AddCheck("python_settings_section", section, sectionIndex >= 0);
        AddCheck("remote_execution_enabled", "bRemoteExecution=True", HasLine("bRemoteExecution=True"));
        AddCheck("remote_execution_multicast_group", $"RemoteExecutionMulticastGroupEndpoint={UefnPythonRemoteExecutionMulticastGroupEndpoint}", HasLine($"RemoteExecutionMulticastGroupEndpoint={UefnPythonRemoteExecutionMulticastGroupEndpoint}"));
        AddCheck("remote_execution_bind_address", $"RemoteExecutionMulticastBindAddress={UefnPythonRemoteExecutionMulticastBindAddress}", HasLine($"RemoteExecutionMulticastBindAddress={UefnPythonRemoteExecutionMulticastBindAddress}"));
        AddCheck("remote_execution_send_buffer", "RemoteExecutionSendBufferSizeBytes=2097152", HasLine("RemoteExecutionSendBufferSizeBytes=2097152"));
        AddCheck("remote_execution_receive_buffer", "RemoteExecutionReceiveBufferSizeBytes=2097152", HasLine("RemoteExecutionReceiveBufferSizeBytes=2097152"));
        AddCheck("remote_execution_ttl", "RemoteExecutionMulticastTtl=0", HasLine("RemoteExecutionMulticastTtl=0"));
        AddCheck("pip_install_disabled", "bRunPipInstallOnStartup=False", HasLine("bRunPipInstallOnStartup=False"));

        var contentPath = (string?)config["uefnContentPath"];
        if (!string.IsNullOrWhiteSpace(contentPath))
        {
            var pythonDir = ToUnrealConfigPath(Path.Combine(contentPath, "Python"));
            AddCheck("startup_python_additional_path", $"+AdditionalPaths=(Path=\"{pythonDir}\")", HasLine($"+AdditionalPaths=(Path=\"{pythonDir}\")"));
            AddCheck("startup_python_bootstrap_script", $"+StartupScripts={UefnStartupScriptConfigCommand}", HasLine($"+StartupScripts={UefnStartupScriptConfigCommand}"));
        }
        else
        {
            AddCheck("startup_python_additional_path", "config.uefnContentPath", false);
            AddCheck("startup_python_bootstrap_script", "config.uefnContentPath", false);
        }

        return new JsonObject
        {
            ["status"] = status,
            ["path"] = defaultEnginePath,
            ["exists"] = configExists,
            ["section"] = section,
            ["sectionFound"] = sectionIndex >= 0,
            ["checks"] = checks
        };
    }

    private static bool UefnPythonConfigVerificationPassed(JsonObject verification)
        => string.Equals((string?)verification["status"], "passed", StringComparison.OrdinalIgnoreCase);

    private static bool UefnTransientUserConfigMissingIsAllowed(JsonObject userVerification, JsonObject projectVerification, JsonObject legacyUserVerification)
        => (bool?)userVerification["exists"] == false
            && UefnPythonConfigVerificationPassed(projectVerification)
            && UefnPythonConfigVerificationPassed(legacyUserVerification);

    private static string ResolveUefnRoot(JsonObject config)
    {
        var uefnRoot = (string?)config["uefnRoot"];
        if (!string.IsNullOrWhiteSpace(uefnRoot))
        {
            return uefnRoot;
        }

        var uefnProjectPath = (string?)config["uefnProject"] ?? throw new InvalidOperationException("config.uefnProject is missing");
        return Path.GetDirectoryName(uefnProjectPath) ?? throw new InvalidOperationException("Unable to resolve UEFN project root.");
    }

    private static string ResolveUefnRevisionControlIgnorePath(JsonObject config)
        => Path.Combine(ResolveUefnRoot(config), ".urcignore");

    private static JsonObject EnsureUefnBridgeRevisionControlIgnore(JsonObject config)
    {
        var path = ResolveUefnRevisionControlIgnorePath(config);
        var status = BuildUefnBridgeRevisionControlIgnoreStatus(config);
        var missingPatterns = status["missing_patterns"] as JsonArray ?? new JsonArray();
        if (missingPatterns.Count == 0)
        {
            return status;
        }

        try
        {
            var existedBefore = File.Exists(path);
            var existing = existedBefore ? File.ReadAllText(path, Encoding.UTF8) : "";
            string? backupPath = null;
            if (existedBefore)
            {
                backupPath = Path.Combine(
                    StateRoot(),
                    "backups",
                    "uefn-urcignore",
                    $"{DateTimeOffset.UtcNow:yyyyMMddHHmmss}-{Guid.NewGuid():N}"[..24],
                    ".urcignore");
                Directory.CreateDirectory(Path.GetDirectoryName(backupPath)!);
                File.Copy(path, backupPath, overwrite: false);
            }

            var builder = new StringBuilder(existing.TrimEnd('\r', '\n'));
            if (builder.Length > 0)
            {
                builder.AppendLine();
                builder.AppendLine();
            }
            builder.AppendLine("# Codex UEFN verification bridge files.");
            foreach (var pattern in UefnBridgeUrcIgnorePatterns)
            {
                var normalized = NormalizeUrcIgnorePattern(pattern);
                var alreadyPresent = existing
                    .Split(["\r\n", "\n"], StringSplitOptions.None)
                    .Select(NormalizeUrcIgnorePattern)
                    .Any(line => string.Equals(line, normalized, StringComparison.OrdinalIgnoreCase));
                if (!alreadyPresent)
                {
                    builder.AppendLine(pattern);
                }
            }

            Directory.CreateDirectory(Path.GetDirectoryName(path)!);
            WriteTextIfChanged(path, builder.ToString());
            status = BuildUefnBridgeRevisionControlIgnoreStatus(config);
            status["changed"] = true;
            status["status"] = (bool?)status["covers_content_python"] == true
                ? existedBefore ? "updated" : "created"
                : "failed";
            status["backup_path"] = backupPath;
            status["existed_before"] = existedBefore;
            return status;
        }
        catch (Exception ex) when (ex is IOException or UnauthorizedAccessException)
        {
            status["status"] = "failed";
            status["changed"] = false;
            status["error"] = ex.Message;
            return status;
        }
    }

    private static JsonObject BuildUefnBridgeRevisionControlIgnoreStatus(JsonObject config)
    {
        var path = ResolveUefnRevisionControlIgnorePath(config);
        var exists = File.Exists(path);
        var normalizedLines = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        string? readError = null;
        if (exists)
        {
            try
            {
                foreach (var line in File.ReadAllLines(path, Encoding.UTF8))
                {
                    var normalized = NormalizeUrcIgnorePattern(line);
                    if (!string.IsNullOrWhiteSpace(normalized))
                    {
                        normalizedLines.Add(normalized);
                    }
                }
            }
            catch (Exception ex) when (ex is IOException or UnauthorizedAccessException)
            {
                readError = ex.Message;
            }
        }

        var requiredPatterns = new JsonArray();
        var missingPatterns = new JsonArray();
        foreach (var pattern in UefnBridgeUrcIgnorePatterns)
        {
            requiredPatterns.Add(pattern);
            if (!normalizedLines.Contains(NormalizeUrcIgnorePattern(pattern)))
            {
                missingPatterns.Add(pattern);
            }
        }

        var coversContentPython = exists && readError is null && missingPatterns.Count == 0;
        var result = new JsonObject
        {
            ["path"] = path,
            ["exists"] = exists,
            ["status"] = readError is not null ? "failed" : coversContentPython ? "passed" : "missing_patterns",
            ["changed"] = false,
            ["purpose"] = "Keep verification-only UEFN Python bridge/status/request files under Content/Python out of UEFN revision control.",
            ["required_patterns"] = requiredPatterns,
            ["missing_patterns"] = missingPatterns,
            ["covers_content_python"] = coversContentPython
        };
        if (readError is not null)
        {
            result["error"] = readError;
        }
        if (exists)
        {
            try
            {
                result["sha256"] = Sha256File(path);
                result["last_write_utc"] = File.GetLastWriteTimeUtc(path).ToString("O");
            }
            catch (Exception ex) when (ex is IOException or UnauthorizedAccessException)
            {
                result["hash_error"] = ex.Message;
            }
        }
        return result;
    }

    private static bool UefnBridgeRevisionControlIgnorePassed(JsonObject status)
        => (bool?)status["covers_content_python"] == true
            && !string.Equals((string?)status["status"], "failed", StringComparison.OrdinalIgnoreCase);

    private static string NormalizeUrcIgnorePattern(string? value)
    {
        var trimmed = (value ?? "").Trim();
        if (trimmed.Length == 0 || trimmed.StartsWith("#", StringComparison.Ordinal))
        {
            return "";
        }
        return trimmed
            .Replace('\\', '/')
            .TrimStart('/')
            .TrimStart('.', '/');
    }

    private static string ResolveUefnPythonRemoteExecutionConfigPath(JsonObject config)
        => Path.Combine(ResolveUefnRoot(config), "Config", "DefaultEngine.ini");

    private static string ResolveUefnPythonUserConfigPath()
    {
        var localAppData = Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData);
        if (string.IsNullOrWhiteSpace(localAppData))
        {
            throw new InvalidOperationException("LOCALAPPDATA is unavailable; cannot resolve UEFN user Python config.");
        }
        return Path.Combine(localAppData, "UnrealEditorFortnite", "Saved", "Config", "WindowsEditor", "Engine.ini");
    }

    private static string ResolveUefnPythonLegacyUserConfigPath()
    {
        var localAppData = Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData);
        if (string.IsNullOrWhiteSpace(localAppData))
        {
            throw new InvalidOperationException("LOCALAPPDATA is unavailable; cannot resolve UEFN legacy user Python config.");
        }
        return Path.Combine(localAppData, "UnrealEditorFortnite", "Saved", "Config", "WindowsEditor", "DefaultEngine.ini");
    }

    private static string ResolveUefnBridgeConfigStampPath(JsonObject config)
    {
        var contentPath = (string?)config["uefnContentPath"] ?? throw new InvalidOperationException("config.uefnContentPath is missing");
        return Path.Combine(contentPath, "Python", UefnBridgeConfigStampFileName);
    }

    private static IReadOnlyList<UefnBridgeTrackedFile> BuildUefnBridgeTrackedFiles(JsonObject config)
    {
        var files = new List<UefnBridgeTrackedFile>
        {
            new("project_remote_execution_config", ResolveUefnPythonRemoteExecutionConfigPath(config), IsRemoteConfig: true, RequiresStartupReload: true),
            new("user_remote_execution_config", ResolveUefnPythonUserConfigPath(), IsRemoteConfig: true, RequiresStartupReload: true),
            new("legacy_user_remote_execution_config", ResolveUefnPythonLegacyUserConfigPath(), IsRemoteConfig: true, RequiresStartupReload: true),
            new("project_revision_control_ignore", ResolveUefnRevisionControlIgnorePath(config), IsRemoteConfig: false, RequiresStartupReload: false)
        };

        var contentPath = (string?)config["uefnContentPath"];
        if (!string.IsNullOrWhiteSpace(contentPath))
        {
            var pythonDir = Path.Combine(contentPath, "Python");
            files.Add(new("startup_bridge_module", Path.Combine(pythonDir, "codex_uefn_verify_bridge.py"), IsRemoteConfig: false, RequiresStartupReload: true));
            files.Add(new("startup_script", Path.Combine(pythonDir, "codex_uefn_verify_startup.py"), IsRemoteConfig: false, RequiresStartupReload: true));
            files.Add(new("startup_init_unreal", Path.Combine(pythonDir, "init_unreal.py"), IsRemoteConfig: false, RequiresStartupReload: true));
            files.Add(new("package_bridge_init", Path.Combine(pythonDir, "codex_uefn_verify", "__init__.py"), IsRemoteConfig: false, RequiresStartupReload: true));
            files.Add(new("python_activation_probe_script", Path.Combine(pythonDir, "codex_uefn_python_probe.py"), IsRemoteConfig: false, RequiresStartupReload: true));
            files.Add(new("manual_bridge_script", Path.Combine(pythonDir, "codex_uefn_verify_manual.py"), IsRemoteConfig: false, RequiresStartupReload: false));
            files.Add(new("http_verification_bridge_script", Path.Combine(pythonDir, "codex_uefn_verify_http_bridge.py"), IsRemoteConfig: false, RequiresStartupReload: false));
        }

        return files;
    }

    private static string WriteUefnBridgeConfigStamp(JsonObject config)
    {
        var stampPath = ResolveUefnBridgeConfigStampPath(config);
        SaveJson(stampPath, BuildUefnBridgeConfigStamp(config, ReadUefnBridgeConfigStamp(stampPath)));
        return stampPath;
    }

    private static JsonObject? ReadUefnBridgeConfigStamp(string stampPath)
    {
        if (!File.Exists(stampPath))
        {
            return null;
        }

        try
        {
            return JsonNode.Parse(File.ReadAllText(stampPath, Encoding.UTF8))?.AsObject();
        }
        catch (Exception ex) when (ex is JsonException or IOException or UnauthorizedAccessException)
        {
            return null;
        }
    }

    private static Dictionary<string, JsonObject> BuildPreviousUefnBridgeStampFiles(JsonObject? previousStamp)
    {
        var files = new Dictionary<string, JsonObject>(StringComparer.OrdinalIgnoreCase);
        if (previousStamp?["files"] is not JsonArray previousFiles)
        {
            return files;
        }

        foreach (var entry in previousFiles.OfType<JsonObject>())
        {
            var role = (string?)entry["role"];
            if (!string.IsNullOrWhiteSpace(role) && !files.ContainsKey(role))
            {
                files[role] = entry;
            }
        }
        return files;
    }

    private static JsonObject BuildUefnBridgeConfigStamp(JsonObject config, JsonObject? previousStamp = null)
    {
        var files = new JsonArray();
        var previousFiles = BuildPreviousUefnBridgeStampFiles(previousStamp);
        foreach (var trackedFile in BuildUefnBridgeTrackedFiles(config))
        {
            previousFiles.TryGetValue(trackedFile.Role, out var previousFile);
            files.Add(BuildUefnBridgeTrackedFileSnapshot(trackedFile, previousFile));
        }

        return new JsonObject
        {
            ["schemaVersion"] = "1.0.0",
            ["tool"] = "CodexUefnTools.Cli",
            ["generatedUtc"] = DateTimeOffset.UtcNow.ToString("O"),
            ["purpose"] = "UEFN Python bridge config and local Python permission content stamp used to distinguish real bridge changes from UEFN rewriting identical user config at startup.",
            ["files"] = files,
            ["localProjectPythonUserSetting"] = BuildUefnLocalProjectPythonUserSettingStampSnapshot(config, previousStamp?["localProjectPythonUserSetting"] as JsonObject)
        };
    }

    private static JsonObject BuildUefnBridgeTrackedFileSnapshot(UefnBridgeTrackedFile trackedFile, JsonObject? previousStampFile = null)
    {
        var snapshot = new JsonObject
        {
            ["role"] = trackedFile.Role,
            ["path"] = trackedFile.Path,
            ["is_remote_config"] = trackedFile.IsRemoteConfig,
            ["requires_startup_reload"] = trackedFile.RequiresStartupReload,
            ["exists"] = File.Exists(trackedFile.Path)
        };

        if ((bool?)snapshot["exists"] == true)
        {
            var currentLastWriteUtc = File.GetLastWriteTimeUtc(trackedFile.Path);
            snapshot["last_write_utc"] = currentLastWriteUtc.ToString("O");
            snapshot["last_write_utc_source"] = "current_file_mtime";
            try
            {
                var currentSha256 = Sha256File(trackedFile.Path);
                snapshot["sha256"] = currentSha256;
                var previousSha256 = (string?)previousStampFile?["sha256"];
                var previousLastWrite = TryParseDateTimeOffset((string?)previousStampFile?["last_write_utc"]);
                if (!string.IsNullOrWhiteSpace(previousSha256)
                    && string.Equals(currentSha256, previousSha256, StringComparison.OrdinalIgnoreCase)
                    && previousLastWrite.HasValue)
                {
                    var preservedLastWriteUtc = previousLastWrite.Value.UtcDateTime <= currentLastWriteUtc
                        ? previousLastWrite.Value.UtcDateTime
                        : currentLastWriteUtc;
                    snapshot["last_write_utc"] = preservedLastWriteUtc.ToString("O");
                    snapshot["last_write_utc_source"] = "previous_stamp_matching_content";
                    snapshot["current_file_last_write_utc"] = currentLastWriteUtc.ToString("O");
                }
            }
            catch (Exception ex) when (ex is IOException or UnauthorizedAccessException)
            {
                snapshot["sha256_error"] = ex.GetType().Name;
            }
        }

        return snapshot;
    }

    private static JsonObject BuildUefnBridgeConfigStampStatus(JsonObject config)
    {
        var stampPath = ResolveUefnBridgeConfigStampPath(config);
        var status = new JsonObject
        {
            ["path"] = stampPath,
            ["exists"] = File.Exists(stampPath),
            ["status"] = "missing",
            ["files"] = new JsonArray()
        };

        JsonObject? stamp = null;
        if (File.Exists(stampPath))
        {
            try
            {
                stamp = JsonNode.Parse(File.ReadAllText(stampPath, Encoding.UTF8))?.AsObject();
                status["status"] = stamp is null ? "unreadable" : "matched";
                status["generated_utc"] = (string?)stamp?["generatedUtc"];
            }
            catch (Exception ex) when (ex is JsonException or IOException or UnauthorizedAccessException)
            {
                status["status"] = "unreadable";
                status["read_error"] = ex.GetType().Name;
            }
        }

        var stampedFiles = new Dictionary<string, JsonObject>(StringComparer.OrdinalIgnoreCase);
        if (stamp?["files"] is JsonArray stampFileArray)
        {
            foreach (var entry in stampFileArray.OfType<JsonObject>())
            {
                var role = (string?)entry["role"];
                if (!string.IsNullOrWhiteSpace(role) && !stampedFiles.ContainsKey(role))
                {
                    stampedFiles[role] = entry;
                }
            }
        }

        var missingStampEntryCount = 0;
        var missingCurrentFileCount = 0;
        var contentMismatchCount = 0;
        var stampMatchedContentCount = 0;
        var fallbackMtimeCount = 0;
        var files = (JsonArray)status["files"]!;
        foreach (var trackedFile in BuildUefnBridgeTrackedFiles(config))
        {
            var current = BuildUefnBridgeTrackedFileSnapshot(trackedFile);
            var currentExists = (bool?)current["exists"] == true;
            var currentSha256 = (string?)current["sha256"];
            var currentLastWrite = TryParseDateTimeOffset((string?)current["last_write_utc"]);
            stampedFiles.TryGetValue(trackedFile.Role, out var stamped);
            var stampEntryExists = stamped is not null;
            var stampedSha256 = (string?)stamped?["sha256"];
            var stampedLastWrite = TryParseDateTimeOffset((string?)stamped?["last_write_utc"]);
            var contentMatchesStamp = currentExists
                && !string.IsNullOrWhiteSpace(currentSha256)
                && !string.IsNullOrWhiteSpace(stampedSha256)
                && string.Equals(currentSha256, stampedSha256, StringComparison.OrdinalIgnoreCase);

            if (!stampEntryExists)
            {
                missingStampEntryCount++;
            }
            if (!currentExists)
            {
                missingCurrentFileCount++;
            }
            if (stampEntryExists && currentExists && !contentMatchesStamp)
            {
                contentMismatchCount++;
            }

            DateTimeOffset? effectiveLastWrite = currentLastWrite;
            var effectiveLastWriteSource = "current_file_mtime";
            if (contentMatchesStamp && stampedLastWrite.HasValue)
            {
                effectiveLastWrite = stampedLastWrite.Value;
                effectiveLastWriteSource = "stamp_matching_content";
                stampMatchedContentCount++;
            }
            else if (!currentExists)
            {
                effectiveLastWriteSource = "missing_file";
            }
            else
            {
                fallbackMtimeCount++;
            }

            current["stamp_entry_exists"] = stampEntryExists;
            current["stamp_sha256"] = stampedSha256;
            current["stamp_last_write_utc"] = stampedLastWrite?.ToString("O");
            current["stamp_last_write_utc_source"] = (string?)stamped?["last_write_utc_source"];
            current["stamp_current_file_last_write_utc"] = (string?)stamped?["current_file_last_write_utc"];
            current["content_matches_stamp"] = contentMatchesStamp;
            current["effective_last_write_source"] = effectiveLastWriteSource;
            if (effectiveLastWrite.HasValue)
            {
                current["effective_last_write_utc"] = effectiveLastWrite.Value.UtcDateTime.ToString("O");
            }
            files.Add(current);
        }

        var fileObjects = files.OfType<JsonObject>().ToArray();
        var transientUserConfigMissing = fileObjects.Any(file =>
            string.Equals((string?)file["role"], "user_remote_execution_config", StringComparison.OrdinalIgnoreCase)
            && (bool?)file["exists"] != true);
        var durableRemoteConfigsMatchStamp = fileObjects
            .Where(file =>
            {
                var role = (string?)file["role"];
                return string.Equals(role, "project_remote_execution_config", StringComparison.OrdinalIgnoreCase)
                    || string.Equals(role, "legacy_user_remote_execution_config", StringComparison.OrdinalIgnoreCase);
            })
            .All(file => (bool?)file["exists"] == true && (bool?)file["content_matches_stamp"] == true);
        var transientUserConfigMissingAllowed = missingStampEntryCount == 0
            && contentMismatchCount == 0
            && missingCurrentFileCount == 1
            && transientUserConfigMissing
            && durableRemoteConfigsMatchStamp;

        if (transientUserConfigMissingAllowed)
        {
            foreach (var file in fileObjects)
            {
                if (string.Equals((string?)file["role"], "user_remote_execution_config", StringComparison.OrdinalIgnoreCase)
                    && (bool?)file["exists"] != true)
                {
                    file["missing_allowed"] = true;
                    file["missing_allowed_reason"] = "uefn.transient_user_engine_config_removed";
                }
            }
        }

        if (File.Exists(stampPath) && stamp is not null)
        {
            status["status"] = missingStampEntryCount == 0 && contentMismatchCount == 0
                ? missingCurrentFileCount == 0
                    ? "matched"
                    : transientUserConfigMissingAllowed
                        ? "matched_with_transient_user_config_missing"
                        : "mismatched"
                : "mismatched";
        }
        status["missing_stamp_entry_count"] = missingStampEntryCount;
        status["missing_current_file_count"] = missingCurrentFileCount;
        status["missing_allowed_current_file_count"] = transientUserConfigMissingAllowed ? 1 : 0;
        status["content_mismatch_count"] = contentMismatchCount;
        status["stamp_matched_content_count"] = stampMatchedContentCount;
        status["fallback_current_mtime_count"] = fallbackMtimeCount;
        status["local_project_python_user_setting"] = BuildUefnLocalProjectPythonUserSettingStampStatus(
            config,
            stamp?["localProjectPythonUserSetting"] as JsonObject);
        return status;
    }

    private static bool ShouldIgnoreTransientUserRemoteConfigForRestartCutoff(IReadOnlyCollection<JsonObject> files)
    {
        var durableConfigsMatch = files
            .Where(file =>
            {
                var role = (string?)file["role"];
                return string.Equals(role, "project_remote_execution_config", StringComparison.OrdinalIgnoreCase)
                    || string.Equals(role, "legacy_user_remote_execution_config", StringComparison.OrdinalIgnoreCase);
            })
            .ToArray();
        return durableConfigsMatch.Length == 2
            && durableConfigsMatch.All(file =>
                (bool?)file["exists"] == true
                && (bool?)file["content_matches_stamp"] == true
                && TryParseDateTimeOffset((string?)file["effective_last_write_utc"]).HasValue);
    }

    private static DateTime? MaxEffectiveTrackedFileLastWriteUtc(
        JsonObject stampStatus,
        string boolPropertyName,
        bool ignoreTransientUserRemoteConfigWhenDurableConfigsMatch = false)
    {
        if (stampStatus["files"] is not JsonArray files)
        {
            return null;
        }

        var fileObjects = files.OfType<JsonObject>().ToArray();
        var ignoreTransientUserRemoteConfig = ignoreTransientUserRemoteConfigWhenDurableConfigsMatch
            && ShouldIgnoreTransientUserRemoteConfigForRestartCutoff(fileObjects);
        DateTime? latest = null;
        foreach (var file in fileObjects)
        {
            if ((bool?)file[boolPropertyName] != true)
            {
                continue;
            }
            if (ignoreTransientUserRemoteConfig
                && string.Equals((string?)file["role"], "user_remote_execution_config", StringComparison.OrdinalIgnoreCase))
            {
                file["ignored_for_restart_cutoff"] = true;
                file["ignored_for_restart_cutoff_reason"] = "durable_project_and_legacy_remote_configs_match";
                continue;
            }
            var parsed = TryParseDateTimeOffset((string?)file["effective_last_write_utc"]);
            if (!parsed.HasValue)
            {
                continue;
            }
            var value = parsed.Value.UtcDateTime;
            if (!latest.HasValue || value > latest.Value)
            {
                latest = value;
            }
        }
        return latest;
    }

    private static bool? ReadUefnProjectPythonEnabled(JsonObject config)
    {
        var uefnProjectPath = (string?)config["uefnProject"];
        if (string.IsNullOrWhiteSpace(uefnProjectPath) || !File.Exists(uefnProjectPath))
        {
            return null;
        }

        try
        {
            var project = JsonNode.Parse(File.ReadAllText(uefnProjectPath))?.AsObject();
            var dataSets = project?["dataSets"] as JsonObject;
            var experimental = dataSets?["experimental"] as JsonObject;
            var pythonExperimental = experimental?["pythonExperimental"] as JsonObject;
            if (pythonExperimental is null && project?["pythonExperimental"] is JsonObject topLevelPythonExperimental)
            {
                pythonExperimental = topLevelPythonExperimental;
            }
            return (bool?)pythonExperimental?["bEnablePythonForProject"];
        }
        catch
        {
            return null;
        }
    }

    private static JsonObject BuildUefnLocalProjectPythonUserSettingStampSnapshot(JsonObject config, JsonObject? previousStamp = null)
    {
        var diagnostics = BuildUefnLocalProjectPythonUserSettingDiagnostics(config);
        var settingsPath = (string?)diagnostics["settings_path"] ?? ResolveUefnEditorPerProjectUserSettingsPath();
        var projectId = ((string?)diagnostics["project_id"] ?? "").Trim();
        var enabled = (bool?)diagnostics["enabled"];
        var snapshot = new JsonObject
        {
            ["role"] = "local_project_python_user_setting",
            ["path"] = settingsPath,
            ["section"] = UefnValkyrieEditorConfigSection,
            ["key"] = UefnValkyrieLocalPythonPerProjectKey,
            ["project_id"] = projectId,
            ["sha256_scope"] = "normalized_project_entry",
            ["exists"] = File.Exists(settingsPath),
            ["section_found"] = (bool?)diagnostics["section_found"] == true,
            ["entry_found"] = (bool?)diagnostics["entry_found"] == true,
            ["enabled"] = enabled,
            ["raw_line"] = (string?)diagnostics["raw_line"] ?? "",
            ["requires_local_project_python_reload"] = true
        };

        if ((bool?)snapshot["exists"] != true)
        {
            return snapshot;
        }

        var currentLastWriteUtc = File.GetLastWriteTimeUtc(settingsPath);
        snapshot["last_write_utc"] = currentLastWriteUtc.ToString("O");
        snapshot["last_write_utc_source"] = "current_file_mtime";

        if (string.IsNullOrWhiteSpace(projectId) || !enabled.HasValue)
        {
            return snapshot;
        }

        var normalizedEntry = BuildUefnLocalProjectPythonUserSettingSignature(projectId, enabled.Value);
        snapshot["normalized_entry"] = normalizedEntry;
        snapshot["sha256"] = Sha256Text(normalizedEntry);

        var previousSha256 = (string?)previousStamp?["sha256"];
        var previousLastWrite = TryParseDateTimeOffset((string?)previousStamp?["last_write_utc"]);
        if (!string.IsNullOrWhiteSpace(previousSha256)
            && string.Equals((string?)snapshot["sha256"], previousSha256, StringComparison.OrdinalIgnoreCase)
            && previousLastWrite.HasValue)
        {
            var preservedLastWriteUtc = previousLastWrite.Value.UtcDateTime <= currentLastWriteUtc
                ? previousLastWrite.Value.UtcDateTime
                : currentLastWriteUtc;
            snapshot["last_write_utc"] = preservedLastWriteUtc.ToString("O");
            snapshot["last_write_utc_source"] = "previous_stamp_matching_normalized_entry";
            snapshot["current_file_last_write_utc"] = currentLastWriteUtc.ToString("O");
        }

        return snapshot;
    }

    private static JsonObject BuildUefnLocalProjectPythonUserSettingStampStatus(JsonObject config, JsonObject? stamped)
    {
        var current = BuildUefnLocalProjectPythonUserSettingStampSnapshot(config);
        var currentExists = (bool?)current["exists"] == true;
        var currentSha256 = (string?)current["sha256"];
        var currentLastWrite = TryParseDateTimeOffset((string?)current["last_write_utc"]);
        var stampEntryExists = stamped is not null;
        var stampedSha256 = (string?)stamped?["sha256"];
        var stampedLastWrite = TryParseDateTimeOffset((string?)stamped?["last_write_utc"]);
        var contentMatchesStamp = currentExists
            && !string.IsNullOrWhiteSpace(currentSha256)
            && !string.IsNullOrWhiteSpace(stampedSha256)
            && string.Equals(currentSha256, stampedSha256, StringComparison.OrdinalIgnoreCase);

        DateTimeOffset? effectiveLastWrite = currentLastWrite;
        var effectiveLastWriteSource = currentExists ? "current_file_mtime" : "missing_file";
        if (contentMatchesStamp && stampedLastWrite.HasValue)
        {
            effectiveLastWrite = stampedLastWrite.Value;
            effectiveLastWriteSource = "stamp_matching_normalized_entry";
        }

        current["stamp_entry_exists"] = stampEntryExists;
        current["stamp_sha256"] = stampedSha256;
        current["stamp_last_write_utc"] = stampedLastWrite?.ToString("O");
        current["stamp_last_write_utc_source"] = (string?)stamped?["last_write_utc_source"];
        current["stamp_current_file_last_write_utc"] = (string?)stamped?["current_file_last_write_utc"];
        current["content_matches_stamp"] = contentMatchesStamp;
        current["effective_last_write_source"] = effectiveLastWriteSource;
        if (effectiveLastWrite.HasValue)
        {
            current["effective_last_write_utc"] = effectiveLastWrite.Value.UtcDateTime.ToString("O");
        }

        var sameContentRewriteObserved = contentMatchesStamp
            && currentLastWrite.HasValue
            && effectiveLastWrite.HasValue
            && currentLastWrite.Value.UtcDateTime > effectiveLastWrite.Value.UtcDateTime;
        current["same_content_rewrite_observed"] = sameContentRewriteObserved;
        current["rewrite_ignored_for_restart_cutoff"] = sameContentRewriteObserved;
        current["restart_cutoff_policy"] = "local_project_python_setting_uses_stamp_matching_normalized_entry_when_content_matches";
        current["status"] = !stampEntryExists
            ? "missing_stamp_entry"
            : contentMatchesStamp
                ? "matched"
                : currentExists
                    ? "mismatched"
                    : "current_setting_missing";
        return current;
    }

    private static string BuildUefnLocalProjectPythonUserSettingSignature(string projectId, bool enabled)
        => string.Join(
            "\n",
            "uefn-local-project-python-user-setting/v1",
            $"section={UefnValkyrieEditorConfigSection}",
            $"key={UefnValkyrieLocalPythonPerProjectKey}",
            $"project_id={projectId.Trim().ToLowerInvariant()}",
            $"enabled={(enabled ? "true" : "false")}");

    private static JsonObject BuildUefnLocalEditorPythonModeDiagnostics()
    {
        var settingsPath = ResolveUefnEditorPerProjectUserSettingsPath();
        var result = new JsonObject
        {
            ["settings_path"] = settingsPath,
            ["settings_exists"] = File.Exists(settingsPath),
            ["purpose"] = "surface UEFN local editor Python-related gates without mutating restrictive-mode or user override values"
        };

        if (!File.Exists(settingsPath))
        {
            result["status"] = "settings_missing";
            return result;
        }

        var lines = File.ReadAllLines(settingsPath, Encoding.UTF8);
        result["status"] = "checked";
        var valkyrieEditorConfig = BuildIniSectionValueDiagnostics(
            lines,
            UefnValkyrieEditorConfigSection,
            ["bValkyrieMode", "bValkyrieRestrictiveMode", "bSaveValkyrieRestrictiveMode", UefnValkyrieLocalPythonPerProjectKey]);
        var pythonScriptPluginUserSettings = BuildIniSectionValueDiagnostics(
            lines,
            UefnPythonScriptPluginUserSettingsSection,
            ["EnablePythonOverride"]);
        result["valkyrie_editor_config"] = valkyrieEditorConfig;
        result["python_script_plugin_user_settings"] = pythonScriptPluginUserSettings;

        var valkyrieValues = valkyrieEditorConfig["values"] as JsonObject;
        var pythonValues = pythonScriptPluginUserSettings["values"] as JsonObject;
        var valkyrieMode = ParseNullableIniBool((string?)valkyrieValues?["bValkyrieMode"]);
        var valkyrieRestrictiveMode = ParseNullableIniBool((string?)valkyrieValues?["bValkyrieRestrictiveMode"]);
        var saveValkyrieRestrictiveMode = ParseNullableIniBool((string?)valkyrieValues?["bSaveValkyrieRestrictiveMode"]);
        var enablePythonOverride = ((string?)pythonValues?["EnablePythonOverride"] ?? "").Trim();
        result["bValkyrieMode"] = valkyrieMode;
        result["bValkyrieRestrictiveMode"] = valkyrieRestrictiveMode;
        result["bSaveValkyrieRestrictiveMode"] = saveValkyrieRestrictiveMode;
        result["enablePythonOverride"] = enablePythonOverride;
        result["restrictive_mode_assessment"] = BuildUefnValkyrieRestrictiveModeAssessment(valkyrieRestrictiveMode);
        result["recentRestrictiveModeExperiment"] = BuildRecentUefnRestrictiveModeExperimentAssessment(valkyrieRestrictiveMode, settingsPath);
        return result;
    }

    private static bool? ParseNullableIniBool(string? value)
    {
        if (string.IsNullOrWhiteSpace(value))
        {
            return null;
        }

        var normalized = value.Trim();
        if (string.Equals(normalized, "true", StringComparison.OrdinalIgnoreCase)
            || string.Equals(normalized, "1", StringComparison.OrdinalIgnoreCase))
        {
            return true;
        }
        if (string.Equals(normalized, "false", StringComparison.OrdinalIgnoreCase)
            || string.Equals(normalized, "0", StringComparison.OrdinalIgnoreCase))
        {
            return false;
        }
        return null;
    }

    private static JsonObject BuildUefnValkyrieRestrictiveModeAssessment(bool? valkyrieRestrictiveMode)
    {
        if (valkyrieRestrictiveMode == true)
        {
            return new JsonObject
            {
                ["status"] = "restrictive_mode_enabled_not_mutated",
                ["can_prove_python_blocker"] = false,
                ["message"] = "UEFN local editor settings have bValkyrieRestrictiveMode=True. Current evidence treats this as a relevant remaining gate for Python activation diagnostics, but does not mutate it or claim it alone proves the interpreter-initialization blocker."
            };
        }

        if (valkyrieRestrictiveMode == false)
        {
            return new JsonObject
            {
                ["status"] = "restrictive_mode_disabled",
                ["can_prove_python_blocker"] = false,
                ["message"] = "UEFN local editor settings have bValkyrieRestrictiveMode=False, so the current Python activation failure should not be attributed to that local restrictive-mode flag."
            };
        }

        return new JsonObject
        {
            ["status"] = "restrictive_mode_unknown",
            ["can_prove_python_blocker"] = false,
            ["message"] = "UEFN local editor restrictive-mode setting could not be parsed; keep package-load verification failed closed until runtime evidence proves Python initialized."
        };
    }

    private static JsonObject BuildRecentUefnRestrictiveModeExperimentAssessment(bool? currentRestrictiveMode, string settingsPath)
    {
        var reportsDir = Path.Combine(StateRoot(), "reports");
        var result = new JsonObject
        {
            ["status"] = "none_found",
            ["can_prove_python_blocker"] = false,
            ["settings_change_can_prove_python_initialization"] = false
        };

        if (!Directory.Exists(reportsDir))
        {
            return result;
        }

        foreach (var reportFile in Directory.EnumerateFiles(reportsDir, "UefnPythonMode-*.json")
                     .Select(path => new FileInfo(path))
                     .OrderByDescending(info => info.LastWriteTimeUtc)
                     .Take(200))
        {
            var report = TryLoadJsonObject(reportFile.FullName);
            if (report is null)
            {
                continue;
            }

            if (!string.Equals((string?)report["mode"], "uefn_python_mode", StringComparison.OrdinalIgnoreCase))
            {
                continue;
            }

            var status = ((string?)report["status"] ?? "").Trim();
            if (!string.Equals(status, "changed_reopen_required", StringComparison.OrdinalIgnoreCase)
                || ReadJsonBool(report["changed"]) != true)
            {
                continue;
            }

            var requestedChanges = report["requestedChanges"] as JsonObject;
            if (requestedChanges is null || !requestedChanges.ContainsKey(UefnValkyrieRestrictiveModeKey))
            {
                continue;
            }

            var requestedRestrictiveMode = ReadJsonBool(requestedChanges[UefnValkyrieRestrictiveModeKey]);
            if (requestedRestrictiveMode is null)
            {
                continue;
            }
            var requestedSaveRestrictiveMode = requestedChanges.ContainsKey(UefnValkyrieSaveRestrictiveModeKey)
                ? ReadJsonBool(requestedChanges[UefnValkyrieSaveRestrictiveModeKey])
                : null;

            var afterExperiment = report["after"] as JsonObject;
            var afterExperimentValue = ReadJsonBool(afterExperiment?[UefnValkyrieRestrictiveModeKey]);
            var afterSaveRestrictiveModeValue = ReadJsonBool(afterExperiment?[UefnValkyrieSaveRestrictiveModeKey]);
            var reportSettingsPath = (string?)report["settingsPath"] ?? "";
            var settingsPathMatches = string.IsNullOrWhiteSpace(reportSettingsPath)
                || PathsEqual(reportSettingsPath, settingsPath);

            if (requestedRestrictiveMode == true)
            {
                return new JsonObject
                {
                    ["status"] = "latest_successful_request_was_true",
                    ["can_prove_python_blocker"] = false,
                    ["settings_change_can_prove_python_initialization"] = false,
                    ["reportPath"] = reportFile.FullName,
                    ["reportCreatedUtc"] = (string?)report["createdUtc"],
                    ["requestedValue"] = requestedRestrictiveMode,
                    ["requestedSaveRestrictiveModeValue"] = requestedSaveRestrictiveMode,
                    ["afterExperimentValue"] = afterExperimentValue,
                    ["afterSaveRestrictiveModeValue"] = afterSaveRestrictiveModeValue,
                    ["currentValue"] = currentRestrictiveMode,
                    ["settingsPathMatchesCurrent"] = settingsPathMatches,
                    ["saveRestrictiveModeVariantTested"] = requestedSaveRestrictiveMode is not null,
                    ["untestedDurableRestrictiveModeVariant"] = false,
                    ["message"] = "The latest successful restrictive-mode mutation requested True, so no earlier False experiment is used to diagnose current state."
                };
            }

            var assessmentStatus = currentRestrictiveMode switch
            {
                true => "requested_false_reverted_to_true_after_reopen",
                false => "requested_false_still_current",
                _ => "requested_false_current_unknown"
            };

            return new JsonObject
            {
                ["status"] = assessmentStatus,
                ["can_prove_python_blocker"] = false,
                ["settings_change_can_prove_python_initialization"] = false,
                ["reportPath"] = reportFile.FullName,
                ["reportCreatedUtc"] = (string?)report["createdUtc"],
                ["requestedValue"] = requestedRestrictiveMode,
                ["requestedSaveRestrictiveModeValue"] = requestedSaveRestrictiveMode,
                ["afterExperimentValue"] = afterExperimentValue,
                ["afterSaveRestrictiveModeValue"] = afterSaveRestrictiveModeValue,
                ["currentValue"] = currentRestrictiveMode,
                ["settingsPathMatchesCurrent"] = settingsPathMatches,
                ["saveRestrictiveModeVariantTested"] = requestedSaveRestrictiveMode is not null,
                ["untestedDurableRestrictiveModeVariant"] = currentRestrictiveMode == true && requestedSaveRestrictiveMode != true,
                ["nextSafeExperimentIfUefnClosed"] = "uefn-python-mode --set-restrictive-mode false --set-save-restrictive-mode true, then reopen the configured UEFN project and require uefn-readiness/verify-uefn bridge evidence before any package-load pass claim",
                ["message"] = currentRestrictiveMode == true
                    ? requestedSaveRestrictiveMode == true
                        ? "The latest successful restrictive-mode mutation requested bValkyrieRestrictiveMode=False with bSaveValkyrieRestrictiveMode=True, but current settings read True. UEFN appears to restore the flag during or after startup in this install."
                        : "The latest successful restrictive-mode mutation set bValkyrieRestrictiveMode=False, but did not request bSaveValkyrieRestrictiveMode=True, and current settings read True. The durable-save variant remains an unproven diagnostic only."
                    : "The latest successful restrictive-mode mutation requested bValkyrieRestrictiveMode=False. Runtime package-load verification still requires separate UEFN interpreter or bridge evidence."
            };
        }

        return result;
    }

    private static bool? ReadJsonBool(JsonNode? node)
    {
        if (node is null)
        {
            return null;
        }

        if (node is JsonValue value)
        {
            if (value.TryGetValue<bool>(out var boolValue))
            {
                return boolValue;
            }
            if (value.TryGetValue<string>(out var stringValue))
            {
                return ParseNullableIniBool(stringValue);
            }
        }

        return null;
    }

    private static bool PathsEqual(string first, string second)
    {
        try
        {
            return string.Equals(Path.GetFullPath(first), Path.GetFullPath(second), StringComparison.OrdinalIgnoreCase);
        }
        catch
        {
            return string.Equals(first, second, StringComparison.OrdinalIgnoreCase);
        }
    }

    private static JsonObject BuildIniSectionValueDiagnostics(IReadOnlyList<string> lines, string section, IReadOnlyList<string> keys)
    {
        var sectionIndex = FindIniSectionIndex(lines, section);
        var result = new JsonObject
        {
            ["section"] = section,
            ["section_found"] = sectionIndex >= 0,
            ["values"] = new JsonObject()
        };

        var values = (JsonObject)result["values"]!;
        foreach (var key in keys)
        {
            var entry = sectionIndex >= 0
                ? FindIniScalarValue(lines, sectionIndex, key)
                : (-1, null);
            values[key] = entry.Value;
            values[$"{key}_line_number"] = entry.LineIndex >= 0 ? entry.LineIndex + 1 : null;
        }
        return result;
    }

    private static string ResolveUefnEditorPerProjectUserSettingsPath()
    {
        var localAppData = Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData);
        if (string.IsNullOrWhiteSpace(localAppData))
        {
            throw new InvalidOperationException("LOCALAPPDATA is unavailable; cannot resolve UEFN editor per-project user settings.");
        }
        return Path.Combine(localAppData, "UnrealEditorFortnite", "Saved", "Config", "WindowsEditor", "EditorPerProjectUserSettings.ini");
    }

    private static string? ReadUefnProjectId(JsonObject config)
    {
        var uefnProjectPath = (string?)config["uefnProject"];
        if (string.IsNullOrWhiteSpace(uefnProjectPath) || !File.Exists(uefnProjectPath))
        {
            return null;
        }

        try
        {
            var project = JsonNode.Parse(File.ReadAllText(uefnProjectPath))?.AsObject();
            var bindings = project?["bindings"] as JsonObject;
            return ((string?)bindings?["projectId"])?.Trim();
        }
        catch
        {
            return null;
        }
    }

    private static JsonObject BuildUefnLocalProjectPythonUserSettingDiagnostics(JsonObject config)
    {
        var settingsPath = ResolveUefnEditorPerProjectUserSettingsPath();
        var projectId = ReadUefnProjectId(config) ?? "";
        var result = new JsonObject
        {
            ["purpose"] = "detect UEFN's Valkyrie per-project local Python toggle, which can block interpreter startup even when the stock Python plugin logs settings-level enablement",
            ["settings_path"] = settingsPath,
            ["settings_exists"] = File.Exists(settingsPath),
            ["section"] = UefnValkyrieEditorConfigSection,
            ["key"] = UefnValkyrieLocalPythonPerProjectKey,
            ["project_id"] = projectId,
            ["expected_value"] = true,
            ["evidence_source"] = "UEFN packaged ValkyrieEditor strings expose EnablePythonLocallyPerProject, Enable Python Locally, and the notification text 'Python Editor Scripting is enabled for the project, enable it locally?'"
        };

        if (string.IsNullOrWhiteSpace(projectId))
        {
            result["status"] = "project_id_unresolved";
            result["enabled"] = null;
            result["issue"] = "The target .uefnproject bindings.projectId could not be read, so the local per-project Python toggle cannot be evaluated.";
            return result;
        }

        if (!File.Exists(settingsPath))
        {
            result["status"] = "settings_missing";
            result["enabled"] = null;
            result["issue"] = "UEFN EditorPerProjectUserSettings.ini does not exist yet; open UEFN once or run bridge preparation to write the local Python permission entry.";
            return result;
        }

        var lines = File.ReadAllLines(settingsPath, Encoding.UTF8);
        var sectionIndex = FindIniSectionIndex(lines, UefnValkyrieEditorConfigSection);
        result["section_found"] = sectionIndex >= 0;
        if (sectionIndex < 0)
        {
            result["status"] = "section_missing";
            result["enabled"] = null;
            result["issue"] = "UEFN's ValkyrieEditorConfig section is missing from EditorPerProjectUserSettings.ini.";
            return result;
        }

        var entry = FindUefnLocalProjectPythonEntry(lines, sectionIndex, projectId);
        result["entry_found"] = entry.LineIndex >= 0;
        result["raw_line"] = entry.RawLine ?? "";
        result["line_number"] = entry.LineIndex >= 0 ? entry.LineIndex + 1 : null;
        result["enabled"] = entry.Enabled;
        result["status"] = entry.Enabled switch
        {
            true => "passed",
            false => "local_project_python_disabled",
            _ => "entry_missing"
        };
        result["issue"] = entry.Enabled switch
        {
            true => "",
            false => "UEFN project Python is enabled in the .uefnproject, but this local editor profile has Python disabled for the same project id. The live editor can log stock Python settings as enabled while Valkyrie never starts a usable interpreter for this project.",
            _ => "No local EnablePythonLocallyPerProject entry exists for the target UEFN project id."
        };
        result["next_action"] = entry.Enabled == true
            ? ""
            : "Set EnablePythonLocallyPerProject for this project id to True, then restart/reopen the UEFN project before expecting startup scripts or remote execution to initialize.";
        return result;
    }

    private static JsonObject EnsureUefnLocalProjectPythonUserSetting(JsonObject config)
    {
        var settingsPath = ResolveUefnEditorPerProjectUserSettingsPath();
        var before = BuildUefnLocalProjectPythonUserSettingDiagnostics(config);
        var projectId = (string?)before["project_id"] ?? "";
        var changed = false;

        if (!string.IsNullOrWhiteSpace(projectId))
        {
            var settingsDir = Path.GetDirectoryName(settingsPath) ?? "";
            if (!string.IsNullOrWhiteSpace(settingsDir))
            {
                Directory.CreateDirectory(settingsDir);
            }

            var lines = File.Exists(settingsPath)
                ? File.ReadAllLines(settingsPath, Encoding.UTF8).ToList()
                : [];
            var sectionIndex = FindIniSectionIndex(lines, UefnValkyrieEditorConfigSection);
            if (sectionIndex < 0)
            {
                if (lines.Count > 0 && !string.IsNullOrWhiteSpace(lines[^1]))
                {
                    lines.Add("");
                }
                lines.Add(UefnValkyrieEditorConfigSection);
                lines.Add(BuildUefnLocalProjectPythonEntryLine(projectId, enabled: true));
                changed = true;
            }
            else
            {
                var entry = FindUefnLocalProjectPythonEntry(lines, sectionIndex, projectId);
                if (entry.LineIndex >= 0)
                {
                    var updated = SetUefnLocalProjectPythonEntryEnabled(lines[entry.LineIndex], projectId, enabled: true);
                    if (!string.Equals(lines[entry.LineIndex], updated, StringComparison.Ordinal))
                    {
                        lines[entry.LineIndex] = updated;
                        changed = true;
                    }
                }
                else
                {
                    lines.Insert(sectionIndex + 1, BuildUefnLocalProjectPythonEntryLine(projectId, enabled: true));
                    changed = true;
                }
            }

            if (changed)
            {
                WriteAllLinesIfChanged(settingsPath, lines);
            }
        }

        var after = BuildUefnLocalProjectPythonUserSettingDiagnostics(config);
        return new JsonObject
        {
            ["changed"] = changed,
            ["before"] = before,
            ["after"] = after
        };
    }

    private static int FindIniSectionIndex(IReadOnlyList<string> lines, string section)
        => Enumerable.Range(0, lines.Count)
            .FirstOrDefault(index => string.Equals(lines[index].Trim(), section, StringComparison.OrdinalIgnoreCase), -1);

    private static (int LineIndex, bool? Enabled, string? RawLine) FindUefnLocalProjectPythonEntry(IReadOnlyList<string> lines, int sectionIndex, string projectId)
    {
        var endIndex = sectionIndex + 1;
        while (endIndex < lines.Count && !IsIniSectionHeader(lines[endIndex]))
        {
            endIndex++;
        }

        for (var index = sectionIndex + 1; index < endIndex; index++)
        {
            var line = lines[index].Trim();
            if (!string.Equals(GetIniKey(line), UefnValkyrieLocalPythonPerProjectKey, StringComparison.OrdinalIgnoreCase))
            {
                continue;
            }
            if (!line.Contains(projectId, StringComparison.OrdinalIgnoreCase))
            {
                continue;
            }

            var match = Regex.Match(
                line,
                "\\(\\(\\s*\"" + Regex.Escape(projectId) + "\"\\s*,\\s*(?<value>True|False)\\s*\\)\\)",
                RegexOptions.IgnoreCase | RegexOptions.CultureInvariant);
            var enabled = match.Success
                ? string.Equals(match.Groups["value"].Value, "True", StringComparison.OrdinalIgnoreCase)
                : (bool?)null;
            return (index, enabled, lines[index]);
        }

        return (-1, null, null);
    }

    private static (int LineIndex, string? Value) FindIniScalarValue(IReadOnlyList<string> lines, int sectionIndex, string key)
    {
        var endIndex = sectionIndex + 1;
        while (endIndex < lines.Count && !IsIniSectionHeader(lines[endIndex]))
        {
            endIndex++;
        }

        for (var index = sectionIndex + 1; index < endIndex; index++)
        {
            var line = lines[index].Trim();
            if (!string.Equals(GetIniKey(line), key, StringComparison.OrdinalIgnoreCase))
            {
                continue;
            }

            var equalsIndex = line.IndexOf('=');
            return equalsIndex >= 0
                ? (index, line[(equalsIndex + 1)..].Trim())
                : (index, "");
        }

        return (-1, null);
    }

    private static bool SetIniScalarValue(List<string> lines, string section, string key, string value)
    {
        var sectionIndex = FindIniSectionIndex(lines, section);
        if (sectionIndex < 0)
        {
            if (lines.Count > 0 && !string.IsNullOrWhiteSpace(lines[^1]))
            {
                lines.Add("");
            }
            lines.Add(section);
            lines.Add($"{key}={value}");
            return true;
        }

        var entry = FindIniScalarValue(lines, sectionIndex, key);
        if (entry.LineIndex >= 0)
        {
            var updated = $"{key}={value}";
            if (string.Equals(lines[entry.LineIndex].Trim(), updated, StringComparison.OrdinalIgnoreCase))
            {
                return false;
            }
            lines[entry.LineIndex] = updated;
            return true;
        }

        var insertIndex = sectionIndex + 1;
        while (insertIndex < lines.Count && !IsIniSectionHeader(lines[insertIndex]))
        {
            insertIndex++;
        }
        lines.Insert(insertIndex, $"{key}={value}");
        return true;
    }

    private static string ResolveUefnPythonModeRestoreSource(string restoreOption)
    {
        var candidate = Path.GetFullPath(restoreOption);
        if (Directory.Exists(candidate))
        {
            return Path.Combine(candidate, "EditorPerProjectUserSettings.ini");
        }

        if (File.Exists(candidate)
            && string.Equals(Path.GetExtension(candidate), ".json", StringComparison.OrdinalIgnoreCase))
        {
            var report = TryLoadJsonObject(candidate);
            var backupPath = ((string?)report?["backupPath"] ?? "").Trim();
            if (!string.IsNullOrWhiteSpace(backupPath))
            {
                return Path.GetFullPath(backupPath);
            }
        }

        return candidate;
    }

    private static string BuildUefnLocalProjectPythonEntryLine(string projectId, bool enabled)
        => $"{UefnValkyrieLocalPythonPerProjectKey}=((\"{projectId}\", {(enabled ? "True" : "False")}))";

    private static string SetUefnLocalProjectPythonEntryEnabled(string line, string projectId, bool enabled)
    {
        var value = enabled ? "True" : "False";
        var pattern = "\\(\\(\\s*\"" + Regex.Escape(projectId) + "\"\\s*,\\s*(True|False)\\s*\\)\\)";
        var replacement = $"((\"{projectId}\", {value}))";
        var updated = Regex.Replace(line, pattern, replacement, RegexOptions.IgnoreCase | RegexOptions.CultureInvariant);
        return string.Equals(updated, line, StringComparison.Ordinal)
            ? BuildUefnLocalProjectPythonEntryLine(projectId, enabled)
            : updated;
    }

    private static JsonObject BuildUefnVerificationHostRuntimeDiagnostics(JsonObject config, string uefnExe)
    {
        var remoteConfigPath = ResolveUefnPythonRemoteExecutionConfigPath(config);
        var userRemoteConfigPath = ResolveUefnPythonUserConfigPath();
        var legacyUserRemoteConfigPath = ResolveUefnPythonLegacyUserConfigPath();
        var contentPath = (string?)config["uefnContentPath"] ?? "";
        var startupBridgePath = string.IsNullOrWhiteSpace(contentPath)
            ? ""
            : Path.Combine(contentPath, "Python", "codex_uefn_verify_bridge.py");
        var startupScriptPath = string.IsNullOrWhiteSpace(contentPath)
            ? ""
            : Path.Combine(contentPath, "Python", "codex_uefn_verify_startup.py");
        var startupInitPath = string.IsNullOrWhiteSpace(contentPath)
            ? ""
            : Path.Combine(contentPath, "Python", "init_unreal.py");
        var startupStatusPath = string.IsNullOrWhiteSpace(contentPath)
            ? ""
            : Path.Combine(contentPath, "Python", "codex_uefn_verify_bridge_status.json");
        var pythonActivationProbeScriptPath = BuildUefnPythonActivationProbeScriptPath(config);
        var pythonActivationProbeStatusPath = BuildUefnPythonActivationProbeStatusPath(config);

        var remoteConfigLastWriteUtc = File.Exists(remoteConfigPath)
            ? File.GetLastWriteTimeUtc(remoteConfigPath)
            : (DateTime?)null;
        var startupBridgeLastWriteUtc = File.Exists(startupBridgePath)
            ? File.GetLastWriteTimeUtc(startupBridgePath)
            : (DateTime?)null;
        var startupScriptLastWriteUtc = File.Exists(startupScriptPath)
            ? File.GetLastWriteTimeUtc(startupScriptPath)
            : (DateTime?)null;
        var startupInitLastWriteUtc = File.Exists(startupInitPath)
            ? File.GetLastWriteTimeUtc(startupInitPath)
            : (DateTime?)null;
        var userRemoteConfigLastWriteUtc = File.Exists(userRemoteConfigPath)
            ? File.GetLastWriteTimeUtc(userRemoteConfigPath)
            : (DateTime?)null;
        var legacyUserRemoteConfigLastWriteUtc = File.Exists(legacyUserRemoteConfigPath)
            ? File.GetLastWriteTimeUtc(legacyUserRemoteConfigPath)
            : (DateTime?)null;
        var bridgeConfigStamp = BuildUefnBridgeConfigStampStatus(config);
        var effectiveRemoteConfigUtc = MaxEffectiveTrackedFileLastWriteUtc(
            bridgeConfigStamp,
            "is_remote_config",
            ignoreTransientUserRemoteConfigWhenDurableConfigsMatch: true);
        var effectiveStartupReloadCutoffUtc = MaxEffectiveTrackedFileLastWriteUtc(
            bridgeConfigStamp,
            "requires_startup_reload",
            ignoreTransientUserRemoteConfigWhenDurableConfigsMatch: true);
        var transientUserRemoteConfigIgnoredForRestartCutoff = bridgeConfigStamp["files"] is JsonArray stampFiles
            && stampFiles.OfType<JsonObject>().Any(file =>
                string.Equals((string?)file["role"], "user_remote_execution_config", StringComparison.OrdinalIgnoreCase)
                && (bool?)file["ignored_for_restart_cutoff"] == true);
        var fallbackRemoteConfigLastWriteUtc = new[] { remoteConfigLastWriteUtc, userRemoteConfigLastWriteUtc, legacyUserRemoteConfigLastWriteUtc }
            .Where(value => value.HasValue)
            .Select(value => value!.Value)
            .DefaultIfEmpty()
            .Max();
        if (!effectiveRemoteConfigUtc.HasValue && fallbackRemoteConfigLastWriteUtc != default)
        {
            effectiveRemoteConfigUtc = fallbackRemoteConfigLastWriteUtc;
        }
        var fallbackStartupReloadCutoffUtc = new[] { remoteConfigLastWriteUtc, userRemoteConfigLastWriteUtc, legacyUserRemoteConfigLastWriteUtc, startupBridgeLastWriteUtc, startupScriptLastWriteUtc, startupInitLastWriteUtc }
            .Where(value => value.HasValue)
            .Select(value => value!.Value)
            .DefaultIfEmpty()
            .Max();
        if (!effectiveStartupReloadCutoffUtc.HasValue && fallbackStartupReloadCutoffUtc != default)
        {
            effectiveStartupReloadCutoffUtc = fallbackStartupReloadCutoffUtc;
        }
        var runningProcesses = BuildRunningProcessDiagnosticsByExecutableName(uefnExe, effectiveRemoteConfigUtc, effectiveStartupReloadCutoffUtc);
        var pythonRemoteExecutionSocket = BuildUefnPythonRemoteExecutionSocketDiagnostics(runningProcesses);
        var pythonRemoteExecutionSocketBound = (bool?)pythonRemoteExecutionSocket["bound_by_configured_uefn_process"] == true;
        var localProjectPythonSetting = BuildUefnLocalProjectPythonUserSettingDiagnostics(config);
        var localEditorPythonMode = BuildUefnLocalEditorPythonModeDiagnostics();
        var localProjectPythonSettingStamp = bridgeConfigStamp["local_project_python_user_setting"] as JsonObject
            ?? BuildUefnLocalProjectPythonUserSettingStampStatus(config, null);
        var localProjectPythonSettingPath = (string?)localProjectPythonSetting["settings_path"] ?? "";
        var localProjectPythonSettingRawLastWriteUtc = !string.IsNullOrWhiteSpace(localProjectPythonSettingPath) && File.Exists(localProjectPythonSettingPath)
            ? File.GetLastWriteTimeUtc(localProjectPythonSettingPath)
            : (DateTime?)null;
        var localProjectPythonSettingStampEffectiveLastWrite = TryParseDateTimeOffset((string?)localProjectPythonSettingStamp["effective_last_write_utc"]);
        var localProjectPythonSettingEffectiveLastWriteUtc = localProjectPythonSettingStampEffectiveLastWrite?.UtcDateTime
            ?? localProjectPythonSettingRawLastWriteUtc;
        var localProjectPythonSettingEffectiveLastWriteSource = localProjectPythonSettingStampEffectiveLastWrite.HasValue
            ? (string?)localProjectPythonSettingStamp["effective_last_write_source"] ?? "stamp_effective_mtime"
            : localProjectPythonSettingRawLastWriteUtc.HasValue
                ? "current_file_mtime"
                : "missing_file";
        var bridgeConfigReloadRequired = runningProcesses
            .OfType<JsonObject>()
            .Any(process => (bool?)process["started_before_latest_uefn_python_bridge_config"] == true);
        var runningProcessesStartedBeforeLocalProjectPythonSetting = 0;
        if (localProjectPythonSettingEffectiveLastWriteUtc.HasValue)
        {
            foreach (var process in runningProcesses.OfType<JsonObject>())
            {
                var startedBeforeLocalSetting = false;
                var processStart = TryParseDateTimeOffset((string?)process["start_time_utc"]);
                if (processStart.HasValue)
                {
                    startedBeforeLocalSetting = processStart.Value.UtcDateTime < localProjectPythonSettingEffectiveLastWriteUtc.Value;
                    if (startedBeforeLocalSetting)
                    {
                        runningProcessesStartedBeforeLocalProjectPythonSetting++;
                    }
                }

                process["started_before_local_project_python_user_setting"] = startedBeforeLocalSetting;
                process["local_project_python_user_setting_effective_last_write_utc"] = localProjectPythonSettingEffectiveLastWriteUtc.Value.ToString("O");
                process["local_project_python_user_setting_effective_last_write_source"] = localProjectPythonSettingEffectiveLastWriteSource;
            }
        }
        var runningProcessesWithMessaging = runningProcesses
            .OfType<JsonObject>()
            .Count(process => (bool?)process["messaging_arg_present"] == true);
        var runningProcessesWithEnablePythonArg = runningProcesses
            .OfType<JsonObject>()
            .Count(process => (bool?)process["enable_python_arg_present"] == true);
        var runningProcessesWithForceEnablePythonArg = runningProcesses
            .OfType<JsonObject>()
            .Count(process => (bool?)process["force_enable_python_arg_present"] == true);
        var runningProcessesWithDisablePythonArg = runningProcesses
            .OfType<JsonObject>()
            .Count(process => (bool?)process["disable_python_arg_present"] == true);
        var runningProcessesWithExecutePythonScriptArg = runningProcesses
            .OfType<JsonObject>()
            .Count(process => (bool?)process["execute_python_script_arg_present"] == true);
        var runningProcessesWithoutMessaging = runningProcesses
            .OfType<JsonObject>()
            .Count(process => (bool?)process["command_line_available"] == true
                && (bool?)process["messaging_arg_present"] == false);
        var runningProcessesWithUnavailableCommandLine = runningProcesses
            .OfType<JsonObject>()
            .Count(process => (bool?)process["command_line_available"] != true);
        var latestRunningProcessStartUtc = LatestRunningProcessStartUtc(runningProcesses);
        var editorLogEvidence = BuildUefnEditorLogEvidence(config, latestRunningProcessStartUtc);
        var verseMessageServer = BuildUefnVerseMessageServerDiagnostics(runningProcesses, editorLogEvidence);
        var localProjectPythonSettingReloadRequired =
            (bool?)localProjectPythonSetting["enabled"] == true
            && runningProcessesStartedBeforeLocalProjectPythonSetting > 0
            && (bool?)editorLogEvidence["python_interpreter_initialized"] != true;
        var restartRequired = bridgeConfigReloadRequired || localProjectPythonSettingReloadRequired;
        var editorLogMessageBusReady = (bool?)editorLogEvidence["unreal_message_bus_ready"] == true;
        var hasRunningEditor = runningProcesses.Count > 0;
        var messageBusReady = hasRunningEditor && (runningProcessesWithMessaging > 0 || editorLogMessageBusReady);
        var messageBusStatus = runningProcesses.Count == 0
            ? "no_running_editor"
            : runningProcessesWithMessaging > 0
                ? "present"
                : editorLogMessageBusReady
                    ? "present"
                : runningProcessesWithUnavailableCommandLine == runningProcesses.Count
                    ? "unknown_command_line_unavailable"
                    : "missing_messaging_argument";
        var messageBusIssue = messageBusStatus == "missing_messaging_argument"
            ? "Running UEFN editor process command line does not include -messaging and the live editor log did not prove UdpMessaging is active. Epic's Python remote_execution.py depends on Unreal message bus discovery, so this session may not advertise a remote Python node; use the manual bridge in the current editor, or restart UEFN with -messaging for remote discovery diagnostics."
            : "";
        var messageBusReadySource = runningProcessesWithMessaging > 0
            ? "command_line_argument"
            : hasRunningEditor && editorLogMessageBusReady ? "editor_log_udpmessaging" : "none";

        var diagnostics = new JsonObject
        {
            ["uefn_executable"] = uefnExe,
            ["uefn_project"] = (string?)config["uefnProject"],
            ["uefn_content_path"] = (string?)config["uefnContentPath"],
            ["project_python_enabled"] = ReadUefnProjectPythonEnabled(config),
            ["local_project_python_user_setting"] = localProjectPythonSetting,
            ["local_project_python_user_setting_stamp"] = localProjectPythonSettingStamp.DeepClone(),
            ["local_editor_python_mode"] = localEditorPythonMode,
            ["remote_execution_config_path"] = remoteConfigPath,
            ["remote_execution_config_exists"] = File.Exists(remoteConfigPath),
            ["user_remote_execution_config_path"] = userRemoteConfigPath,
            ["user_remote_execution_config_exists"] = File.Exists(userRemoteConfigPath),
            ["legacy_user_remote_execution_config_path"] = legacyUserRemoteConfigPath,
            ["legacy_user_remote_execution_config_exists"] = File.Exists(legacyUserRemoteConfigPath),
            ["startup_bridge_path"] = startupBridgePath,
            ["startup_bridge_exists"] = File.Exists(startupBridgePath),
            ["startup_script_path"] = startupScriptPath,
            ["startup_script_exists"] = File.Exists(startupScriptPath),
            ["startup_init_path"] = startupInitPath,
            ["startup_init_exists"] = File.Exists(startupInitPath),
            ["startup_status_path"] = startupStatusPath,
            ["startup_status_exists"] = File.Exists(startupStatusPath),
            ["python_activation_probe_script_path"] = pythonActivationProbeScriptPath,
            ["python_activation_probe_script_exists"] = !string.IsNullOrWhiteSpace(pythonActivationProbeScriptPath) && File.Exists(pythonActivationProbeScriptPath),
            ["python_activation_probe_status_path"] = pythonActivationProbeStatusPath,
            ["python_activation_probe_status_exists"] = !string.IsNullOrWhiteSpace(pythonActivationProbeStatusPath) && File.Exists(pythonActivationProbeStatusPath),
            ["bridge_config_stamp"] = bridgeConfigStamp,
            ["editor_log_evidence"] = editorLogEvidence,
            ["verse_message_server"] = verseMessageServer,
            ["running_uefn_processes"] = runningProcesses,
            ["running_uefn_process_count"] = runningProcesses.Count,
            ["running_uefn_processes_with_messaging_count"] = runningProcessesWithMessaging,
            ["running_uefn_processes_with_enable_python_arg_count"] = runningProcessesWithEnablePythonArg,
            ["running_uefn_processes_with_force_enable_python_arg_count"] = runningProcessesWithForceEnablePythonArg,
            ["running_uefn_processes_with_disable_python_arg_count"] = runningProcessesWithDisablePythonArg,
            ["running_uefn_processes_with_execute_python_script_arg_count"] = runningProcessesWithExecutePythonScriptArg,
            ["running_uefn_processes_without_messaging_count"] = runningProcessesWithoutMessaging,
            ["running_uefn_process_command_line_unavailable_count"] = runningProcessesWithUnavailableCommandLine,
            ["remote_execution_message_bus_status"] = messageBusStatus,
            ["remote_execution_message_bus_ready"] = messageBusReady,
            ["remote_execution_message_bus_ready_source"] = messageBusReadySource,
            ["remote_execution_message_bus_issue"] = messageBusIssue,
            ["python_remote_execution_expected_multicast_group_endpoint"] = UefnPythonRemoteExecutionMulticastGroupEndpoint,
            ["python_remote_execution_expected_multicast_bind_address"] = UefnPythonRemoteExecutionMulticastBindAddress,
            ["python_remote_execution_expected_multicast_port"] = UefnPythonRemoteExecutionMulticastPort,
            ["python_remote_execution_socket"] = pythonRemoteExecutionSocket,
            ["python_remote_execution_socket_status"] = (string?)pythonRemoteExecutionSocket["status"] ?? "",
            ["python_remote_execution_socket_bound_by_uefn"] = pythonRemoteExecutionSocketBound,
            ["python_remote_execution_socket_issue"] = (string?)pythonRemoteExecutionSocket["issue"] ?? "",
            ["bridge_config_reload_required"] = bridgeConfigReloadRequired,
            ["local_project_python_user_setting_last_write_utc"] = localProjectPythonSettingRawLastWriteUtc?.ToString("O"),
            ["local_project_python_user_setting_effective_last_write_utc"] = localProjectPythonSettingEffectiveLastWriteUtc?.ToString("O"),
            ["local_project_python_user_setting_effective_last_write_source"] = localProjectPythonSettingEffectiveLastWriteSource,
            ["local_project_python_user_setting_stamp_effective_last_write_utc"] = localProjectPythonSettingStampEffectiveLastWrite?.UtcDateTime.ToString("O"),
            ["local_project_python_user_setting_stamp_effective_last_write_source"] = (string?)localProjectPythonSettingStamp["effective_last_write_source"],
            ["local_project_python_user_setting_restart_cutoff_policy"] = "stamp_matching_normalized_entry_when_content_matches",
            ["local_project_python_user_setting_content_matches_stamp"] = (bool?)localProjectPythonSettingStamp["content_matches_stamp"] == true,
            ["local_project_python_user_setting_rewrite_ignored_for_restart_cutoff"] = (bool?)localProjectPythonSettingStamp["rewrite_ignored_for_restart_cutoff"] == true,
            ["local_project_python_user_setting_reload_required"] = localProjectPythonSettingReloadRequired,
            ["running_uefn_processes_started_before_local_project_python_user_setting_count"] = runningProcessesStartedBeforeLocalProjectPythonSetting,
            ["restart_required_for_running_processes"] = restartRequired,
            ["transient_user_remote_config_ignored_for_restart_cutoff"] = transientUserRemoteConfigIgnoredForRestartCutoff,
            ["startup_reload_cutoff_source"] = string.Equals((string?)bridgeConfigStamp["status"], "matched", StringComparison.OrdinalIgnoreCase)
                || ((int?)bridgeConfigStamp["stamp_matched_content_count"] ?? 0) > 0
                    ? "content_stamp_effective_mtime"
                    : "current_file_mtime",
            ["restart_reason"] = bridgeConfigReloadRequired
                ? "At least one running UEFN process started before the latest Python bridge, startup script, init script, or remote-execution config was written, so that editor cannot be expected to run that startup bridge or advertise the new remote node until it is restarted."
                : localProjectPythonSettingReloadRequired
                    ? "At least one running UEFN process started before the local Valkyrie per-project Python user setting was enabled for this project id. Restart or reopen the configured UEFN project before expecting that local Python permission to initialize an interpreter, startup scripts, or Python remote execution."
                    : ""
        };

        if (remoteConfigLastWriteUtc.HasValue)
        {
            diagnostics["remote_execution_config_last_write_utc"] = remoteConfigLastWriteUtc.Value.ToString("O");
        }
        if (userRemoteConfigLastWriteUtc.HasValue)
        {
            diagnostics["user_remote_execution_config_last_write_utc"] = userRemoteConfigLastWriteUtc.Value.ToString("O");
        }
        if (legacyUserRemoteConfigLastWriteUtc.HasValue)
        {
            diagnostics["legacy_user_remote_execution_config_last_write_utc"] = legacyUserRemoteConfigLastWriteUtc.Value.ToString("O");
        }
        if (effectiveStartupReloadCutoffUtc.HasValue)
        {
            diagnostics["startup_reload_cutoff_utc"] = effectiveStartupReloadCutoffUtc.Value.ToString("O");
        }
        if (startupBridgeLastWriteUtc.HasValue)
        {
            diagnostics["startup_bridge_last_write_utc"] = startupBridgeLastWriteUtc.Value.ToString("O");
        }
        if (startupScriptLastWriteUtc.HasValue)
        {
            diagnostics["startup_script_last_write_utc"] = startupScriptLastWriteUtc.Value.ToString("O");
        }
        if (startupInitLastWriteUtc.HasValue)
        {
            diagnostics["startup_init_last_write_utc"] = startupInitLastWriteUtc.Value.ToString("O");
        }
        if (File.Exists(startupStatusPath))
        {
            diagnostics["startup_status_last_write_utc"] = File.GetLastWriteTimeUtc(startupStatusPath).ToString("O");
        }
        if (!string.IsNullOrWhiteSpace(pythonActivationProbeScriptPath) && File.Exists(pythonActivationProbeScriptPath))
        {
            diagnostics["python_activation_probe_script_last_write_utc"] = File.GetLastWriteTimeUtc(pythonActivationProbeScriptPath).ToString("O");
        }
        if (!string.IsNullOrWhiteSpace(pythonActivationProbeStatusPath) && File.Exists(pythonActivationProbeStatusPath))
        {
            diagnostics["python_activation_probe_status_last_write_utc"] = File.GetLastWriteTimeUtc(pythonActivationProbeStatusPath).ToString("O");
        }
        diagnostics["python_activation_probe"] = BuildUefnPythonActivationProbeEvidence(config, diagnostics);

        return diagnostics;
    }

    private static JsonObject BuildUefnPythonRemoteExecutionSocketDiagnostics(JsonArray runningProcesses)
    {
        var processIds = runningProcesses
            .OfType<JsonObject>()
            .Select(process => (int?)process["process_id"])
            .Where(processId => processId.HasValue)
            .Select(processId => processId!.Value)
            .Distinct()
            .OrderBy(processId => processId)
            .ToArray();
        var result = new JsonObject
        {
            ["purpose"] = "prove that UEFN's Python remote-execution multicast socket is actually bound by a running UEFN process",
            ["configured_multicast_group_endpoint"] = UefnPythonRemoteExecutionMulticastGroupEndpoint,
            ["configured_bind_address"] = UefnPythonRemoteExecutionMulticastBindAddress,
            ["configured_port"] = UefnPythonRemoteExecutionMulticastPort,
            ["running_process_ids"] = new JsonArray(processIds.Select(processId => JsonValue.Create(processId)).ToArray()),
            ["all_uefn_udp_endpoints"] = new JsonArray(),
            ["matching_endpoint_count"] = 0,
            ["bound_by_configured_uefn_process"] = false
        };

        if (processIds.Length == 0)
        {
            result["status"] = "no_running_editor";
            result["issue"] = "No running UEFN editor process is available to bind the Python remote-execution multicast socket.";
            return result;
        }

        if (!OperatingSystem.IsWindows())
        {
            result["status"] = "not_checked_non_windows";
            result["issue"] = "Owning-process UDP endpoint diagnostics are currently implemented for Windows hosts only.";
            return result;
        }

        var endpointProbe = BuildWindowsUdpEndpointDiagnosticsForProcessIds(processIds);
        result["endpoint_probe"] = endpointProbe.DeepClone();
        if (!string.Equals((string?)endpointProbe["status"], "checked", StringComparison.OrdinalIgnoreCase))
        {
            result["status"] = "unknown";
            result["issue"] = (string?)endpointProbe["error"] ?? "Unable to inspect UEFN UDP endpoints.";
            return result;
        }

        var endpoints = endpointProbe["endpoints"] as JsonArray ?? new JsonArray();
        result["all_uefn_udp_endpoints"] = CloneJsonArray(endpoints);
        foreach (var process in runningProcesses.OfType<JsonObject>())
        {
            var processId = (int?)process["process_id"];
            if (!processId.HasValue)
            {
                continue;
            }
            var processEndpoints = new JsonArray(endpoints
                .OfType<JsonObject>()
                .Where(endpoint => (int?)endpoint["owning_process"] == processId.Value)
                .Select(endpoint => endpoint.DeepClone())
                .ToArray());
            var processPythonRemoteSocketBound = processEndpoints
                .OfType<JsonObject>()
                .Any(endpoint => (int?)endpoint["local_port"] == UefnPythonRemoteExecutionMulticastPort);
            process["udp_endpoints"] = processEndpoints;
            process["python_remote_execution_socket_bound"] = processPythonRemoteSocketBound;
        }

        var matchingEndpoints = new JsonArray(endpoints
            .OfType<JsonObject>()
            .Where(endpoint => (int?)endpoint["local_port"] == UefnPythonRemoteExecutionMulticastPort)
            .Select(endpoint => endpoint.DeepClone())
            .ToArray());
        var bound = matchingEndpoints.Count > 0;
        result["matching_endpoints"] = matchingEndpoints;
        result["matching_endpoint_count"] = matchingEndpoints.Count;
        result["bound_by_configured_uefn_process"] = bound;
        result["status"] = bound ? "bound_by_uefn" : "not_bound_by_uefn";
        result["issue"] = bound
            ? ""
            : $"A running UEFN process is present, but none of its UDP sockets are bound to the configured Python remote-execution multicast port {UefnPythonRemoteExecutionMulticastPort}. UdpMessaging on port 6666 is only Unreal's message bus; it does not prove Python remote execution is active.";
        return result;
    }

    private static JsonObject BuildWindowsUdpEndpointDiagnosticsForProcessIds(IReadOnlyList<int> processIds)
    {
        var result = new JsonObject
        {
            ["status"] = "not_checked",
            ["endpoints"] = new JsonArray()
        };
        if (processIds.Count == 0)
        {
            result["status"] = "checked";
            return result;
        }

        try
        {
            var processIdList = string.Join(",", processIds.Select(processId => processId.ToString(CultureInfo.InvariantCulture)));
            var script = string.Join(" ",
                $"$ids = @({processIdList});",
                "$rows = @(Get-NetUDPEndpoint -ErrorAction Stop |",
                "Where-Object { $ids -contains [int]$_.OwningProcess } |",
                "Sort-Object OwningProcess,LocalPort,LocalAddress |",
                "ForEach-Object { [pscustomobject]@{ local_address = [string]$_.LocalAddress; local_port = [int]$_.LocalPort; owning_process = [int]$_.OwningProcess } });",
                "ConvertTo-Json -InputObject $rows -Depth 4 -Compress");
            var psi = new ProcessStartInfo("powershell.exe")
            {
                UseShellExecute = false,
                RedirectStandardOutput = true,
                RedirectStandardError = true,
                CreateNoWindow = true
            };
            psi.ArgumentList.Add("-NoProfile");
            psi.ArgumentList.Add("-NonInteractive");
            psi.ArgumentList.Add("-ExecutionPolicy");
            psi.ArgumentList.Add("Bypass");
            psi.ArgumentList.Add("-Command");
            psi.ArgumentList.Add(script);

            using var process = Process.Start(psi);
            if (process is null)
            {
                result["status"] = "failed";
                result["error"] = "start_failed";
                return result;
            }

            if (!process.WaitForExit(TimeSpan.FromSeconds(5)))
            {
                try
                {
                    process.Kill(entireProcessTree: true);
                }
                catch
                {
                    // Best effort cleanup for diagnostics only.
                }
                result["status"] = "failed";
                result["error"] = "timeout";
                return result;
            }

            var output = process.StandardOutput.ReadToEnd().Trim();
            var error = process.StandardError.ReadToEnd().Trim();
            if (process.ExitCode != 0)
            {
                result["status"] = "failed";
                result["error"] = string.IsNullOrWhiteSpace(error) ? $"exit_{process.ExitCode}" : error;
                return result;
            }

            var endpoints = new JsonArray();
            if (!string.IsNullOrWhiteSpace(output))
            {
                var parsed = JsonNode.Parse(output);
                if (parsed is JsonArray parsedArray)
                {
                    foreach (var endpoint in parsedArray)
                    {
                        endpoints.Add(endpoint?.DeepClone());
                    }
                }
                else if (parsed is JsonObject parsedObject)
                {
                    endpoints.Add(parsedObject.DeepClone());
                }
            }
            result["status"] = "checked";
            result["endpoints"] = endpoints;
            return result;
        }
        catch (Exception ex)
        {
            result["status"] = "failed";
            result["error"] = $"{ex.GetType().Name}: {ex.Message}";
            return result;
        }
    }

    private static JsonObject BuildUefnVerseMessageServerDiagnostics(JsonArray runningProcesses, JsonObject editorLogEvidence)
    {
        var processIds = runningProcesses
            .OfType<JsonObject>()
            .Select(process => (int?)process["process_id"])
            .Where(processId => processId.HasValue)
            .Select(processId => processId!.Value)
            .Distinct()
            .OrderBy(processId => processId)
            .ToArray();
        var loggedPorts = (editorLogEvidence["verse_message_server_ports"] as JsonArray ?? new JsonArray())
            .OfType<JsonValue>()
            .Select(value => value.TryGetValue<int>(out var port) ? port : 0)
            .Where(port => port > 0)
            .Distinct()
            .OrderBy(port => port)
            .ToArray();
        var result = new JsonObject
        {
            ["purpose"] = "identify UEFN's Verse live-edit message server and keep it separate from Python package-load verification",
            ["classification"] = "uefn_verse_live_edit_message_server",
            ["python_activation_surface"] = false,
            ["package_load_verification_runtime"] = false,
            ["proves_live_uefn_session"] = false,
            ["proves_package_load_ingestion"] = false,
            ["running_process_ids"] = new JsonArray(processIds.Select(processId => JsonValue.Create(processId)).ToArray()),
            ["logged"] = (bool?)editorLogEvidence["verse_message_server_logged"] == true,
            ["logged_ports"] = new JsonArray(loggedPorts.Select(port => JsonValue.Create(port)).ToArray()),
            ["endpoint_probe"] = new JsonObject(),
            ["probes"] = new JsonArray(),
            ["matching_endpoint_count"] = 0
        };

        if (processIds.Length == 0)
        {
            result["status"] = "no_running_editor";
            result["issue"] = "No running UEFN editor process is available to own a Verse message server endpoint.";
            return result;
        }

        if (loggedPorts.Length == 0)
        {
            result["status"] = "not_logged";
            result["issue"] = "The current UEFN log did not report a Verse message server endpoint for this session.";
            return result;
        }

        JsonArray endpoints;
        if (OperatingSystem.IsWindows())
        {
            var endpointProbe = BuildWindowsTcpEndpointDiagnosticsForProcessIds(processIds);
            result["endpoint_probe"] = endpointProbe.DeepClone();
            endpoints = endpointProbe["endpoints"] as JsonArray ?? new JsonArray();
            if (!string.Equals((string?)endpointProbe["status"], "checked", StringComparison.OrdinalIgnoreCase))
            {
                result["status"] = "unknown_endpoint_owner";
                result["issue"] = (string?)endpointProbe["error"] ?? "Unable to inspect UEFN TCP endpoints.";
                return result;
            }
        }
        else
        {
            endpoints = new JsonArray();
            result["endpoint_probe"] = new JsonObject
            {
                ["status"] = "not_checked_non_windows",
                ["reason"] = "Owning-process TCP endpoint diagnostics are currently implemented for Windows hosts only."
            };
        }

        foreach (var process in runningProcesses.OfType<JsonObject>())
        {
            var processId = (int?)process["process_id"];
            if (!processId.HasValue)
            {
                continue;
            }

            var processEndpoints = new JsonArray(endpoints
                .OfType<JsonObject>()
                .Where(endpoint => (int?)endpoint["owning_process"] == processId.Value)
                .Select(endpoint => endpoint.DeepClone())
                .ToArray());
            var boundPorts = processEndpoints
                .OfType<JsonObject>()
                .Where(endpoint => loggedPorts.Contains((int?)endpoint["local_port"] ?? 0))
                .Select(endpoint => (int?)endpoint["local_port"] ?? 0)
                .Where(port => port > 0)
                .Distinct()
                .OrderBy(port => port)
                .ToArray();
            process["tcp_endpoints"] = processEndpoints;
            process["verse_message_server_ports_bound"] = new JsonArray(boundPorts.Select(port => JsonValue.Create(port)).ToArray());
        }

        var matchingEndpoints = new JsonArray(endpoints
            .OfType<JsonObject>()
            .Where(endpoint => loggedPorts.Contains((int?)endpoint["local_port"] ?? 0))
            .Select(endpoint => endpoint.DeepClone())
            .ToArray());
        result["matching_endpoints"] = matchingEndpoints;
        result["matching_endpoint_count"] = matchingEndpoints.Count;

        var probes = (JsonArray)result["probes"]!;
        foreach (var port in loggedPorts)
        {
            probes.Add(ProbeUefnVerseMessageServerPort(port, TimeSpan.FromMilliseconds(800)));
        }

        var identifiedProbeCount = probes
            .OfType<JsonObject>()
            .Count(probe => (bool?)probe["looks_like_verse_message_server"] == true);
        var ownerVerified = !OperatingSystem.IsWindows() || matchingEndpoints.Count > 0;
        var active = identifiedProbeCount > 0 && ownerVerified;
        result["identified_probe_count"] = identifiedProbeCount;
        result["owner_verified"] = ownerVerified;
        result["proves_live_uefn_session"] = active;
        result["status"] = active
            ? "verse_message_server_active"
            : identifiedProbeCount > 0
                ? "verse_message_server_probe_active_owner_unverified"
                : matchingEndpoints.Count > 0
                    ? "endpoint_bound_but_unidentified"
                    : "not_active";
        result["issue"] = active
            ? "This proves a live UEFN Verse/live-edit channel, not a Python interpreter, Python remote node, HTTP verifier, or package-load check."
            : "UEFN Verse message server activity was not proven from both log and endpoint/probe evidence.";
        return result;
    }

    private static JsonObject BuildWindowsTcpEndpointDiagnosticsForProcessIds(IReadOnlyList<int> processIds)
    {
        var result = new JsonObject
        {
            ["status"] = "not_checked",
            ["endpoints"] = new JsonArray()
        };
        if (processIds.Count == 0)
        {
            result["status"] = "checked";
            return result;
        }

        try
        {
            var processIdList = string.Join(",", processIds.Select(processId => processId.ToString(CultureInfo.InvariantCulture)));
            var script = string.Join(" ",
                $"$ids = @({processIdList});",
                "$rows = @(Get-NetTCPConnection -ErrorAction Stop |",
                "Where-Object { $ids -contains [int]$_.OwningProcess } |",
                "Sort-Object OwningProcess,LocalPort,LocalAddress,RemotePort |",
                "ForEach-Object { [pscustomobject]@{ local_address = [string]$_.LocalAddress; local_port = [int]$_.LocalPort; remote_address = [string]$_.RemoteAddress; remote_port = [int]$_.RemotePort; state = [string]$_.State; owning_process = [int]$_.OwningProcess } });",
                "ConvertTo-Json -InputObject $rows -Depth 4 -Compress");
            var psi = new ProcessStartInfo("powershell.exe")
            {
                UseShellExecute = false,
                RedirectStandardOutput = true,
                RedirectStandardError = true,
                CreateNoWindow = true
            };
            psi.ArgumentList.Add("-NoProfile");
            psi.ArgumentList.Add("-NonInteractive");
            psi.ArgumentList.Add("-ExecutionPolicy");
            psi.ArgumentList.Add("Bypass");
            psi.ArgumentList.Add("-Command");
            psi.ArgumentList.Add(script);

            using var process = Process.Start(psi);
            if (process is null)
            {
                result["status"] = "failed";
                result["error"] = "start_failed";
                return result;
            }

            if (!process.WaitForExit(TimeSpan.FromSeconds(5)))
            {
                try
                {
                    process.Kill(entireProcessTree: true);
                }
                catch
                {
                    // Best effort cleanup for diagnostics only.
                }
                result["status"] = "failed";
                result["error"] = "timeout";
                return result;
            }

            var output = process.StandardOutput.ReadToEnd().Trim();
            var error = process.StandardError.ReadToEnd().Trim();
            if (process.ExitCode != 0)
            {
                result["status"] = "failed";
                result["error"] = string.IsNullOrWhiteSpace(error) ? $"exit_{process.ExitCode}" : error;
                return result;
            }

            var endpoints = new JsonArray();
            if (!string.IsNullOrWhiteSpace(output))
            {
                var parsed = JsonNode.Parse(output);
                if (parsed is JsonArray parsedArray)
                {
                    foreach (var endpoint in parsedArray)
                    {
                        endpoints.Add(endpoint?.DeepClone());
                    }
                }
                else if (parsed is JsonObject parsedObject)
                {
                    endpoints.Add(parsedObject.DeepClone());
                }
            }
            result["status"] = "checked";
            result["endpoints"] = endpoints;
            return result;
        }
        catch (Exception ex)
        {
            result["status"] = "failed";
            result["error"] = $"{ex.GetType().Name}: {ex.Message}";
            return result;
        }
    }

    private static JsonObject ProbeUefnVerseMessageServerPort(int port, TimeSpan timeout)
    {
        var result = new JsonObject
        {
            ["host"] = "127.0.0.1",
            ["port"] = port,
            ["probe"] = "tcp_content_length_json_command_probe",
            ["looks_like_verse_message_server"] = false
        };

        try
        {
            using var client = new TcpClient();
            var timeoutMilliseconds = Math.Max(100, (int)Math.Ceiling(timeout.TotalMilliseconds));
            var connectTask = client.ConnectAsync("127.0.0.1", port);
            if (!connectTask.Wait(timeout))
            {
                result["status"] = "connect_timeout";
                return result;
            }

            client.ReceiveTimeout = timeoutMilliseconds;
            client.SendTimeout = timeoutMilliseconds;
            using var stream = client.GetStream();
            var payload = Encoding.ASCII.GetBytes($"GET / HTTP/1.1\r\nHost: 127.0.0.1:{port}\r\nConnection: close\r\n\r\n");
            stream.Write(payload, 0, payload.Length);

            var bytes = new List<byte>();
            var buffer = new byte[512];
            var deadline = DateTime.UtcNow.Add(timeout);
            while (DateTime.UtcNow < deadline && bytes.Count < 512)
            {
                if (!stream.DataAvailable)
                {
                    System.Threading.Thread.Sleep(40);
                    continue;
                }

                var read = stream.Read(buffer, 0, Math.Min(buffer.Length, 512 - bytes.Count));
                if (read <= 0)
                {
                    break;
                }

                bytes.AddRange(buffer.Take(read));
            }

            var text = bytes.Count == 0 ? "" : Encoding.UTF8.GetString(bytes.ToArray());
            var looksLikeVerseMessageServer =
                text.Contains("Content-Length:", StringComparison.OrdinalIgnoreCase)
                && text.Contains("\"command\"", StringComparison.OrdinalIgnoreCase)
                && (text.Contains("updateBuildState", StringComparison.OrdinalIgnoreCase)
                    || text.Contains("canPushVerseChanges", StringComparison.OrdinalIgnoreCase));
            result["bytes_read"] = bytes.Count;
            result["response_preview"] = Truncate(text.Replace("\r", "\\r").Replace("\n", "\\n"), 700);
            result["looks_like_verse_message_server"] = looksLikeVerseMessageServer;
            result["observed_commands"] = new JsonArray(
                (text.Contains("updateBuildState", StringComparison.OrdinalIgnoreCase) ? JsonValue.Create("updateBuildState") : null),
                (text.Contains("canPushVerseChanges", StringComparison.OrdinalIgnoreCase) ? JsonValue.Create("canPushVerseChanges") : null));
            result["status"] = looksLikeVerseMessageServer
                ? "identified"
                : bytes.Count > 0
                    ? "responded_unidentified"
                    : "connected_no_banner";
            return result;
        }
        catch (Exception ex) when (ex is SocketException or IOException or InvalidOperationException)
        {
            result["status"] = "failed";
            result["error"] = $"{ex.GetType().Name}: {ex.Message}";
            return result;
        }
    }

    private static JsonObject BuildUefnPythonActivationProbeEvidence(JsonObject config, JsonObject? hostRuntimeDiagnostics)
    {
        var scriptPath = BuildUefnPythonActivationProbeScriptPath(config);
        var statusPath = BuildUefnPythonActivationProbeStatusPath(config);
        var snapshot = BuildJsonFileSnapshot(statusPath);
        var statusJson = snapshot["json"] as JsonObject;
        var lastWrite = TryParseDateTimeOffset((string?)snapshot["last_write_utc"]);
        var runningProcesses = hostRuntimeDiagnostics?["running_uefn_processes"] as JsonArray ?? new JsonArray();
        var runningProcessCount = (int?)hostRuntimeDiagnostics?["running_uefn_process_count"] ?? runningProcesses.Count;
        var latestRunningProcessStart = LatestRunningProcessStartUtc(runningProcesses);
        var currentSessionObserved = runningProcessCount > 0
            && lastWrite.HasValue
            && latestRunningProcessStart.HasValue
            && lastWrite.Value.UtcDateTime >= latestRunningProcessStart.Value.AddSeconds(-2);
        var probeStatus = ((string?)statusJson?["status"] ?? "").Trim();
        var probeEvent = ((string?)statusJson?["event"] ?? "").Trim();
        var probeFailed = string.Equals(probeStatus, "failed", StringComparison.OrdinalIgnoreCase)
            || probeEvent.Contains("exception", StringComparison.OrdinalIgnoreCase);
        var status = (bool?)snapshot["exists"] != true
            ? "missing"
            : (bool?)snapshot["readable"] != true
                ? "unreadable"
                : currentSessionObserved && probeFailed
                    ? "failed_current_session"
                    : currentSessionObserved
                        ? "observed_current_session"
                        : runningProcessCount > 0 && latestRunningProcessStart.HasValue && lastWrite.HasValue
                            ? "stale"
                            : "observed_unknown_session";

        return new JsonObject
        {
            ["status"] = status,
            ["purpose"] = "minimal UEFN Python activation proof that writes a status file before the full verification bridge imports or starts",
            ["script_path"] = scriptPath,
            ["script_exists"] = !string.IsNullOrWhiteSpace(scriptPath) && File.Exists(scriptPath),
            ["status_path"] = statusPath,
            ["status_file"] = snapshot,
            ["probe_status"] = probeStatus,
            ["probe_event"] = probeEvent,
            ["probe_failed"] = probeFailed,
            ["current_session_observed"] = currentSessionObserved,
            ["running_uefn_process_count"] = runningProcessCount,
            ["latest_running_process_start_utc"] = latestRunningProcessStart?.ToString("O"),
            ["status_last_write_utc"] = lastWrite?.ToString("O"),
            ["python_console_command"] = BuildUefnPythonActivationProbePythonConsoleCommand(config),
            ["unreal_console_command"] = BuildUefnPythonActivationProbeUnrealConsoleCommand(config),
            ["is_full_package_load_verification"] = false,
            ["full_package_load_verification_available"] = false
        };
    }

    private static bool UefnPythonActivationProbeObservedInCurrentSession(JsonObject hostRuntimeDiagnostics)
    {
        var probeEvidence = hostRuntimeDiagnostics["python_activation_probe"] as JsonObject;
        return string.Equals((string?)probeEvidence?["status"], "observed_current_session", StringComparison.OrdinalIgnoreCase)
            && (bool?)probeEvidence?["current_session_observed"] == true
            && (bool?)probeEvidence?["probe_failed"] != true;
    }

    private static bool UefnManualBridgeCanRunInCurrentEditor(JsonObject hostRuntimeDiagnostics)
    {
        if (((int?)hostRuntimeDiagnostics["running_uefn_process_count"] ?? 0) <= 0)
        {
            return false;
        }

        if (UefnPythonActivationProbeObservedInCurrentSession(hostRuntimeDiagnostics))
        {
            return true;
        }

        if (hostRuntimeDiagnostics["editor_log_evidence"] is not JsonObject logEvidence)
        {
            return false;
        }

        return (bool?)logEvidence["exists"] == true
            && (bool?)logEvidence["python_enabled"] == true
            && (bool?)logEvidence["python_interpreter_initialized"] == true
            && (bool?)logEvidence["python_disabled_or_blocked"] != true
            && (bool?)logEvidence["target_project_logged"] == true;
    }

    private static bool UefnManualBridgeCanBeActivatedInCurrentEditor(JsonObject hostRuntimeDiagnostics)
    {
        // Do not infer an activation surface from settings-level Python. Local
        // UEFN UI probes showed Tools > Enable Python without a proven console,
        // Execute Python Script menu, interpreter init, or bridge marker.
        return false;
    }

    private static JsonObject BuildUefnManualBridgeActivation(JsonObject hostRuntimeDiagnostics)
    {
        var runningProcessCount = (int?)hostRuntimeDiagnostics["running_uefn_process_count"] ?? 0;
        var restartRequired = (bool?)hostRuntimeDiagnostics["restart_required_for_running_processes"] == true;
        var restartReason = ((string?)hostRuntimeDiagnostics["restart_reason"] ?? "").Trim();
        var localProjectPythonReloadRequired = (bool?)hostRuntimeDiagnostics["local_project_python_user_setting_reload_required"] == true;
        var logEvidence = hostRuntimeDiagnostics["editor_log_evidence"] as JsonObject;
        var logExists = (bool?)logEvidence?["exists"] == true;
        var pythonEnabled = (bool?)logEvidence?["python_enabled"] == true;
        var pythonInterpreterInitialized = (bool?)logEvidence?["python_interpreter_initialized"] == true;
        var pythonBlocked = (bool?)logEvidence?["python_disabled_or_blocked"] == true;
        var targetProjectLogged = (bool?)logEvidence?["target_project_logged"] == true;
        var pythonLifecycleDynamic = (bool?)logEvidence?["python_lifecycle_dynamic_config_logged"] == true;
        var localProjectPythonSetting = hostRuntimeDiagnostics["local_project_python_user_setting"] as JsonObject;
        var localProjectPythonEnabled = (bool?)localProjectPythonSetting?["enabled"];
        var localProjectPythonStatus = (string?)localProjectPythonSetting?["status"] ?? "";
        var pythonActivationProbe = hostRuntimeDiagnostics["python_activation_probe"] as JsonObject
            ?? new JsonObject { ["status"] = "not_evaluated" };
        var pythonActivationProbeObserved = UefnPythonActivationProbeObservedInCurrentSession(hostRuntimeDiagnostics);
        var canRun = UefnManualBridgeCanRunInCurrentEditor(hostRuntimeDiagnostics);
        var canActivate = UefnManualBridgeCanBeActivatedInCurrentEditor(hostRuntimeDiagnostics);

        string status;
        string reason;
        if (canRun)
        {
            status = "available_current_session";
            reason = pythonActivationProbeObserved
                ? "The minimal UEFN Python activation probe wrote a current-session status file. The manual bridge can run in this editor session, although package-load verification still requires starting the HTTP/manual bridge and verifying assets."
                : restartRequired
                ? "Live UEFN log shows Python initialized/enabled and the target project loaded. The manual bridge command can run in this editor session even though startup/remote bridge config requires an editor restart."
                : "Live UEFN log shows Python initialized/enabled and the target project loaded. The manual bridge command can run in this editor session.";
        }
        else if (runningProcessCount <= 0)
        {
            status = "not_available_no_running_editor";
            reason = "No running UEFN editor process was found; open the configured UEFN project before using the manual bridge.";
        }
        else if (!logExists)
        {
            status = "not_proven_log_missing";
            reason = "UEFN is running, but the live editor log was unavailable, so the tool cannot prove the manual bridge can run in the current session.";
        }
        else if (!pythonEnabled || pythonBlocked)
        {
            status = "not_available_python_not_enabled";
            reason = "UEFN is running, but the live editor log does not prove Python is enabled for this session.";
        }
        else if (!targetProjectLogged)
        {
            status = "not_proven_project_context";
            reason = "UEFN is running with Python enabled, but the live editor log does not prove the configured target project is loaded.";
        }
        else if (localProjectPythonReloadRequired)
        {
            status = "not_available_local_project_python_reload_required";
            reason = string.IsNullOrWhiteSpace(restartReason)
                ? "The local Valkyrie per-project Python permission was enabled after the current UEFN process started. Reopen the configured UEFN project before expecting interpreter initialization, startup scripts, Python remote execution, or the manual verification bridge."
                : restartReason;
        }
        else if (!pythonInterpreterInitialized)
        {
            if (localProjectPythonEnabled == false)
            {
                status = "not_available_local_project_python_disabled";
                reason = "UEFN is running with stock Python settings enabled and the configured project loaded, but the local Valkyrie per-project Python toggle is disabled for this project id. The manual bridge is not expected to run until that local toggle is enabled and the project is reopened.";
            }
            else
            {
                status = "not_proven_python_interpreter_not_initialized";
                reason = pythonLifecycleDynamic
                    ? "UEFN is running with Engine.Python.IsPythonLifeCycleDynamic:1, Python enabled, and the configured project loaded, but the live editor log does not prove the Python interpreter initialized. A dynamic/settings-only Python enable line is not enough to prove a manual bridge activation surface in this session."
                    : "UEFN is running with Python enabled and the configured project loaded, but the live editor log does not prove the Python interpreter initialized. A settings-only Python enable line is not enough to prove a manual bridge activation surface in this session.";
            }
        }
        else
        {
            status = "not_proven_current_session";
            reason = "UEFN is running, but the live evidence is not strong enough to prove the manual bridge can run in the current session.";
        }

        return new JsonObject
        {
            ["status"] = status,
            ["can_run_in_current_editor"] = canRun,
            ["can_activate_in_current_editor"] = canActivate,
            ["requires_editor_restart_for_manual_console"] = canRun || canActivate ? false : restartRequired,
            ["manual_console_restart_requirement"] = canRun || canActivate ? "not_required" : "unknown",
            ["startup_or_remote_requires_restart"] = restartRequired,
            ["startup_or_remote_restart_reason"] = restartReason,
            ["running_uefn_process_count"] = runningProcessCount,
            ["log_exists"] = logExists,
            ["python_enabled"] = pythonEnabled,
            ["python_interpreter_initialized"] = pythonInterpreterInitialized,
            ["python_activation_probe_status"] = (string?)pythonActivationProbe["status"] ?? "",
            ["python_activation_probe_observed_current_session"] = pythonActivationProbeObserved,
            ["python_activation_probe"] = pythonActivationProbe.DeepClone(),
            ["python_lifecycle_dynamic_config_logged"] = pythonLifecycleDynamic,
            ["local_project_python_enabled"] = localProjectPythonEnabled,
            ["local_project_python_status"] = localProjectPythonStatus,
            ["python_disabled_or_blocked"] = pythonBlocked,
            ["target_project_logged"] = targetProjectLogged,
            ["reason"] = reason,
            ["log_summary"] = (string?)logEvidence?["summary"] ?? ""
        };
    }

    private static DateTime? LatestRunningProcessStartUtc(JsonArray runningProcesses)
    {
        DateTime? latest = null;
        foreach (var process in runningProcesses.OfType<JsonObject>())
        {
            var value = (string?)process["start_time_utc"];
            if (string.IsNullOrWhiteSpace(value)
                || !DateTimeOffset.TryParse(value, CultureInfo.InvariantCulture, DateTimeStyles.AssumeUniversal, out var parsed))
            {
                continue;
            }
            var utc = parsed.UtcDateTime;
            if (!latest.HasValue || utc > latest.Value)
            {
                latest = utc;
            }
        }
        return latest;
    }

    private static string ResolveUefnEditorLogPath()
    {
        var localAppData = Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData);
        return string.IsNullOrWhiteSpace(localAppData)
            ? ""
            : Path.Combine(localAppData, "UnrealEditorFortnite", "Saved", "Logs", "UnrealEditorFortnite.log");
    }

    private static JsonObject BuildUefnEditorLogEvidence(JsonObject config, DateTime? sessionStartUtc)
    {
        var logPath = ResolveUefnEditorLogPath();
        var result = new JsonObject
        {
            ["log_path"] = logPath,
            ["exists"] = !string.IsNullOrWhiteSpace(logPath) && File.Exists(logPath),
            ["session_start_utc"] = sessionStartUtc?.ToString("O"),
            ["session_filter"] = sessionStartUtc.HasValue
                ? "lines at or after latest running UEFN process start minus 60 seconds"
                : "all available log lines",
            ["line_count_scanned"] = 0,
            ["line_count_in_scope"] = 0,
            ["python_script_plugin_mounted"] = false,
            ["python_enabled"] = false,
            ["python_enabled_via_user_settings_log"] = false,
            ["python_enabled_via_enable_command_line_log"] = false,
            ["python_enabled_via_force_command_line_log"] = false,
            ["python_interpreter_initialized"] = false,
            ["python_lifecycle_dynamic_config_logged"] = false,
            ["python_lifecycle_static_config_logged"] = false,
            ["python_disabled_or_blocked"] = false,
            ["udp_messaging_logged"] = false,
            ["udp_messaging_bridge_initialized"] = false,
            ["udp_messaging_socket_bound"] = false,
            ["unreal_message_bus_ready"] = false,
            ["verse_message_server_logged"] = false,
            ["verse_message_server_ports"] = new JsonArray(),
            ["target_project_logged"] = false,
            ["python_startup_scripts_runner_logged"] = false,
            ["startup_script_logged"] = false,
            ["init_unreal_logged"] = false,
            ["codex_bridge_logged"] = false,
            ["python_remote_execution_logged"] = false,
            ["python_remote_execution_error_logged"] = false,
            ["python_remote_execution_broadcast_failed"] = false,
            ["python_plugin_initialization_warning_logged"] = false,
            ["python_startup_script_error_logged"] = false,
            ["manual_python_command_observed"] = false,
            ["matches"] = new JsonArray()
        };
        if (string.IsNullOrWhiteSpace(logPath) || !File.Exists(logPath))
        {
            result["summary"] = "UEFN editor log was not found; runtime evidence is unavailable.";
            return result;
        }

        var info = new FileInfo(logPath);
        result["last_write_utc"] = info.LastWriteTimeUtc.ToString("O");
        var expectedProject = NormalizeEvidenceText((string?)config["uefnProject"] ?? "");
        var expectedProjectName = NormalizeEvidenceText(Path.GetFileNameWithoutExtension((string?)config["uefnProject"] ?? ""));
        var expectedContentPath = NormalizeEvidenceText((string?)config["uefnContentPath"] ?? "");
        var cutoffUtc = sessionStartUtc?.AddSeconds(-60);
        var matches = (JsonArray)result["matches"]!;
        var verseMessageServerPorts = (JsonArray)result["verse_message_server_ports"]!;
        var verseMessageServerPortSet = new HashSet<int>();
        var scanned = 0;
        var inScope = 0;

        void SetFlag(string name)
        {
            result[name] = true;
        }

        void AddMatch(string label, int lineNumber, string line)
        {
            if (matches.Count >= 40)
            {
                return;
            }
            matches.Add(new JsonObject
            {
                ["label"] = label,
                ["line_number"] = lineNumber,
                ["text"] = Truncate(line.Trim(), 700)
            });
        }

        try
        {
            using var stream = new FileStream(logPath, FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete);
            using var reader = new StreamReader(stream, Encoding.UTF8, detectEncodingFromByteOrderMarks: true);
            string? line;
            while ((line = reader.ReadLine()) is not null)
            {
                scanned++;
                var timestampUtc = TryParseUnrealLogTimestampUtc(line);
                if (cutoffUtc.HasValue && timestampUtc.HasValue && timestampUtc.Value < cutoffUtc.Value)
                {
                    continue;
                }

                inScope++;
                var text = NormalizeEvidenceText(line);
                if (text.Contains("mounting engine plugin pythonscriptplugin", StringComparison.Ordinal))
                {
                    SetFlag("python_script_plugin_mounted");
                    AddMatch("python_script_plugin_mounted", scanned, line);
                }
                if (text.Contains("logpython:", StringComparison.Ordinal)
                    && text.Contains("python enabled", StringComparison.Ordinal))
                {
                    SetFlag("python_enabled");
                    AddMatch("python_enabled", scanned, line);
                    if (text.Contains("pythonscriptpluginusersettings", StringComparison.Ordinal)
                        || text.Contains("user settings", StringComparison.Ordinal))
                    {
                        SetFlag("python_enabled_via_user_settings_log");
                        AddMatch("python_enabled_via_user_settings_log", scanned, line);
                    }
                    if (text.Contains("-enablepython", StringComparison.Ordinal)
                        || text.Contains("enablepython", StringComparison.Ordinal))
                    {
                        SetFlag("python_enabled_via_enable_command_line_log");
                        AddMatch("python_enabled_via_enable_command_line_log", scanned, line);
                    }
                    if (text.Contains("-forceenablepython", StringComparison.Ordinal)
                        || text.Contains("forceenablepython", StringComparison.Ordinal))
                    {
                        SetFlag("python_enabled_via_force_command_line_log");
                        AddMatch("python_enabled_via_force_command_line_log", scanned, line);
                    }
                }
                if (text.Contains("engine.python.ispythonlifecycledynamic:1", StringComparison.Ordinal))
                {
                    SetFlag("python_lifecycle_dynamic_config_logged");
                    AddMatch("python_lifecycle_dynamic_config_logged", scanned, line);
                }
                if (text.Contains("engine.python.ispythonlifecycledynamic:0", StringComparison.Ordinal))
                {
                    SetFlag("python_lifecycle_static_config_logged");
                    AddMatch("python_lifecycle_static_config_logged", scanned, line);
                }
                if (text.Contains("logpython:", StringComparison.Ordinal)
                    && text.Contains("using python", StringComparison.Ordinal))
                {
                    SetFlag("python_interpreter_initialized");
                    AddMatch("python_interpreter_initialized", scanned, line);
                }
                if (text.Contains("python is disabled", StringComparison.Ordinal)
                    || text.Contains("python support disabled", StringComparison.Ordinal)
                    || text.Contains("python disabled", StringComparison.Ordinal))
                {
                    SetFlag("python_disabled_or_blocked");
                    AddMatch("python_disabled_or_blocked", scanned, line);
                }
                if (text.Contains("logudpmessaging:", StringComparison.Ordinal))
                {
                    SetFlag("udp_messaging_logged");
                    if (text.Contains("initializing bridge", StringComparison.Ordinal)
                        || text.Contains("initializing udp messaging", StringComparison.Ordinal)
                        || text.Contains("udp messaging bridge", StringComparison.Ordinal))
                    {
                        SetFlag("udp_messaging_bridge_initialized");
                        SetFlag("unreal_message_bus_ready");
                        AddMatch("udp_messaging_bridge_initialized", scanned, line);
                    }
                    if ((text.Contains("socket", StringComparison.Ordinal) && text.Contains("bound", StringComparison.Ordinal))
                        || text.Contains("bound to", StringComparison.Ordinal)
                        || text.Contains("using interface", StringComparison.Ordinal))
                    {
                        SetFlag("udp_messaging_socket_bound");
                        SetFlag("unreal_message_bus_ready");
                        AddMatch("udp_messaging_socket_bound", scanned, line);
                    }
                }
                if (text.Contains("logversemessageserver:", StringComparison.Ordinal))
                {
                    SetFlag("verse_message_server_logged");
                    AddMatch("verse_message_server_logged", scanned, line);
                    var match = Regex.Match(line, @"Port:\s*(?<port>\d+)", RegexOptions.IgnoreCase | RegexOptions.CultureInvariant);
                    if (!match.Success)
                    {
                        match = Regex.Match(line, @"127\.0\.0\.1:(?<port>\d+)", RegexOptions.IgnoreCase | RegexOptions.CultureInvariant);
                    }
                    if (match.Success
                        && int.TryParse(match.Groups["port"].Value, NumberStyles.Integer, CultureInfo.InvariantCulture, out var port)
                        && port > 0
                        && verseMessageServerPortSet.Add(port))
                    {
                        verseMessageServerPorts.Add(port);
                    }
                }
                if ((!string.IsNullOrWhiteSpace(expectedProject) && text.Contains(expectedProject, StringComparison.Ordinal))
                    || (!string.IsNullOrWhiteSpace(expectedProjectName) && text.Contains(expectedProjectName, StringComparison.Ordinal))
                    || (!string.IsNullOrWhiteSpace(expectedContentPath) && text.Contains(expectedContentPath, StringComparison.Ordinal)))
                {
                    SetFlag("target_project_logged");
                    AddMatch("target_project_logged", scanned, line);
                }
                if (text.Contains("running start-up script", StringComparison.Ordinal)
                    || text.Contains("codex_uefn_verify_startup.py", StringComparison.Ordinal))
                {
                    SetFlag("python_interpreter_initialized");
                    SetFlag("startup_script_logged");
                    AddMatch("startup_script_logged", scanned, line);
                }
                if (text.Contains("running python start-up scripts", StringComparison.Ordinal)
                    || text.Contains("python start-up scripts", StringComparison.Ordinal))
                {
                    SetFlag("python_interpreter_initialized");
                    SetFlag("python_startup_scripts_runner_logged");
                    AddMatch("python_startup_scripts_runner_logged", scanned, line);
                }
                if (text.Contains("init_unreal.py", StringComparison.Ordinal))
                {
                    SetFlag("python_interpreter_initialized");
                    SetFlag("init_unreal_logged");
                    AddMatch("init_unreal_logged", scanned, line);
                }
                if (text.Contains("codex_uefn", StringComparison.Ordinal))
                {
                    SetFlag("python_interpreter_initialized");
                    SetFlag("codex_bridge_logged");
                    AddMatch("codex_bridge_logged", scanned, line);
                }
                var remoteExecutionLine = text.Contains("logpythonremoteexecution", StringComparison.Ordinal)
                    || text.Contains("pythonremote", StringComparison.Ordinal)
                    || text.Contains("remote execution", StringComparison.Ordinal);
                if (remoteExecutionLine)
                {
                    SetFlag("python_remote_execution_logged");
                    AddMatch("python_remote_execution_logged", scanned, line);
                }
                if (remoteExecutionLine
                    && (text.Contains("error:", StringComparison.Ordinal)
                        || text.Contains(" error ", StringComparison.Ordinal)
                        || text.Contains("failed", StringComparison.Ordinal)
                        || text.Contains("will be disabled", StringComparison.Ordinal)))
                {
                    SetFlag("python_remote_execution_error_logged");
                    AddMatch("python_remote_execution_error_logged", scanned, line);
                }
                if (text.Contains("failed to open remote execution broadcast channel", StringComparison.Ordinal)
                    || text.Contains("failed to parse multicast group endpoint", StringComparison.Ordinal)
                    || text.Contains("failed to parse multicast bind address", StringComparison.Ordinal))
                {
                    SetFlag("python_remote_execution_error_logged");
                    SetFlag("python_remote_execution_broadcast_failed");
                    AddMatch("python_remote_execution_broadcast_failed", scanned, line);
                }
                if (text.Contains("attempt to execute python command before pythonscriptplugin is initialized", StringComparison.Ordinal))
                {
                    SetFlag("python_plugin_initialization_warning_logged");
                    AddMatch("python_plugin_initialization_warning_logged", scanned, line);
                }
                if ((text.Contains("error:", StringComparison.Ordinal)
                        || text.Contains("warning:", StringComparison.Ordinal)
                        || text.Contains("failed", StringComparison.Ordinal))
                    && (text.Contains("startup script", StringComparison.Ordinal)
                        || text.Contains("init_unreal.py", StringComparison.Ordinal)
                        || text.Contains("codex_uefn_verify_startup", StringComparison.Ordinal)
                        || text.Contains("codex_uefn", StringComparison.Ordinal)))
                {
                    SetFlag("python_startup_script_error_logged");
                    AddMatch("python_startup_script_error_logged", scanned, line);
                }
                if (text.Contains("executing python", StringComparison.Ordinal)
                    || text.Contains("logpython: display: py ", StringComparison.Ordinal)
                    || text.Contains(" py \"", StringComparison.Ordinal))
                {
                    SetFlag("manual_python_command_observed");
                    AddMatch("manual_python_command_observed", scanned, line);
                }
            }
        }
        catch (Exception ex)
        {
            result["read_error"] = ex.Message;
        }

        result["line_count_scanned"] = scanned;
        result["line_count_in_scope"] = inScope;
        result["summary"] = BuildUefnEditorLogEvidenceSummary(result);
        return result;
    }

    private static string BuildUefnEditorLogEvidenceSummary(JsonObject evidence)
    {
        var exists = (bool?)evidence["exists"] == true;
        if (!exists)
        {
            return "UEFN editor log is missing.";
        }
        var pythonEnabled = (bool?)evidence["python_enabled"] == true;
        var pythonInterpreterInitialized = (bool?)evidence["python_interpreter_initialized"] == true;
        var pythonLifecycleDynamic = (bool?)evidence["python_lifecycle_dynamic_config_logged"] == true;
        var startupLogged = (bool?)evidence["startup_script_logged"] == true
            || (bool?)evidence["init_unreal_logged"] == true
            || (bool?)evidence["codex_bridge_logged"] == true;
        var startupRunnerLogged = (bool?)evidence["python_startup_scripts_runner_logged"] == true;
        var remoteLogged = (bool?)evidence["python_remote_execution_logged"] == true;
        var remoteErrorLogged = (bool?)evidence["python_remote_execution_error_logged"] == true;
        var broadcastFailed = (bool?)evidence["python_remote_execution_broadcast_failed"] == true;
        var pythonInitWarning = (bool?)evidence["python_plugin_initialization_warning_logged"] == true;
        var messageBusReady = (bool?)evidence["unreal_message_bus_ready"] == true;
        var verseMessageServerLogged = (bool?)evidence["verse_message_server_logged"] == true;
        if (broadcastFailed)
        {
            return "UEFN log shows Python remote execution attempted to initialize, but its broadcast channel failed; remote execution is not a usable activation surface in this session.";
        }
        if (pythonInitWarning)
        {
            return "UEFN log shows a Python command was attempted before PythonScriptPlugin initialization; this is not a usable bridge activation.";
        }
        if (remoteLogged && remoteErrorLogged)
        {
            return "UEFN log shows Python remote-execution logging with errors; remote execution is not proven usable for this session.";
        }
        if (pythonEnabled && !pythonInterpreterInitialized && !startupLogged && !remoteLogged)
        {
            if (pythonLifecycleDynamic)
            {
                return messageBusReady
                    ? verseMessageServerLogged
                        ? "UEFN log shows Engine.Python.IsPythonLifeCycleDynamic:1, the Python setting enabled, UdpMessaging active, and the Verse message server active for this session, but no Python interpreter initialization, startup runner, Codex bridge marker, or Python remote-execution log entry."
                        : "UEFN log shows Engine.Python.IsPythonLifeCycleDynamic:1, the Python setting enabled, and UdpMessaging active for this session, but no Python interpreter initialization, startup runner, Codex bridge marker, or Python remote-execution log entry."
                    : "UEFN log shows Engine.Python.IsPythonLifeCycleDynamic:1 and the Python setting enabled for this session, but no Python interpreter initialization, startup runner, Codex bridge marker, or Python remote-execution log entry.";
            }
            return messageBusReady
                ? verseMessageServerLogged
                    ? "UEFN log shows the Python setting enabled, UdpMessaging active, and the Verse message server active for this session, but no Python interpreter initialization, startup runner, Codex bridge marker, or Python remote-execution log entry."
                    : "UEFN log shows the Python setting enabled and UdpMessaging active for this session, but no Python interpreter initialization, startup runner, Codex bridge marker, or Python remote-execution log entry."
                : "UEFN log shows the Python setting enabled for this session, but no Python interpreter initialization, startup runner, Codex bridge marker, or Python remote-execution log entry.";
        }
        if (pythonInterpreterInitialized && !startupLogged && !startupRunnerLogged && !remoteLogged)
        {
            return "UEFN log shows the Python interpreter initialized, but no Python startup runner, Codex bridge marker, or Python remote-execution log entry.";
        }
        if (pythonEnabled && !startupLogged && !remoteLogged)
        {
            return messageBusReady
                ? "UEFN log shows Python enabled and UdpMessaging active for this session, but no Codex startup/init bridge marker and no Python remote-execution log entry."
                : "UEFN log shows Python enabled for this session, but no Codex startup/init bridge marker and no Python remote-execution log entry.";
        }
        if (pythonEnabled && startupLogged)
        {
            return "UEFN log shows Python enabled and at least one Codex startup/init bridge marker.";
        }
        if (pythonEnabled && remoteLogged)
        {
            return "UEFN log shows Python enabled and Python remote-execution logging.";
        }
        return "UEFN log evidence did not prove that Python startup scripts or remote execution ran.";
    }

    private static string NormalizeEvidenceText(string value)
        => value.Replace('\\', '/').ToLowerInvariant();

    private static string Truncate(string value, int maxLength)
        => value.Length <= maxLength ? value : value[..Math.Max(0, maxLength)] + "...";

    private static DateTime? TryParseUnrealLogTimestampUtc(string line)
    {
        var start = line.IndexOf('[', StringComparison.Ordinal);
        var end = start >= 0 ? line.IndexOf(']', start + 1) : -1;
        if (start < 0 || end <= start)
        {
            return null;
        }
        var stamp = line.Substring(start + 1, end - start - 1);
        var colon = stamp.LastIndexOf(':');
        if (colon > 0)
        {
            stamp = stamp[..colon];
        }
        return DateTime.TryParseExact(
            stamp,
            "yyyy.MM.dd-HH.mm.ss",
            CultureInfo.InvariantCulture,
            DateTimeStyles.AssumeUniversal | DateTimeStyles.AdjustToUniversal,
            out var parsed)
            ? parsed
            : null;
    }

    private static JsonArray BuildRunningProcessDiagnosticsByExecutableName(string executable, DateTime? remoteConfigLastWriteUtc, DateTime? startupReloadCutoffUtc = null)
    {
        var processName = Path.GetFileNameWithoutExtension(executable);
        var processes = new JsonArray();
        if (string.IsNullOrWhiteSpace(processName))
        {
            return processes;
        }

        try
        {
            foreach (var process in Process.GetProcessesByName(processName))
            {
                using (process)
                {
                    var item = new JsonObject
                    {
                        ["process_id"] = process.Id,
                        ["process_name"] = process.ProcessName,
                        ["expected_executable_name"] = Path.GetFileName(executable)
                    };

                    try
                    {
                        var startTimeUtc = process.StartTime.ToUniversalTime();
                        item["start_time_utc"] = startTimeUtc.ToString("O");
                        if (remoteConfigLastWriteUtc.HasValue)
                        {
                            item["started_before_remote_execution_config"] = startTimeUtc < remoteConfigLastWriteUtc.Value;
                        }
                        if (startupReloadCutoffUtc.HasValue)
                        {
                            item["started_before_latest_uefn_python_bridge_config"] = startTimeUtc < startupReloadCutoffUtc.Value;
                        }
                    }
                    catch (Exception ex) when (ex is InvalidOperationException or System.ComponentModel.Win32Exception)
                    {
                        item["start_time_unavailable"] = ex.GetType().Name;
                    }

                    try
                    {
                        item["responding"] = process.Responding;
                    }
                    catch (Exception ex) when (ex is InvalidOperationException or System.ComponentModel.Win32Exception)
                    {
                        item["responding_unavailable"] = ex.GetType().Name;
                    }

                    try
                    {
                        item["main_window_title"] = process.MainWindowTitle;
                    }
                    catch (Exception ex) when (ex is InvalidOperationException or System.ComponentModel.Win32Exception)
                    {
                        item["main_window_title_unavailable"] = ex.GetType().Name;
                    }

                    var commandLineProbe = TryReadWindowsProcessCommandLine(process.Id);
                    item["command_line_available"] = !string.IsNullOrWhiteSpace(commandLineProbe.CommandLine);
                    if (!string.IsNullOrWhiteSpace(commandLineProbe.CommandLine))
                    {
                        var hasMessaging = CommandLineContainsSwitch(commandLineProbe.CommandLine, "-messaging");
                        var hasEnablePython = CommandLineContainsSwitch(commandLineProbe.CommandLine, "-EnablePython");
                        var hasForceEnablePython = CommandLineContainsSwitch(commandLineProbe.CommandLine, "-ForceEnablePython");
                        var hasDisablePython = CommandLineContainsSwitch(commandLineProbe.CommandLine, "-DisablePython");
                        var hasExecutePythonScript = CommandLineContainsSwitch(commandLineProbe.CommandLine, "-ExecutePythonScript");
                        item["command_line"] = commandLineProbe.CommandLine;
                        item["messaging_arg_present"] = hasMessaging;
                        item["enable_python_arg_present"] = hasEnablePython;
                        item["force_enable_python_arg_present"] = hasForceEnablePython;
                        item["disable_python_arg_present"] = hasDisablePython;
                        item["execute_python_script_arg_present"] = hasExecutePythonScript;
                        item["remote_execution_message_bus_prerequisite"] = new JsonObject
                        {
                            ["status"] = hasMessaging ? "message_bus_arg_present" : "message_bus_arg_missing",
                            ["required_argument"] = "-messaging",
                            ["reason"] = hasMessaging
                                ? "The running editor was launched with the Unreal message bus argument used by Epic Python remote execution discovery."
                                : "The running editor command line does not include -messaging, so Python remote execution discovery may find zero nodes even when Python is enabled."
                        };
                    }
                    else
                    {
                        item["messaging_arg_present"] = null;
                        item["enable_python_arg_present"] = null;
                        item["force_enable_python_arg_present"] = null;
                        item["disable_python_arg_present"] = null;
                        item["execute_python_script_arg_present"] = null;
                        item["command_line_unavailable_reason"] = commandLineProbe.Error ?? "empty";
                        item["remote_execution_message_bus_prerequisite"] = new JsonObject
                        {
                            ["status"] = "unknown_command_line_unavailable",
                            ["required_argument"] = "-messaging",
                            ["reason"] = "The process command line could not be read, so the tool cannot prove whether Unreal message bus discovery was enabled for this editor session."
                        };
                    }

                    processes.Add(item);
                }
            }
        }
        catch
        {
            // Best effort diagnostics. Verification still reports its own bridge result.
        }

        return processes;
    }

    private static ProcessCommandLineProbe TryReadWindowsProcessCommandLine(int processId)
    {
        if (!OperatingSystem.IsWindows())
        {
            return new ProcessCommandLineProbe(null, "not_windows");
        }

        try
        {
            var script = $"$p = Get-CimInstance Win32_Process -Filter \"ProcessId = {processId}\"; if ($null -ne $p) {{ $p.CommandLine }}";
            var psi = new ProcessStartInfo("powershell.exe")
            {
                UseShellExecute = false,
                RedirectStandardOutput = true,
                RedirectStandardError = true,
                CreateNoWindow = true
            };
            psi.ArgumentList.Add("-NoProfile");
            psi.ArgumentList.Add("-NonInteractive");
            psi.ArgumentList.Add("-ExecutionPolicy");
            psi.ArgumentList.Add("Bypass");
            psi.ArgumentList.Add("-Command");
            psi.ArgumentList.Add(script);

            using var process = Process.Start(psi);
            if (process is null)
            {
                return new ProcessCommandLineProbe(null, "start_failed");
            }

            if (!process.WaitForExit(TimeSpan.FromSeconds(5)))
            {
                try
                {
                    process.Kill(entireProcessTree: true);
                }
                catch
                {
                    // Best effort cleanup for diagnostics only.
                }
                return new ProcessCommandLineProbe(null, "timeout");
            }

            var output = process.StandardOutput.ReadToEnd().Trim();
            var error = process.StandardError.ReadToEnd().Trim();
            if (process.ExitCode != 0)
            {
                return new ProcessCommandLineProbe(null, string.IsNullOrWhiteSpace(error) ? $"exit_{process.ExitCode}" : error);
            }

            return string.IsNullOrWhiteSpace(output)
                ? new ProcessCommandLineProbe(null, "empty")
                : new ProcessCommandLineProbe(output, null);
        }
        catch (Exception ex)
        {
            return new ProcessCommandLineProbe(null, $"{ex.GetType().Name}: {ex.Message}");
        }
    }

    private static bool CommandLineContainsSwitch(string? commandLine, string switchName)
    {
        if (string.IsNullOrWhiteSpace(commandLine) || string.IsNullOrWhiteSpace(switchName))
        {
            return false;
        }

        var index = 0;
        while ((index = commandLine.IndexOf(switchName, index, StringComparison.OrdinalIgnoreCase)) >= 0)
        {
            var before = index == 0
                || char.IsWhiteSpace(commandLine[index - 1])
                || commandLine[index - 1] is '"' or '\'';
            var afterIndex = index + switchName.Length;
            var after = afterIndex >= commandLine.Length
                || char.IsWhiteSpace(commandLine[afterIndex])
                || commandLine[afterIndex] is '=' or ':' or '"' or '\'';
            if (before && after)
            {
                return true;
            }
            index += switchName.Length;
        }

        return false;
    }

    private static JsonArray BuildUefnPythonSyntaxChecks(JsonObject config, IReadOnlyList<(string Label, string ScriptPath)> scripts)
    {
        var checks = new JsonArray();
        foreach (var script in scripts)
        {
            checks.Add(RunUefnPythonSyntaxCheck(config, script.ScriptPath, script.Label));
        }
        return checks;
    }

    private static JsonObject RunUefnPythonSyntaxCheck(JsonObject config, string scriptPath, string label)
    {
        string pythonExe;
        try
        {
            pythonExe = ResolveUefnPythonExe(config);
        }
        catch (Exception ex)
        {
            return new JsonObject
            {
                ["label"] = label,
                ["status"] = "failed",
                ["passed"] = false,
                ["script_path"] = scriptPath,
                ["script_exists"] = File.Exists(scriptPath),
                ["error"] = ex.Message
            };
        }

        var logPath = Path.Combine(StateRoot(), "logs", $"UefnPythonSyntaxCheck-{DateTimeOffset.UtcNow:yyyyMMddHHmmss}-{Guid.NewGuid():N}.log");
        var output = new StringBuilder();
        var timedOut = false;
        var exitCode = -1;
        var scriptExists = File.Exists(scriptPath);
        if (!scriptExists)
        {
            return new JsonObject
            {
                ["label"] = label,
                ["status"] = "failed",
                ["passed"] = false,
                ["python_executable"] = pythonExe,
                ["script_path"] = scriptPath,
                ["script_exists"] = false,
                ["log_path"] = logPath
            };
        }

        try
        {
            var psi = new ProcessStartInfo(pythonExe)
            {
                WorkingDirectory = WorkspaceRoot(),
                UseShellExecute = false,
                RedirectStandardOutput = true,
                RedirectStandardError = true
            };
            psi.ArgumentList.Add("-B");
            psi.ArgumentList.Add("-c");
            psi.ArgumentList.Add("import pathlib, sys; compile(pathlib.Path(sys.argv[1]).read_text(encoding='utf-8-sig'), sys.argv[1], 'exec')");
            psi.ArgumentList.Add(scriptPath);

            using var process = Process.Start(psi) ?? throw new InvalidOperationException($"Failed to start {pythonExe}");
            process.OutputDataReceived += (_, e) => { if (e.Data is not null) output.AppendLine(e.Data); };
            process.ErrorDataReceived += (_, e) => { if (e.Data is not null) output.AppendLine(e.Data); };
            process.BeginOutputReadLine();
            process.BeginErrorReadLine();
            if (!process.WaitForExit(TimeSpan.FromSeconds(30)))
            {
                timedOut = true;
                try
                {
                    process.Kill(entireProcessTree: true);
                }
                catch
                {
                    // Best effort cleanup after a syntax-check timeout.
                }
            }
            else
            {
                process.WaitForExit();
                exitCode = process.ExitCode;
            }
        }
        catch (Exception ex)
        {
            output.AppendLine(ex.ToString());
        }

        Directory.CreateDirectory(Path.GetDirectoryName(logPath) ?? StateRoot());
        File.WriteAllText(logPath, output.ToString(), Encoding.UTF8);
        var passed = !timedOut && exitCode == 0;
        var check = new JsonObject
        {
            ["label"] = label,
            ["status"] = passed ? "passed" : "failed",
            ["passed"] = passed,
            ["python_executable"] = pythonExe,
            ["script_path"] = scriptPath,
            ["script_exists"] = scriptExists,
            ["exit_code"] = exitCode,
            ["timed_out"] = timedOut,
            ["log_path"] = logPath
        };
        var text = output.ToString().Trim();
        if (!string.IsNullOrWhiteSpace(text))
        {
            check["output_tail"] = LastChars(text, 4000);
        }
        return check;
    }

    private static bool PythonSyntaxChecksPassed(JsonArray checks)
        => checks.OfType<JsonObject>().All(PythonSyntaxCheckPassed);

    private static bool PythonSyntaxCheckPassed(JsonObject check)
        => (bool?)check["passed"] == true
           && string.Equals((string?)check["status"], "passed", StringComparison.OrdinalIgnoreCase);

    private static string LastChars(string value, int maxChars)
    {
        if (string.IsNullOrEmpty(value) || value.Length <= maxChars)
        {
            return value;
        }
        return value[^maxChars..];
    }

    private static void UpsertIniSection(string path, string section, IReadOnlyList<(string Key, string Value)> values)
    {
        var lines = File.Exists(path)
            ? File.ReadAllLines(path, Encoding.UTF8).ToList()
            : [];
        var valueLines = values.Select(value => $"{value.Key}={value.Value}").ToList();
        var sectionIndex = lines.FindIndex(line => string.Equals(line.Trim(), section, StringComparison.OrdinalIgnoreCase));
        if (sectionIndex < 0)
        {
            if (lines.Count > 0 && !string.IsNullOrWhiteSpace(lines[^1]))
            {
                lines.Add("");
            }
            lines.Add(section);
            lines.AddRange(valueLines);
            WriteAllLinesIfChanged(path, lines);
            return;
        }

        var endIndex = sectionIndex + 1;
        while (endIndex < lines.Count && !IsIniSectionHeader(lines[endIndex]))
        {
            endIndex++;
        }

        var changed = false;
        var insertionIndex = sectionIndex + 1;
        foreach (var value in values)
        {
            var expectedLine = $"{value.Key}={value.Value}";
            var matchingIndexes = Enumerable.Range(sectionIndex + 1, endIndex - sectionIndex - 1)
                .Where(index => string.Equals(GetIniKey(lines[index]), value.Key, StringComparison.OrdinalIgnoreCase))
                .ToList();
            if (matchingIndexes.Count == 0)
            {
                lines.Insert(insertionIndex, expectedLine);
                insertionIndex++;
                endIndex++;
                changed = true;
                continue;
            }

            var firstIndex = matchingIndexes[0];
            if (!string.Equals(lines[firstIndex].Trim(), expectedLine, StringComparison.OrdinalIgnoreCase))
            {
                lines[firstIndex] = expectedLine;
                changed = true;
            }

            for (var i = matchingIndexes.Count - 1; i >= 1; i--)
            {
                lines.RemoveAt(matchingIndexes[i]);
                endIndex--;
                changed = true;
            }
        }

        if (changed)
        {
            WriteAllLinesIfChanged(path, lines);
        }
    }

    private static void UpsertIniArrayValue(string path, string section, string key, string value)
    {
        var lines = File.Exists(path)
            ? File.ReadAllLines(path, Encoding.UTF8).ToList()
            : [];
        var sectionIndex = lines.FindIndex(line => string.Equals(line.Trim(), section, StringComparison.OrdinalIgnoreCase));
        if (sectionIndex < 0)
        {
            if (lines.Count > 0 && !string.IsNullOrWhiteSpace(lines[^1]))
            {
                lines.Add("");
            }
            lines.Add(section);
            lines.Add($"{key}={value}");
            WriteAllLinesIfChanged(path, lines);
            return;
        }

        var endIndex = sectionIndex + 1;
        while (endIndex < lines.Count && !IsIniSectionHeader(lines[endIndex]))
        {
            endIndex++;
        }

        var lineToAdd = $"{key}={value}";
        var matchingIndexes = Enumerable.Range(sectionIndex + 1, endIndex - sectionIndex - 1)
            .Where(index => string.Equals(lines[index].Trim(), lineToAdd, StringComparison.OrdinalIgnoreCase))
            .ToList();
        for (var i = matchingIndexes.Count - 1; i >= 1; i--)
        {
            lines.RemoveAt(matchingIndexes[i]);
            endIndex--;
        }
        if (matchingIndexes.Count == 0)
        {
            lines.Insert(sectionIndex + 1, lineToAdd);
        }
        if (matchingIndexes.Count != 1)
        {
            WriteAllLinesIfChanged(path, lines);
        }
    }

    private static void RemoveIniArrayValue(string path, string section, string key, string value)
    {
        if (!File.Exists(path))
        {
            return;
        }

        var lines = File.ReadAllLines(path, Encoding.UTF8).ToList();
        var sectionIndex = lines.FindIndex(line => string.Equals(line.Trim(), section, StringComparison.OrdinalIgnoreCase));
        if (sectionIndex < 0)
        {
            return;
        }

        var endIndex = sectionIndex + 1;
        while (endIndex < lines.Count && !IsIniSectionHeader(lines[endIndex]))
        {
            endIndex++;
        }

        var lineToRemove = $"{key}={value}";
        var removed = false;
        for (var index = endIndex - 1; index > sectionIndex; index--)
        {
            if (string.Equals(lines[index].Trim(), lineToRemove, StringComparison.OrdinalIgnoreCase))
            {
                lines.RemoveAt(index);
                removed = true;
            }
        }

        if (removed)
        {
            WriteAllLinesIfChanged(path, lines);
        }
    }

    private static void WriteAllLinesIfChanged(string path, IReadOnlyList<string> lines)
    {
        var text = string.Join(Environment.NewLine, lines) + Environment.NewLine;
        if (File.Exists(path) && string.Equals(File.ReadAllText(path, Encoding.UTF8), text, StringComparison.Ordinal))
        {
            return;
        }
        File.WriteAllText(path, text, Encoding.UTF8);
    }

    private static string ToUnrealConfigPath(string path)
        => Path.GetFullPath(path).Replace('\\', '/');

    private static string BuildUefnManualBridgeStartCommand(JsonObject config)
    {
        var contentPath = (string?)config["uefnContentPath"] ?? "";
        var pythonDir = string.IsNullOrWhiteSpace(contentPath)
            ? "<UEFN Content>/Python"
            : ToUnrealConfigPath(Path.Combine(contentPath, "Python"));
        var escapedPythonDir = pythonDir.Replace("\"", "\\\"", StringComparison.Ordinal);
        return $"import os, sys; os.environ[\"CODEX_UEFN_VERIFY_BRIDGE_ACTIVATION_SOURCE\"] = \"manual_console\"; sys.path.insert(0, r\"{escapedPythonDir}\"); import codex_uefn_verify_bridge; codex_uefn_verify_bridge.bootstrap(\"manual_console\")";
    }

    private static string BuildUefnManualBridgeScriptPath(JsonObject config)
    {
        var contentPath = (string?)config["uefnContentPath"] ?? "";
        return string.IsNullOrWhiteSpace(contentPath)
            ? ""
            : Path.Combine(contentPath, "Python", "codex_uefn_verify_manual.py");
    }

    private static string BuildUefnManualBridgePythonConsoleCommand(JsonObject config)
    {
        var scriptPath = BuildUefnManualBridgeScriptPath(config);
        if (string.IsNullOrWhiteSpace(scriptPath))
        {
            return BuildUefnManualBridgeStartCommand(config);
        }

        var escapedScriptPath = ToUnrealConfigPath(scriptPath).Replace("\"", "\\\"", StringComparison.Ordinal);
        return $"exec(open(r\"{escapedScriptPath}\", \"r\", encoding=\"utf-8\").read())";
    }

    private static string BuildUefnManualBridgeUnrealConsoleCommand(JsonObject config)
    {
        var scriptPath = BuildUefnManualBridgeScriptPath(config);
        var unrealScriptPath = string.IsNullOrWhiteSpace(scriptPath)
            ? "<UEFN Content>/Python/codex_uefn_verify_manual.py"
            : ToUnrealConfigPath(scriptPath);
        return $"py \"{unrealScriptPath.Replace("\"", "\\\"", StringComparison.Ordinal)}\"";
    }

    private static string BuildUefnPythonActivationProbeScriptPath(JsonObject config)
    {
        var contentPath = (string?)config["uefnContentPath"] ?? "";
        return string.IsNullOrWhiteSpace(contentPath)
            ? ""
            : Path.Combine(contentPath, "Python", "codex_uefn_python_probe.py");
    }

    private static string BuildUefnPythonActivationProbeStatusPath(JsonObject config)
    {
        var contentPath = (string?)config["uefnContentPath"] ?? "";
        return string.IsNullOrWhiteSpace(contentPath)
            ? ""
            : Path.Combine(contentPath, "Python", "codex_uefn_python_probe_status.json");
    }

    private static string BuildUefnPythonActivationProbePythonConsoleCommand(JsonObject config)
    {
        var scriptPath = BuildUefnPythonActivationProbeScriptPath(config);
        if (string.IsNullOrWhiteSpace(scriptPath))
        {
            return "";
        }

        var escapedScriptPath = ToUnrealConfigPath(scriptPath).Replace("\"", "\\\"", StringComparison.Ordinal);
        return $"exec(open(r\"{escapedScriptPath}\", \"r\", encoding=\"utf-8\").read())";
    }

    private static string BuildUefnPythonActivationProbeUnrealConsoleCommand(JsonObject config)
    {
        var scriptPath = BuildUefnPythonActivationProbeScriptPath(config);
        var unrealScriptPath = string.IsNullOrWhiteSpace(scriptPath)
            ? "<UEFN Content>/Python/codex_uefn_python_probe.py"
            : ToUnrealConfigPath(scriptPath);
        return $"py \"{unrealScriptPath.Replace("\"", "\\\"", StringComparison.Ordinal)}\"";
    }

    private static string BuildUefnBridgePackageInitPath(JsonObject config)
    {
        var contentPath = (string?)config["uefnContentPath"] ?? "";
        return string.IsNullOrWhiteSpace(contentPath)
            ? ""
            : Path.Combine(contentPath, "Python", "codex_uefn_verify", "__init__.py");
    }

    private static string BuildUefnPackageBridgePythonConsoleCommand(JsonObject config)
    {
        var contentPath = (string?)config["uefnContentPath"] ?? "";
        var pythonDir = string.IsNullOrWhiteSpace(contentPath)
            ? "<UEFN Content>/Python"
            : ToUnrealConfigPath(Path.Combine(contentPath, "Python"));
        var escapedPythonDir = pythonDir.Replace("\"", "\\\"", StringComparison.Ordinal);
        return $"import sys; p=r\"{escapedPythonDir}\"; sys.path.insert(0,p) if p not in sys.path else None; import codex_uefn_verify as cv; cv.register()";
    }

    private static string BuildUefnHttpBridgeScriptPath(JsonObject config)
    {
        var contentPath = (string?)config["uefnContentPath"] ?? "";
        return string.IsNullOrWhiteSpace(contentPath)
            ? ""
            : Path.Combine(contentPath, "Python", "codex_uefn_verify_http_bridge.py");
    }

    private static string BuildUefnHttpBridgeStatusPath(JsonObject config)
    {
        var contentPath = (string?)config["uefnContentPath"] ?? "";
        return string.IsNullOrWhiteSpace(contentPath)
            ? ""
            : Path.Combine(contentPath, "Python", "codex_uefn_verify_http_bridge_status.json");
    }

    private static string BuildUefnHttpBridgeStartCommand(JsonObject config)
    {
        var contentPath = (string?)config["uefnContentPath"] ?? "";
        var pythonDir = string.IsNullOrWhiteSpace(contentPath)
            ? "<UEFN Content>/Python"
            : ToUnrealConfigPath(Path.Combine(contentPath, "Python"));
        var escapedPythonDir = pythonDir.Replace("\"", "\\\"", StringComparison.Ordinal);
        return $"import sys; p=r\"{escapedPythonDir}\"; sys.path.insert(0,p) if p not in sys.path else None; import codex_uefn_verify_http_bridge as b; b.start(); b.status()";
    }

    private static string BuildUefnHttpBridgePythonConsoleCommand(JsonObject config)
        => BuildUefnHttpBridgeStartCommand(config);

    private static string BuildUefnHttpBridgeUnrealConsoleCommand(JsonObject config)
    {
        var scriptPath = BuildUefnHttpBridgeScriptPath(config);
        var unrealScriptPath = string.IsNullOrWhiteSpace(scriptPath)
            ? "<UEFN Content>/Python/codex_uefn_verify_http_bridge.py"
            : ToUnrealConfigPath(scriptPath);
        return $"py \"{unrealScriptPath.Replace("\"", "\\\"", StringComparison.Ordinal)}\"";
    }

    private static JsonObject BuildUefnBridgeOperatorActivationGuidance(JsonObject config)
    {
        var pythonDir = (string?)config["uefnContentPath"] is { Length: > 0 } contentPath
            ? ToUnrealConfigPath(Path.Combine(contentPath, "Python"))
            : "<UEFN Content>/Python";

        return new JsonObject
        {
            ["purpose"] = "Prevent false UEFN bridge activation attempts by separating Python-console commands from UE/Cmd console commands.",
            ["required_runtime_mode"] = "live_loaded_uefn_editor_python_bridge",
            ["python_console_input_mode_required"] = true,
            ["python_console_input_mode"] = "Output Log or console executor must be switched to Python mode before running *PythonConsoleCommand values.",
            ["cmd_console_input_mode"] = "Use only *UnrealConsoleCommand values in the default Cmd/UE console mode; prior Cmd-mode UI paste attempts are not evidence that Python-mode commands failed.",
            ["tools_enable_python_is_sufficient"] = false,
            ["visible_output_log_is_sufficient"] = false,
            ["settings_level_python_is_sufficient"] = false,
            ["probe_is_full_package_load_verification"] = false,
            ["python_activation_probe_python_console_command"] = BuildUefnPythonActivationProbePythonConsoleCommand(config),
            ["python_activation_probe_unreal_console_command"] = BuildUefnPythonActivationProbeUnrealConsoleCommand(config),
            ["python_activation_probe_status_path"] = BuildUefnPythonActivationProbeStatusPath(config),
            ["success_requires"] = new JsonArray
            {
                "Python interpreter initialization evidence in the live UEFN log",
                "a running Codex HTTP bridge listener or Codex bridge status file",
                "a completed matching pending bridge report",
                "or a UEFN-owned Python remote-execution node/socket"
            },
            ["preferred_activation_sequence"] = new JsonArray
            {
                "Open the configured UEFN project normally.",
                "Open Output Log or another in-editor Python command surface.",
                "Run pythonActivationProbePythonConsoleCommand first when the command surface is uncertain; a current-session probe status proves Python input reached the editor before the full bridge is attempted.",
                "If an executor dropdown is present, select Python before pasting httpBridgePythonConsoleCommand or packageBridgePythonConsoleCommand.",
                "If the surface is the default Cmd/UE console, paste httpBridgeUnrealConsoleCommand or manualBridgeUnrealConsoleCommand instead.",
                "Rerun uefn-readiness, then verify-uefn --runtime http-bridge or pending-status."
            },
            ["content_python_path"] = pythonDir,
            ["notes"] = new JsonArray
            {
                "Working open-source UEFN bridge projects use a live in-editor Python/package/import surface; they do not bypass interpreter initialization.",
                "A checked Tools > Enable Python menu item is treated as settings-level evidence only until one of the success signals appears.",
                "Do not repeat fresh UEFN launch, commandlet, editor-script, or ExecCmds probes as production verification paths without explicit diagnostic opt-in."
            }
        };
    }

    private static bool IsIniSectionHeader(string line)
    {
        var trimmed = line.Trim();
        return trimmed.StartsWith("[", StringComparison.Ordinal) && trimmed.EndsWith("]", StringComparison.Ordinal);
    }

    private static string GetIniKey(string line)
    {
        var trimmed = line.Trim();
        if (trimmed.StartsWith("#", StringComparison.Ordinal) || trimmed.StartsWith(";", StringComparison.Ordinal))
        {
            return "";
        }
        var equalsIndex = trimmed.IndexOf('=');
        return equalsIndex <= 0 ? "" : trimmed[..equalsIndex].Trim();
    }

    private static int InstallPlugin(Dictionary<string, List<string>> options)
    {
        var config = LoadConfig();
        var sandboxRoot = (string?)config["sandboxRoot"] ?? throw new InvalidOperationException("config.sandboxRoot is missing");
        var sandboxProject = (string?)config["sandboxProject"] ?? throw new InvalidOperationException("config.sandboxProject is missing");
        var source = Path.Combine(WorkspaceRoot(), "unreal", "CodexAssetAutomation");
        var destination = Path.Combine(sandboxRoot, "Plugins", "CodexAssetAutomation");
        if (!Directory.Exists(source))
        {
            return Fail($"Workspace plugin source not found: {source}");
        }

        CopyDirectory(source, destination, overwrite: true, excludedDirectoryNames: ["Binaries", "Intermediate", ".vs"]);
        EnablePluginInProject(sandboxProject, "CodexAssetAutomation");
        EnablePluginInProject(sandboxProject, "PythonScriptPlugin");
        EnablePluginInProject(sandboxProject, "EditorScriptingUtilities");
        Console.WriteLine($"Installed plugin source to {destination}");
        return 0;
    }

    private static void CopyDirectory(string source, string destination, bool overwrite, HashSet<string> excludedDirectoryNames)
    {
        Directory.CreateDirectory(destination);
        foreach (var directory in Directory.EnumerateDirectories(source, "*", SearchOption.AllDirectories))
        {
            var name = Path.GetFileName(directory);
            if (excludedDirectoryNames.Contains(name))
            {
                continue;
            }
            var relative = Path.GetRelativePath(source, directory);
            if (relative.Split(Path.DirectorySeparatorChar, Path.AltDirectorySeparatorChar).Any(excludedDirectoryNames.Contains))
            {
                continue;
            }
            Directory.CreateDirectory(Path.Combine(destination, relative));
        }

        foreach (var file in Directory.EnumerateFiles(source, "*", SearchOption.AllDirectories))
        {
            var relative = Path.GetRelativePath(source, file);
            if (relative.Split(Path.DirectorySeparatorChar, Path.AltDirectorySeparatorChar).Any(excludedDirectoryNames.Contains))
            {
                continue;
            }
            var target = Path.Combine(destination, relative);
            Directory.CreateDirectory(Path.GetDirectoryName(target)!);
            File.Copy(file, target, overwrite);
        }
    }

    private static void EnablePluginInProject(string uprojectPath, string pluginName)
    {
        var root = JsonNode.Parse(File.ReadAllText(uprojectPath))!.AsObject();
        var plugins = root["Plugins"] as JsonArray ?? new JsonArray();
        root["Plugins"] = plugins;

        foreach (var node in plugins.OfType<JsonObject>())
        {
            if (string.Equals((string?)node["Name"], pluginName, StringComparison.OrdinalIgnoreCase))
            {
                node["Enabled"] = true;
                File.WriteAllText(uprojectPath, root.ToJsonString(JsonOptions));
                return;
            }
        }

        plugins.Add(new JsonObject
        {
            ["Name"] = pluginName,
            ["Enabled"] = true,
            ["TargetAllowList"] = new JsonArray("Editor")
        });
        File.WriteAllText(uprojectPath, root.ToJsonString(JsonOptions));
    }

    private static int BuildPlugin(Dictionary<string, List<string>> options)
    {
        var config = LoadConfig();
        var sandboxProject = (string?)config["sandboxProject"] ?? throw new InvalidOperationException("config.sandboxProject is missing");
        var engineRoot = (string?)config["engineRoot"] ?? throw new InvalidOperationException("config.engineRoot is missing");
        var buildBat = Path.Combine(engineRoot, "Build", "BatchFiles", "Build.bat");
        if (!File.Exists(buildBat))
        {
            return Fail($"Build.bat not found: {buildBat}");
        }

        return RunProcess(buildBat, ["UnrealEditor", "Win64", "Development", $"-Project={sandboxProject}", "-WaitMutex", "-NoHotReload", "-NoLiveCoding", "-NoHotReloadFromIDE"], Path.GetDirectoryName(sandboxProject)!);
    }

    private static int RunAssetMode(string mode, Dictionary<string, List<string>> options)
    {
        var assets = CollectAssets(options);
        if (assets.Count == 0)
        {
            return Fail("At least one --asset is required.");
        }

        var request = BaseRequest(options);
        request["assets"] = new JsonArray(assets.Select(x => JsonValue.Create(x)).ToArray());
        if (mode.Equals("Observe", StringComparison.OrdinalIgnoreCase))
        {
            var id = $"{DateTimeOffset.UtcNow:yyyyMMddHHmmss}-{Guid.NewGuid():N}"[..24];
            var outputDir = Path.Combine(StateRoot(), "observations", id);
            Directory.CreateDirectory(outputDir);
            request["observation_output_dir"] = outputDir;
        }
        if (mode.Equals("Observe", StringComparison.OrdinalIgnoreCase)
            && UseLiveEditorRuntimeOption(options))
        {
            return RunLiveEditorObservation(options, request);
        }
        if (mode.Equals("Validate", StringComparison.OrdinalIgnoreCase)
            && UseLiveEditorRuntimeOption(options))
        {
            return RunLiveEditorValidation(options, request);
        }
        return RunCommandletMode(mode, options, request);
    }

    private static bool UseLiveEditorRuntimeOption(Dictionary<string, List<string>> options)
    {
        var runtime = Get(options, "runtime");
        return string.Equals(runtime, "editor", StringComparison.OrdinalIgnoreCase)
            || string.Equals(runtime, "live", StringComparison.OrdinalIgnoreCase)
            || string.Equals(runtime, "live-editor", StringComparison.OrdinalIgnoreCase);
    }

    private static List<string> CollectAssets(Dictionary<string, List<string>> options)
    {
        var assets = new List<string>();
        assets.AddRange(GetMany(options, "asset"));
        foreach (var group in GetMany(options, "assets"))
        {
            assets.AddRange(group.Split(',', StringSplitOptions.RemoveEmptyEntries | StringSplitOptions.TrimEntries));
        }
        return assets.Distinct(StringComparer.OrdinalIgnoreCase).ToList();
    }

    private static JsonObject BaseRequest(Dictionary<string, List<string>> options)
    {
        var config = LoadConfig();
        var conflict = Get(options, "conflict") ?? "skip";
        if (conflict is not ("skip" or "overwrite"))
        {
            throw new InvalidOperationException("--conflict must be 'skip' or 'overwrite'.");
        }

        return new JsonObject
        {
            ["schemaVersion"] = "1.0.0",
            ["createdUtc"] = DateTimeOffset.UtcNow.ToString("O"),
            ["destination_content_path"] = (string?)config["uefnContentPath"],
            ["conflict_policy"] = conflict
        };
    }

    private static int RunCommandletMode(string mode, Dictionary<string, List<string>> options, JsonObject? request = null)
    {
        return RunCommandletModeWithReport(mode, options, request).ExitCode;
    }

    private static ToolReportRun RunCommandletModeWithReport(string mode, Dictionary<string, List<string>> options, JsonObject? request = null)
    {
        var config = LoadConfig();
        var id = $"{DateTimeOffset.UtcNow:yyyyMMddHHmmss}-{Guid.NewGuid():N}"[..24];
        var requestPath = Path.Combine(StateRoot(), "requests", $"{mode}-{id}.json");
        var outPath = Path.Combine(StateRoot(), "reports", $"{mode}-{id}.json");
        if (request is not null)
        {
            SaveJson(requestPath, request);
        }

        var exit = RunUnrealCommandlet(config, mode, request is null ? null : requestPath, outPath, CommandletTimeoutSeconds(options));
        var normalizedExit = exit;
        JsonObject? report = null;
        if (File.Exists(outPath))
        {
            Console.WriteLine(outPath);
            if (exit == 0)
            {
                report = JsonNode.Parse(File.ReadAllText(outPath))?.AsObject();
                if (string.Equals((string?)report?["status"], "failed", StringComparison.OrdinalIgnoreCase))
                {
                    normalizedExit = 1;
                }
                if (mode.Equals("Validate", StringComparison.OrdinalIgnoreCase)
                    && !string.Equals((string?)report?["status"], "passed", StringComparison.OrdinalIgnoreCase))
                {
                    normalizedExit = 1;
                }
            }
        }
        return new ToolReportRun(normalizedExit, requestPath, outPath, "", report);
    }

    private static int PlanExport(Dictionary<string, List<string>> options)
    {
        var assets = CollectAssets(options);
        if (assets.Count == 0)
        {
            return Fail("At least one --asset is required.");
        }

        var config = LoadConfig();
        var request = BaseRequest(options);
        request["assets"] = new JsonArray(assets.Select(x => JsonValue.Create(x)).ToArray());

        var id = $"{DateTimeOffset.UtcNow:yyyyMMddHHmmss}-{Guid.NewGuid():N}"[..24];
        var requestPath = Path.Combine(StateRoot(), "requests", $"PlanExport-{id}.json");
        var reportPath = Path.Combine(StateRoot(), "reports", $"PlanExport-{id}.json");
        SaveJson(requestPath, request);

        var exit = RunUnrealCommandlet(config, "PlanExport", requestPath, reportPath, CommandletTimeoutSeconds(options));
        if (exit != 0)
        {
            return exit;
        }

        var plan = JsonNode.Parse(File.ReadAllText(reportPath))!.AsObject();
        if (string.Equals(Get(options, "runtime"), "editor", StringComparison.OrdinalIgnoreCase))
        {
            ApplyLiveEditorValidationToPlan(options, request, plan);
        }
        ApplyImportedAssetProvenanceToPlan(plan);
        plan["uefn_project_verification"] = BuildUefnProjectVerificationBoundary(config);
        plan["uefn_publish_validation"] = BuildUefnPublishValidationBoundary(config);
        plan["publish_ready"] = false;
        plan["publish_status"] = "out_of_scope";
        SaveJson(reportPath, plan);
        var packet = new JsonObject
        {
            ["schemaVersion"] = "1.0.0",
            ["packetId"] = id,
            ["createdUtc"] = DateTimeOffset.UtcNow.ToString("O"),
            ["request"] = request.DeepClone(),
            ["planReportPath"] = reportPath,
            ["plan"] = plan,
            ["hostEvidence"] = BuildHostEvidence(plan, (string?)config["uefnContentPath"] ?? ""),
            ["approval"] = null
        };
        packet["packetHash"] = HashPacketForApproval(packet);

        var packetPath = Path.Combine(StateRoot(), "packets", $"{id}.json");
        SaveJson(packetPath, packet);
        Console.WriteLine(packetPath);
        return 0;
    }

    private static void ApplyLiveEditorValidationToPlan(Dictionary<string, List<string>> options, JsonObject request, JsonObject plan)
    {
        var commandletValidation = plan["validation"]?.DeepClone().AsObject();
        if (commandletValidation is null)
        {
            plan["validation_runtime_resolution"] = new JsonObject
            {
                ["runtime"] = "live_unreal_editor_python",
                ["status"] = "not_applied",
                ["reason"] = "Commandlet plan did not include a validation object to compare against."
            };
            return;
        }

        var liveRun = RunLiveEditorValidationReport(options, request.DeepClone().AsObject());
        var resolution = new JsonObject
        {
            ["runtime"] = "live_unreal_editor_python",
            ["status"] = "not_applied",
            ["liveValidationExitCode"] = liveRun.ExitCode,
            ["liveValidationRequestPath"] = liveRun.RequestPath,
            ["liveValidationReportPath"] = liveRun.ReportPath,
            ["commandletValidationStatus"] = (string?)commandletValidation["status"] ?? "unknown"
        };

        if (liveRun.Report is null)
        {
            resolution["reason"] = "Live editor validation did not produce a readable report.";
            plan["validation_runtime_resolution"] = resolution;
            return;
        }

        if (TryBuildLiveEditorValidationOverride(request, commandletValidation, liveRun.Report, liveRun.ReportPath, out var effectiveValidation, out var validationOverride, out var reason))
        {
            plan["commandlet_validation_baseline"] = commandletValidation;
            plan["validation"] = effectiveValidation;
            plan["validation_override"] = validationOverride;
            resolution["status"] = "applied";
            resolution["reason"] = reason;
            RecomputePlanReadiness(plan);
        }
        else
        {
            resolution["reason"] = reason;
        }

        plan["validation_runtime_resolution"] = resolution;
    }

    private static bool TryBuildLiveEditorValidationOverride(
        JsonObject request,
        JsonObject commandletValidation,
        JsonObject liveValidation,
        string liveValidationReportPath,
        out JsonObject effectiveValidation,
        out JsonObject validationOverride,
        out string reason)
    {
        effectiveValidation = new JsonObject();
        validationOverride = new JsonObject();
        reason = "";

        if (!string.Equals((string?)liveValidation["status"], "passed", StringComparison.OrdinalIgnoreCase)
            || (bool?)liveValidation["ready"] != true
            || JsonNumberOrZero(liveValidation, "error_count") > 0
            || JsonNumberOrZero(liveValidation, "waiver_required_count") > 0)
        {
            reason = "Live editor validation did not pass cleanly.";
            return false;
        }

        if ((bool?)liveValidation["unknown_is_pass"] != false)
        {
            reason = "Live editor validation did not explicitly preserve unknown_is_pass=false.";
            return false;
        }

        var missingAssets = RequestedAssetsMissingFromLiveValidation(request, liveValidation);
        if (missingAssets.Count > 0)
        {
            reason = "Live editor validation did not cover every requested asset: " + string.Join(", ", missingAssets);
            return false;
        }

        var blockingCommandletIssues = CollectIssues(commandletValidation)
            .Where(x => x.Severity.Equals("error", StringComparison.OrdinalIgnoreCase)
                || x.Severity.Equals("waiver_required", StringComparison.OrdinalIgnoreCase))
            .ToList();
        var hasMaterialGraphBlindSpot = blockingCommandletIssues.Any(x => x.Code.Equals("material.graph_empty", StringComparison.OrdinalIgnoreCase));
        var hasMaterialFunctionCommandletGraphBlindSpot = blockingCommandletIssues.Any(x => IsMaterialFunctionCommandletGraphBlindSpotCode(x.Code));
        var hasNiagaraEmitterHandleBlindSpot = blockingCommandletIssues.Any(x => x.Code.Equals("niagara.emitter_handles_empty_with_inner_emitters", StringComparison.OrdinalIgnoreCase));
        var disallowed = blockingCommandletIssues
            .Where(x => !IsAllowedLiveEditorValidationOverrideCode(x.Code, hasMaterialGraphBlindSpot, hasMaterialFunctionCommandletGraphBlindSpot, hasNiagaraEmitterHandleBlindSpot))
            .Select(x => $"{x.Severity}:{x.Code}")
            .Distinct(StringComparer.OrdinalIgnoreCase)
            .ToList();
        if (disallowed.Count > 0)
        {
            reason = "Commandlet validation had blocking issues outside the known UE 5.7 material graph, material-function graph, and Niagara live-editor emitter-handle commandlet blind spots: " + string.Join(", ", disallowed);
            return false;
        }

        effectiveValidation = liveValidation.DeepClone().AsObject();
        CopyValidationPackageArrays(commandletValidation, effectiveValidation);
        effectiveValidation["runtime"] = "live_unreal_editor_python";
        effectiveValidation["validation_report_path"] = liveValidationReportPath;
        effectiveValidation["dependency_source"] = "commandlet_plan_validation";
        effectiveValidation["commandlet_validation_overridden"] = blockingCommandletIssues.Count > 0;
        effectiveValidation["accepted_commandlet_blocking_issue_codes"] = new JsonArray(
            blockingCommandletIssues.Select(x => JsonValue.Create(x.Code)).ToArray());

        reason = blockingCommandletIssues.Count > 0
            ? BuildLiveEditorValidationOverrideReason(hasMaterialGraphBlindSpot, hasMaterialFunctionCommandletGraphBlindSpot, hasNiagaraEmitterHandleBlindSpot)
            : "Applied live editor validation because the plan explicitly requested --runtime editor.";

        validationOverride = new JsonObject
        {
            ["schemaVersion"] = "1.0.0",
            ["status"] = "accepted",
            ["runtime"] = "live_unreal_editor_python",
            ["reason"] = reason,
            ["liveValidationReportPath"] = liveValidationReportPath,
            ["commandletValidationStatus"] = (string?)commandletValidation["status"] ?? "unknown",
            ["acceptedCommandletBlockingIssueCodes"] = new JsonArray(
                blockingCommandletIssues.Select(x => JsonValue.Create(x.Code)).ToArray()),
            ["validation"] = effectiveValidation.DeepClone()
        };
        return true;
    }

    private static string BuildLiveEditorValidationOverrideReason(
        bool hasMaterialGraphBlindSpot,
        bool hasMaterialFunctionCommandletGraphBlindSpot,
        bool hasNiagaraEmitterHandleBlindSpot)
    {
        var blindSpots = new List<string>();
        if (hasMaterialGraphBlindSpot)
        {
            blindSpots.Add("material.graph_empty editor-only graph visibility");
        }
        if (hasMaterialFunctionCommandletGraphBlindSpot)
        {
            blindSpots.Add("material_function editor graph extraction");
        }
        if (hasNiagaraEmitterHandleBlindSpot)
        {
            blindSpots.Add("Niagara live-editor stateless-emitter handle visibility");
        }

        if (blindSpots.Count == 0)
        {
            return "Applied live editor validation because the plan explicitly requested --runtime editor.";
        }

        return "Applied live editor validation because commandlet validation only failed on documented UE 5.7 commandlet blind spots: "
            + string.Join("; ", blindSpots)
            + ", plus their direct commandlet-only follow-on validation codes.";
    }

    private static bool IsAllowedLiveEditorValidationOverrideCode(
        string code,
        bool hasMaterialGraphBlindSpot,
        bool hasMaterialFunctionCommandletGraphBlindSpot,
        bool hasNiagaraEmitterHandleBlindSpot)
    {
        if (code.Equals("material.graph_empty", StringComparison.OrdinalIgnoreCase))
        {
            return true;
        }

        if (IsMaterialFunctionCommandletGraphBlindSpotCode(code))
        {
            return true;
        }

        if (code.Equals("niagara.emitter_handles_empty_with_inner_emitters", StringComparison.OrdinalIgnoreCase))
        {
            return true;
        }

        return (hasMaterialGraphBlindSpot
                && (code.Equals("material.compile_status", StringComparison.OrdinalIgnoreCase)
                    || code.Equals("validation.unknown_fields", StringComparison.OrdinalIgnoreCase)))
            || (hasMaterialFunctionCommandletGraphBlindSpot
                && (code.Equals("material_function.validation_status", StringComparison.OrdinalIgnoreCase)
                    || code.Equals("material_function.output_missing", StringComparison.OrdinalIgnoreCase)
                    || code.Equals("material_function.layer_blend_inputs_missing", StringComparison.OrdinalIgnoreCase)
                    || code.Equals("validation.failed_fields", StringComparison.OrdinalIgnoreCase)))
            || (hasNiagaraEmitterHandleBlindSpot
                && code.Equals("validation.failed_fields", StringComparison.OrdinalIgnoreCase));
    }

    private static bool IsMaterialFunctionCommandletGraphBlindSpotCode(string code)
    {
        return code.Equals("material_function.graph_empty", StringComparison.OrdinalIgnoreCase)
            || code.Equals("material_function.graph_unavailable", StringComparison.OrdinalIgnoreCase)
            || code.Equals("material_function.graph_missing", StringComparison.OrdinalIgnoreCase);
    }

    private static void RecomputePlanReadiness(JsonObject plan)
    {
        var validationReady = (bool?)plan["validation"]?["ready"] == true;
        var destinationExists = (bool?)plan["destination_exists"] == true;
        var ready = validationReady && destinationExists;
        plan["ready"] = ready;
        plan["status"] = ready ? "ready_for_approval" : "blocked";
    }

    private static void CopyValidationPackageArrays(JsonObject source, JsonObject destination)
    {
        foreach (var field in new[] { "root_packages", "dependency_packages", "external_dependency_packages" })
        {
            if (source[field] is JsonArray array)
            {
                destination[field] = array.DeepClone();
            }
        }
    }

    private static double JsonNumberOrZero(JsonObject obj, string key)
        => (double?)obj[key] ?? 0;

    private static List<string> RequestedAssetsMissingFromLiveValidation(JsonObject request, JsonObject liveValidation)
    {
        var requested = ((request["assets"] as JsonArray) ?? [])
            .OfType<JsonValue>()
            .Select(x => x.GetValue<string>())
            .Where(IsGameAssetPath)
            .Distinct(StringComparer.OrdinalIgnoreCase)
            .ToList();
        var readyRequested = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        foreach (var assetReport in ((liveValidation["assets"] as JsonArray) ?? []).OfType<JsonObject>())
        {
            var requestedPath = (string?)assetReport["requested_path"] ?? "";
            if (IsGameAssetPath(requestedPath) && (bool?)assetReport["ready"] == true)
            {
                readyRequested.Add(requestedPath);
            }
        }

        return requested.Where(x => !readyRequested.Contains(x)).ToList();
    }

    private static List<(string Severity, string Code)> CollectIssues(JsonNode? node)
    {
        var issues = new List<(string Severity, string Code)>();
        Walk(node);
        return issues;

        void Walk(JsonNode? current)
        {
            switch (current)
            {
                case JsonObject obj:
                    var severity = (string?)obj["severity"];
                    var code = (string?)obj["code"];
                    if (!string.IsNullOrWhiteSpace(severity) && !string.IsNullOrWhiteSpace(code))
                    {
                        issues.Add((severity, code));
                    }
                    foreach (var value in obj.Select(x => x.Value))
                    {
                        Walk(value);
                    }
                    break;
                case JsonArray array:
                    foreach (var value in array)
                    {
                        Walk(value);
                    }
                    break;
            }
        }
    }

    private static int ImportAssetFiles(Dictionary<string, List<string>> options)
    {
        var files = GetMany(options, "file").Select(Path.GetFullPath).Distinct(StringComparer.OrdinalIgnoreCase).ToList();
        if (files.Count == 0)
        {
            return Fail("At least one --file is required.");
        }

        var destinationPath = Get(options, "dest") ?? Get(options, "destination");
        if (string.IsNullOrWhiteSpace(destinationPath) || !destinationPath.StartsWith("/Game/", StringComparison.Ordinal))
        {
            return Fail("--dest must be a /Game/... sandbox content path.");
        }

        var importKind = Get(options, "kind") ?? Get(options, "import-kind") ?? Get(options, "type") ?? "auto";
        var skeletonAsset = Get(options, "skeleton") ?? Get(options, "skeleton-asset");
        var imports = new JsonArray();
        foreach (var file in files)
        {
            if (!File.Exists(file))
            {
                return Fail($"Import file not found: {file}");
            }

            var hash = Sha256File(file);
            var metadataPath = Path.Combine(StateRoot(), "quarantine", hash, "metadata.json");
            if (!File.Exists(metadataPath))
            {
                return Fail($"File must be quarantined before import: {file}. Run 'quarantine add --file <path>' first.");
            }

            var metadata = JsonNode.Parse(File.ReadAllText(metadataPath))!.AsObject();
            var gateErrors = ValidateQuarantineMetadataForImport(metadata, file, hash);
            if (gateErrors.Count > 0)
            {
                return WriteQuarantineImportPreflightFailure(file, hash, metadataPath, metadata, gateErrors, destinationPath, importKind, skeletonAsset, Has(options, "replace-existing"));
            }

            var storedFile = (string?)metadata["storedFile"];
            var sourceFile = !string.IsNullOrWhiteSpace(storedFile) && File.Exists(storedFile) ? storedFile : file;
            var importSettings = new JsonObject
            {
                ["destination_path"] = destinationPath,
                ["requested_import_kind"] = importKind,
                ["skeleton_asset"] = skeletonAsset,
                ["replace_existing"] = Has(options, "replace-existing")
            };
            AddOptionalBoolImportSetting(importSettings, options, "fbx-combine-meshes", "fbx_combine_meshes");
            AddOptionalBoolImportSetting(importSettings, options, "fbx-generate-lightmap-uvs", "fbx_generate_lightmap_uvs");
            AddOptionalBoolImportSetting(importSettings, options, "fbx-auto-generate-collision", "fbx_auto_generate_collision");
            AddOptionalBoolImportSetting(importSettings, options, "fbx-one-convex-hull-per-ucx", "fbx_one_convex_hull_per_ucx");
            AddOptionalBoolImportSetting(importSettings, options, "fbx-import-materials", "fbx_import_materials");
            AddOptionalBoolImportSetting(importSettings, options, "fbx-import-textures", "fbx_import_textures");
            AddOptionalBoolImportSetting(importSettings, options, "fbx-create-physics-asset", "fbx_create_physics_asset");

            imports.Add(new JsonObject
            {
                ["source_file"] = Path.GetFullPath(sourceFile),
                ["original_file"] = file,
                ["quarantine_id"] = hash,
                ["destination_path"] = destinationPath,
                ["import_kind"] = importKind,
                ["skeleton_asset"] = skeletonAsset,
                ["replace_existing"] = Has(options, "replace-existing"),
                ["import_settings"] = importSettings,
                ["quarantine_metadata"] = metadata.DeepClone()
            });
        }

        var request = BaseRequest(options);
        request["imports"] = imports;
        var run = RunCommandletModeWithReport("ImportAssets", options, request);
        if (run.ExitCode == 0 && run.Report is not null)
        {
            RecordImportProvenanceFromReport(run.ReportPath, run.Report);
        }
        return run.ExitCode;
    }

    private static void AddOptionalBoolImportSetting(JsonObject importSettings, Dictionary<string, List<string>> options, string optionName, string fieldName)
    {
        if (Get(options, optionName) is string value)
        {
            importSettings[fieldName] = ParseBoolOption(value, $"--{optionName}");
        }
    }

    private static string ProvenanceRoot()
    {
        var root = Path.Combine(StateRoot(), "provenance");
        Directory.CreateDirectory(root);
        return root;
    }

    private static string ProvenanceRecordPathForPackage(string packageName)
    {
        return Path.Combine(ProvenanceRoot(), $"{Sha256Text(NormalizePackageKey(packageName))}.json");
    }

    private static string NormalizePackageKey(string? packageName)
    {
        return (packageName ?? "").Trim().ToLowerInvariant();
    }

    private static void RecordImportProvenanceFromReport(string reportPath, JsonObject report)
    {
        foreach (var group in ((report["imports"] as JsonArray) ?? []).OfType<JsonObject>())
        {
            if (!string.Equals((string?)group["status"], "imported", StringComparison.OrdinalIgnoreCase))
            {
                continue;
            }

            var sourceFile = (string?)group["source_file"] ?? "";
            var originalFile = (string?)group["original_file"] ?? sourceFile;
            var quarantineId = (string?)group["quarantine_id"];
            var importMethod = (string?)group["import_method"];
            var sourceExists = File.Exists(sourceFile);
            var sourceSha256 = sourceExists ? Sha256File(sourceFile) : null;
            var quarantineMetadata = group["quarantine_metadata"]?.DeepClone();
            var importSettings = group["import_settings"]?.DeepClone();

            foreach (var importedAsset in ((group["imported_assets"] as JsonArray) ?? []).OfType<JsonObject>())
            {
                var packageName = (string?)importedAsset["package"];
                if (string.IsNullOrWhiteSpace(packageName))
                {
                    continue;
                }

                var recordPath = ProvenanceRecordPathForPackage(packageName);
                var record = new JsonObject
                {
                    ["schemaVersion"] = "1.0.0",
                    ["recordType"] = "imported_asset_provenance",
                    ["recordedUtc"] = DateTimeOffset.UtcNow.ToString("O"),
                    ["recordedBy"] = "CodexUefnTools.Cli",
                    ["package"] = packageName,
                    ["packageKey"] = NormalizePackageKey(packageName),
                    ["objectPath"] = (string?)importedAsset["object_path"],
                    ["assetClass"] = (string?)importedAsset["asset_class"],
                    ["domain"] = (string?)importedAsset["domain"],
                    ["uePackageFile"] = (string?)importedAsset["package_file"],
                    ["importReportPath"] = Path.GetFullPath(reportPath),
                    ["sourceFile"] = sourceFile,
                    ["sourceFileExists"] = sourceExists,
                    ["sourceFileSha256"] = sourceSha256,
                    ["originalFile"] = originalFile,
                    ["quarantineId"] = quarantineId,
                    ["importMethod"] = importMethod,
                    ["importGroupStatus"] = "imported",
                    ["exportEligible"] = false,
                    ["exportEligibilityReason"] = "validation, dependency closure, approval packet, host evidence, and rollback metadata are required before UEFN export",
                    ["provenanceRecordPath"] = recordPath
                };
                if (quarantineMetadata is not null)
                {
                    record["quarantineMetadata"] = quarantineMetadata.DeepClone();
                }
                if (importSettings is not null)
                {
                    record["importSettings"] = importSettings.DeepClone();
                }

                SaveJson(recordPath, record);
            }
        }
    }

    private static void ApplyImportedAssetProvenanceToPlan(JsonObject plan)
    {
        var gateIssues = new JsonArray();
        var attachedRecords = new JsonArray();
        var checkedPackageCount = 0;
        var importedPackageCount = 0;
        var missingImportedPackageCount = 0;
        var blockingIssueCount = 0;
        var warningIssueCount = 0;

        foreach (var file in ((plan["package_files"] as JsonArray) ?? []).OfType<JsonObject>())
        {
            var packageName = (string?)file["package"];
            if (string.IsNullOrWhiteSpace(packageName))
            {
                continue;
            }

            var provenance = LoadImportedAssetProvenanceForPackage(packageName);
            var requiresExternalProvenance = (bool?)file["requires_external_provenance"] == true || provenance is not null;
            file["requires_external_provenance"] = requiresExternalProvenance;
            if (!requiresExternalProvenance)
            {
                continue;
            }

            ++checkedPackageCount;
            if (provenance is null)
            {
                ++missingImportedPackageCount;
                ++blockingIssueCount;
                AddProvenanceGateIssue(
                    gateIssues,
                    "error",
                    "provenance.record_missing",
                    $"Imported or externally sourced package lacks a host provenance record: {packageName}",
                    packageName,
                    null);
                continue;
            }

            ++importedPackageCount;
            var recordPath = (string?)provenance["provenanceRecordPath"] ?? ProvenanceRecordPathForPackage(packageName);
            file["provenance_record_path"] = recordPath;
            file["import_provenance"] = provenance.DeepClone();
            attachedRecords.Add(new JsonObject
            {
                ["package"] = packageName,
                ["provenanceRecordPath"] = recordPath,
                ["quarantineId"] = (string?)provenance["quarantineId"],
                ["sourceFile"] = (string?)provenance["sourceFile"],
                ["sourceFileSha256"] = (string?)provenance["sourceFileSha256"]
            });

            ValidateImportedAssetProvenance(provenance, file, gateIssues, ref blockingIssueCount, ref warningIssueCount);
        }

        var status = blockingIssueCount == 0 ? "passed" : "failed";
        plan["imported_asset_provenance"] = attachedRecords;
        plan["provenance_gate"] = new JsonObject
        {
            ["schemaVersion"] = "1.0.0",
            ["generatedUtc"] = DateTimeOffset.UtcNow.ToString("O"),
            ["status"] = status,
            ["checked_package_count"] = checkedPackageCount,
            ["imported_package_count"] = importedPackageCount,
            ["missing_imported_package_count"] = missingImportedPackageCount,
            ["blocking_issue_count"] = blockingIssueCount,
            ["warning_issue_count"] = warningIssueCount,
            ["issue_count"] = gateIssues.Count,
            ["policy"] = "Imported/external packages with UE AssetImportData or host import provenance require quarantine schema 1.1.0, known source, known license, matching source hash, import settings, dependency inspection, non-blocked risk status, and a stable provenance record before approval.",
            ["issues"] = gateIssues
        };

        if (blockingIssueCount > 0)
        {
            plan["ready"] = false;
            plan["status"] = "blocked";
        }
    }

    private static JsonObject? LoadImportedAssetProvenanceForPackage(string packageName)
    {
        var path = ProvenanceRecordPathForPackage(packageName);
        if (!File.Exists(path))
        {
            return null;
        }

        var record = JsonNode.Parse(File.ReadAllText(path))?.AsObject();
        if (record is not null && record["provenanceRecordPath"] is null)
        {
            record["provenanceRecordPath"] = path;
        }
        return record;
    }

    private static void ValidateImportedAssetProvenance(
        JsonObject provenance,
        JsonObject packageFile,
        JsonArray gateIssues,
        ref int blockingIssueCount,
        ref int warningIssueCount)
    {
        var packageName = (string?)packageFile["package"] ?? (string?)provenance["package"] ?? "";
        var recordPath = (string?)provenance["provenanceRecordPath"] ?? ProvenanceRecordPathForPackage(packageName);
        var quarantineMetadata = provenance["quarantineMetadata"] as JsonObject;
        var importSettings = provenance["importSettings"] as JsonObject;

        if (!string.Equals((string?)provenance["recordType"], "imported_asset_provenance", StringComparison.Ordinal))
        {
            AddBlockingProvenanceGateIssue(gateIssues, ref blockingIssueCount, "provenance.record_type_invalid", $"Provenance record has an invalid recordType for {packageName}", packageName, recordPath);
        }
        if (!string.Equals(NormalizePackageKey((string?)provenance["package"]), NormalizePackageKey(packageName), StringComparison.Ordinal))
        {
            AddBlockingProvenanceGateIssue(gateIssues, ref blockingIssueCount, "provenance.package_mismatch", $"Provenance record package does not match planned package {packageName}", packageName, recordPath);
        }
        if (string.IsNullOrWhiteSpace((string?)provenance["quarantineId"]))
        {
            AddBlockingProvenanceGateIssue(gateIssues, ref blockingIssueCount, "provenance.quarantine_id_missing", $"Provenance record is missing quarantineId for {packageName}", packageName, recordPath);
        }
        if (quarantineMetadata is null)
        {
            AddBlockingProvenanceGateIssue(gateIssues, ref blockingIssueCount, "provenance.quarantine_metadata_missing", $"Provenance record is missing quarantine metadata for {packageName}", packageName, recordPath);
        }
        else
        {
            var schemaVersion = (string?)quarantineMetadata["schemaVersion"];
            if (!VersionAtLeast(schemaVersion, "1.1.0"))
            {
                AddBlockingProvenanceGateIssue(gateIssues, ref blockingIssueCount, "provenance.quarantine_schema_stale", $"Quarantine metadata for {packageName} must be schemaVersion 1.1.0 or newer", packageName, recordPath);
            }
            if ((bool?)quarantineMetadata["sourceKnown"] != true)
            {
                AddBlockingProvenanceGateIssue(gateIssues, ref blockingIssueCount, "provenance.source_missing", $"Quarantine provenance/source is missing for {packageName}", packageName, recordPath);
            }
            if ((bool?)quarantineMetadata["licenseKnown"] != true)
            {
                AddBlockingProvenanceGateIssue(gateIssues, ref blockingIssueCount, "provenance.license_missing", $"Quarantine license is missing or unknown for {packageName}", packageName, recordPath);
            }
            if ((bool?)quarantineMetadata["importEligible"] != true)
            {
                AddBlockingProvenanceGateIssue(gateIssues, ref blockingIssueCount, "provenance.import_eligible_false", $"Quarantine metadata does not mark the source import-eligible for {packageName}", packageName, recordPath);
            }

            var riskSeverity = (string?)quarantineMetadata["riskSeverity"];
            if (string.Equals(riskSeverity, "blocked", StringComparison.OrdinalIgnoreCase) || string.IsNullOrWhiteSpace(riskSeverity))
            {
                AddBlockingProvenanceGateIssue(gateIssues, ref blockingIssueCount, "provenance.risk_blocked", $"Suspicious-content risk status blocks export for {packageName}: {riskSeverity ?? "missing"}", packageName, recordPath);
            }
            else if (!string.Equals(riskSeverity, "passed", StringComparison.OrdinalIgnoreCase))
            {
                AddWarningProvenanceGateIssue(gateIssues, ref warningIssueCount, "provenance.risk_warning", $"Suspicious-content risk status requires review for {packageName}: {riskSeverity}", packageName, recordPath);
            }

            if (quarantineMetadata["dependencyInformation"] is not JsonObject dependencyInformation)
            {
                AddBlockingProvenanceGateIssue(gateIssues, ref blockingIssueCount, "provenance.dependency_information_missing", $"Quarantine dependency information is missing for {packageName}", packageName, recordPath);
            }
            else if (((int?)dependencyInformation["blockingIssueCount"] ?? 0) > 0)
            {
                AddBlockingProvenanceGateIssue(gateIssues, ref blockingIssueCount, "provenance.dependency_blocked", $"Quarantine dependency inspection has blocking issues for {packageName}", packageName, recordPath);
            }

            var expectedHash = (string?)quarantineMetadata["sha256"] ?? (string?)quarantineMetadata["quarantineId"];
            var recordSourceHash = (string?)provenance["sourceFileSha256"];
            if (!string.IsNullOrWhiteSpace(expectedHash)
                && !string.IsNullOrWhiteSpace(recordSourceHash)
                && !string.Equals(expectedHash, recordSourceHash, StringComparison.OrdinalIgnoreCase))
            {
                AddBlockingProvenanceGateIssue(gateIssues, ref blockingIssueCount, "provenance.source_hash_mismatch", $"Imported source hash in provenance does not match quarantine metadata for {packageName}", packageName, recordPath);
            }
        }

        if (importSettings is null)
        {
            AddBlockingProvenanceGateIssue(gateIssues, ref blockingIssueCount, "provenance.import_settings_missing", $"Import settings are missing for {packageName}", packageName, recordPath);
        }

        var sourceFile = (string?)provenance["sourceFile"] ?? "";
        if (string.IsNullOrWhiteSpace(sourceFile) || !File.Exists(sourceFile))
        {
            AddBlockingProvenanceGateIssue(gateIssues, ref blockingIssueCount, "provenance.source_file_missing", $"Imported source file is missing for {packageName}: {sourceFile}", packageName, recordPath);
        }
        else
        {
            var expectedSourceHash = (string?)provenance["sourceFileSha256"];
            var actualSourceHash = Sha256File(sourceFile);
            if (!string.Equals(expectedSourceHash, actualSourceHash, StringComparison.OrdinalIgnoreCase))
            {
                AddBlockingProvenanceGateIssue(gateIssues, ref blockingIssueCount, "provenance.source_file_changed", $"Imported source file hash changed since provenance was recorded for {packageName}", packageName, recordPath);
            }
        }

        if (string.IsNullOrWhiteSpace(recordPath) || !File.Exists(recordPath))
        {
            AddBlockingProvenanceGateIssue(gateIssues, ref blockingIssueCount, "provenance.record_file_missing", $"Provenance record file is missing for {packageName}: {recordPath}", packageName, recordPath);
        }
    }

    private static void AddBlockingProvenanceGateIssue(JsonArray issues, ref int blockingIssueCount, string code, string message, string packageName, string? recordPath)
    {
        ++blockingIssueCount;
        AddProvenanceGateIssue(issues, "error", code, message, packageName, recordPath);
    }

    private static void AddWarningProvenanceGateIssue(JsonArray issues, ref int warningIssueCount, string code, string message, string packageName, string? recordPath)
    {
        ++warningIssueCount;
        AddProvenanceGateIssue(issues, "warning", code, message, packageName, recordPath);
    }

    private static void AddProvenanceGateIssue(JsonArray issues, string severity, string code, string message, string packageName, string? recordPath)
    {
        issues.Add(new JsonObject
        {
            ["severity"] = severity,
            ["code"] = code,
            ["message"] = message,
            ["package"] = packageName,
            ["provenanceRecordPath"] = recordPath
        });
    }

    private static bool VersionAtLeast(string? version, string minimum)
    {
        if (!Version.TryParse(version, out var actual) || !Version.TryParse(minimum, out var required))
        {
            return false;
        }
        return actual.CompareTo(required) >= 0;
    }

    private static int AuthorMaterial(Dictionary<string, List<string>> options)
    {
        var assetPath = Get(options, "path") ?? Get(options, "asset");
        if (!IsGameAssetPath(assetPath))
        {
            return Fail("--path must be a /Game/... asset path.");
        }

        var operation = new JsonObject
        {
            ["operation"] = "create_material",
            ["asset_path"] = assetPath,
            ["replace_existing"] = Has(options, "replace-existing"),
            ["base_color"] = ParseColorArray(Get(options, "base-color") ?? "0.8,0.8,0.8,1", "--base-color"),
            ["roughness"] = ParseDoubleOption(Get(options, "roughness") ?? "0.5", "--roughness"),
            ["metallic"] = ParseDoubleOption(Get(options, "metallic") ?? "0", "--metallic")
        };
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
                return Fail("--blend-mode must be opaque, masked, or translucent.");
            }
            if (hasOpacity && !string.Equals(blendMode, "translucent", StringComparison.OrdinalIgnoreCase))
            {
                return Fail("--opacity requires --blend-mode translucent.");
            }
            if (hasOpacityMask && !string.Equals(blendMode, "masked", StringComparison.OrdinalIgnoreCase))
            {
                return Fail("--opacity-mask requires --blend-mode masked.");
            }
            operation["blend_mode"] = blendMode;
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
            && !string.Equals(emitterMode, "empty", StringComparison.OrdinalIgnoreCase))
        {
            return Fail("--emitter-mode must be default-sprite, stateless-sprite, template, or empty.");
        }

        var operation = new JsonObject
        {
            ["operation"] = "create_niagara_system",
            ["asset_path"] = assetPath,
            ["replace_existing"] = Has(options, "replace-existing"),
            ["emitter_mode"] = emitterMode,
            ["emitter_name"] = Get(options, "emitter-name") ?? "CodexSprite",
            ["emitter_template"] = Get(options, "emitter-template") ?? "/Niagara/DefaultAssets/Templates/Emitters/Fountain.Fountain"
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
        if (!string.IsNullOrWhiteSpace(solveMode))
        {
            solveMode = solveMode.Trim().ToLowerInvariant();
            if (solveMode is not ("root-translation" or "bone-translation"))
            {
                return Fail("--solve-mode must be root-translation or bone-translation.");
            }
            if (string.IsNullOrWhiteSpace(source))
            {
                return Fail("--source is required when --solve-mode is used so validation can build an expected frame.");
            }
            var translationText = Get(options, "translation") ?? Get(options, "translation-offset");
            if (string.IsNullOrWhiteSpace(translationText))
            {
                return Fail("--translation must be provided as x,y,z when --solve-mode is used.");
            }
            translation = ParseVector3Array(translationText, "--translation");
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
        if (!string.IsNullOrWhiteSpace(solveMode) && translation is not null)
        {
            operation["solve_mode"] = solveMode;
            operation["translation_offset"] = translation;
            operation["propagate_to_children"] = !Has(options, "no-propagate-to-children");
            var targetBone = Get(options, "target-bone") ?? Get(options, "bone");
            if (!string.IsNullOrWhiteSpace(targetBone))
            {
                operation["target_bone"] = targetBone;
            }
        }

        var request = BaseRequest(options);
        request["operations"] = new JsonArray(operation);
        return RunAuthorAssetsWithFreshValidation(options, request, assetPath!);
    }

    private static int AuthorMaterialInstance(Dictionary<string, List<string>> options)
    {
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
            || string.Equals(value, "translucent", StringComparison.OrdinalIgnoreCase);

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
           || operation.ContainsKey("world_position_offset");

    private static int RunLiveEditorAuthoringWithFreshValidation(Dictionary<string, List<string>> options, JsonObject request, string assetPath)
    {
        var authorExit = RunLiveEditorAuthoring(options, request);
        if (authorExit != 0)
        {
            return authorExit;
        }

        var validationRequest = BaseRequest(options);
        validationRequest["assets"] = new JsonArray(JsonValue.Create(assetPath));
        var validationExit = RunLiveEditorValidation(options, validationRequest);
        if (validationExit != 0)
        {
            Console.Error.WriteLine($"Fresh validation failed for live-editor authored asset: {assetPath}");
        }
        return validationExit;
    }

    private static int RunLiveEditorAuthoringWithCommandletReloadGate(
        Dictionary<string, List<string>> options,
        JsonObject request,
        string assetPath,
        string failureMessage)
    {
        var liveExit = RunLiveEditorAuthoringWithFreshValidation(options, request, assetPath);
        if (liveExit != 0)
        {
            return liveExit;
        }

        var validationRequest = BaseRequest(options);
        validationRequest["assets"] = new JsonArray(JsonValue.Create(assetPath));
        var commandletExit = RunCommandletMode("Validate", options, validationRequest);
        if (commandletExit != 0)
        {
            Console.Error.WriteLine(failureMessage);
        }
        return commandletExit;
    }

    private static int RunLiveEditorAuthoring(Dictionary<string, List<string>> options, JsonObject request)
    {
        var config = LoadConfig();
        var id = $"{DateTimeOffset.UtcNow:yyyyMMddHHmmss}-{Guid.NewGuid():N}"[..24];
        var requestPath = Path.Combine(StateRoot(), "requests", $"LiveEditorAuthor-{id}.json");
        var reportPath = Path.Combine(StateRoot(), "reports", $"LiveEditorAuthor-{id}.json");
        var scriptPath = Path.Combine(StateRoot(), "scripts", $"LiveEditorAuthor-{id}.py");
        request["authoring_runtime"] = "live_unreal_editor_python";
        SaveJson(requestPath, request);
        File.WriteAllText(scriptPath, BuildLiveEditorAuthoringPython(requestPath, reportPath), Encoding.UTF8);

        var timeoutSeconds = ParseIntOption(Get(options, "timeout-seconds") ?? "1200", "--timeout-seconds");
        var exit = RunUnrealEditorPython(config, scriptPath, isUefn: false, timeoutSeconds);
        if (File.Exists(reportPath))
        {
            Console.WriteLine(reportPath);
            var report = JsonNode.Parse(File.ReadAllText(reportPath))?.AsObject();
            if (!string.Equals((string?)report?["status"], "completed", StringComparison.OrdinalIgnoreCase))
            {
                return 1;
            }
        }
        else if (exit == 0)
        {
            Console.Error.WriteLine($"Live editor authoring did not write a report: {reportPath}");
            return 1;
        }
        return exit;
    }

    private static int RunLiveEditorValidation(Dictionary<string, List<string>> options, JsonObject request)
        => RunLiveEditorValidationReport(options, request).ExitCode;

    private static ToolReportRun RunLiveEditorValidationReport(Dictionary<string, List<string>> options, JsonObject request)
    {
        var config = LoadConfig();
        var id = $"{DateTimeOffset.UtcNow:yyyyMMddHHmmss}-{Guid.NewGuid():N}"[..24];
        var requestPath = Path.Combine(StateRoot(), "requests", $"LiveEditorValidate-{id}.json");
        var reportPath = Path.Combine(StateRoot(), "reports", $"LiveEditorValidate-{id}.json");
        var scriptPath = Path.Combine(StateRoot(), "scripts", $"LiveEditorValidate-{id}.py");
        request["validation_runtime"] = "live_unreal_editor_python";
        SaveJson(requestPath, request);
        File.WriteAllText(scriptPath, BuildLiveEditorValidationPython(requestPath, reportPath), Encoding.UTF8);

        var timeoutSeconds = ParseIntOption(Get(options, "timeout-seconds") ?? "1200", "--timeout-seconds");
        var exit = RunUnrealEditorPython(config, scriptPath, isUefn: false, timeoutSeconds);
        if (File.Exists(reportPath))
        {
            Console.WriteLine(reportPath);
            var report = JsonNode.Parse(File.ReadAllText(reportPath))?.AsObject();
            var normalizedExit = string.Equals((string?)report?["status"], "passed", StringComparison.OrdinalIgnoreCase) ? 0 : 1;
            return new ToolReportRun(normalizedExit, requestPath, reportPath, scriptPath, report);
        }
        if (exit == 0)
        {
            Console.Error.WriteLine($"Live editor validation did not write a report: {reportPath}");
            return new ToolReportRun(1, requestPath, reportPath, scriptPath, null);
        }
        return new ToolReportRun(exit, requestPath, reportPath, scriptPath, null);
    }

    private static int RunLiveEditorObservation(Dictionary<string, List<string>> options, JsonObject request)
    {
        var config = LoadConfig();
        var id = $"{DateTimeOffset.UtcNow:yyyyMMddHHmmss}-{Guid.NewGuid():N}"[..24];
        var requestPath = Path.Combine(StateRoot(), "requests", $"LiveEditorObserve-{id}.json");
        var reportPath = Path.Combine(StateRoot(), "reports", $"LiveEditorObserve-{id}.json");
        var scriptPath = Path.Combine(StateRoot(), "scripts", $"LiveEditorObserve-{id}.py");
        var enableAudioPlayback = Has(options, "enable-audio-playback");
        request["observation_runtime"] = "live_unreal_editor_python";
        request["validation_runtime"] = "live_unreal_editor_python";
        request["enable_audio_playback"] = enableAudioPlayback;
        SaveJson(requestPath, request);
        File.WriteAllText(scriptPath, BuildLiveEditorObservationPython(requestPath, reportPath), Encoding.UTF8);

        var timeoutSeconds = ParseIntOption(Get(options, "timeout-seconds") ?? "1200", "--timeout-seconds");
        var exit = RunUnrealEditorPython(config, scriptPath, isUefn: false, timeoutSeconds, enableAudioPlayback: enableAudioPlayback);
        if (File.Exists(reportPath))
        {
            Console.WriteLine(reportPath);
            var report = JsonNode.Parse(File.ReadAllText(reportPath))?.AsObject();
            if (string.Equals((string?)report?["status"], "failed", StringComparison.OrdinalIgnoreCase))
            {
                return 1;
            }
        }
        else if (exit == 0)
        {
            Console.Error.WriteLine($"Live editor observation did not write a report: {reportPath}");
            return 1;
        }
        return exit;
    }

    private static int RunEditAssetsWithFreshValidation(string mode, Dictionary<string, List<string>> options, JsonObject request, string assetPath)
    {
        var authorExit = RunCommandletMode(mode, options, request);
        if (authorExit != 0)
        {
            return authorExit;
        }

        var validationRequest = BaseRequest(options);
        validationRequest["assets"] = new JsonArray(JsonValue.Create(assetPath));
        var validationExit = RunCommandletMode("Validate", options, validationRequest);
        if (validationExit != 0)
        {
            Console.Error.WriteLine($"Fresh validation failed for authored asset: {assetPath}");
        }
        return validationExit;
    }

    private static bool IsGameAssetPath(string? assetPath)
        => !string.IsNullOrWhiteSpace(assetPath) && assetPath.StartsWith("/Game/", StringComparison.Ordinal);

    private static double ParseDoubleOption(string value, string optionName)
    {
        if (!double.TryParse(value, NumberStyles.Float, CultureInfo.InvariantCulture, out var parsed))
        {
            throw new InvalidOperationException($"{optionName} must be a number.");
        }
        return parsed;
    }

    private static int ParseIntOption(string value, string optionName)
    {
        if (!int.TryParse(value, NumberStyles.Integer, CultureInfo.InvariantCulture, out var parsed))
        {
            throw new InvalidOperationException($"{optionName} must be an integer.");
        }
        return parsed;
    }

    private static JsonArray ParseColorArray(string value, string optionName)
    {
        var parts = value.Split(',', StringSplitOptions.TrimEntries | StringSplitOptions.RemoveEmptyEntries);
        if (parts.Length is not (3 or 4))
        {
            throw new InvalidOperationException($"{optionName} must contain r,g,b or r,g,b,a.");
        }

        var array = new JsonArray();
        foreach (var part in parts)
        {
            array.Add(ParseDoubleOption(part, optionName));
        }
        if (parts.Length == 3)
        {
            array.Add(1.0);
        }
        return array;
    }

    private static JsonArray ParseVector3Array(
        string value,
        string optionName,
        Func<double, bool>? isValid = null,
        string? validationMessage = null)
    {
        var parts = value.Split(',', StringSplitOptions.TrimEntries | StringSplitOptions.RemoveEmptyEntries);
        if (parts.Length != 3)
        {
            throw new InvalidOperationException($"{optionName} must contain x,y,z.");
        }

        var array = new JsonArray();
        foreach (var part in parts)
        {
            var parsed = ParseDoubleOption(part, optionName);
            if (isValid is not null && !isValid(parsed))
            {
                throw new InvalidOperationException($"{optionName} {validationMessage ?? "contains an invalid value"}.");
            }
            array.Add(parsed);
        }
        return array;
    }

    private static JsonArray ParseDoubleArrayOption(string value, string optionName, Func<double, bool> isValid, string validationMessage)
    {
        var parts = value.Split(',', StringSplitOptions.TrimEntries | StringSplitOptions.RemoveEmptyEntries);
        if (parts.Length == 0)
        {
            throw new InvalidOperationException($"{optionName} must contain at least one comma-separated number.");
        }

        var array = new JsonArray();
        foreach (var part in parts)
        {
            var parsed = ParseDoubleOption(part, optionName);
            if (!isValid(parsed))
            {
                throw new InvalidOperationException($"{optionName} {validationMessage}.");
            }
            array.Add(parsed);
        }
        return array;
    }

    private static bool ParseBoolOption(string value, string optionName)
    {
        if (!bool.TryParse(value, out var parsed))
        {
            throw new InvalidOperationException($"{optionName} must be true or false.");
        }
        return parsed;
    }

    private static JsonObject ParseScalarParameterMap(Dictionary<string, List<string>> options)
    {
        var result = new JsonObject();
        foreach (var item in GetMany(options, "scalar"))
        {
            var split = item.Split('=', 2, StringSplitOptions.TrimEntries);
            if (split.Length != 2 || string.IsNullOrWhiteSpace(split[0]))
            {
                throw new InvalidOperationException("--scalar must use Name=value.");
            }
            result[split[0]] = ParseDoubleOption(split[1], "--scalar");
        }
        return result;
    }

    private static JsonObject ParseVectorParameterMap(Dictionary<string, List<string>> options)
    {
        var result = new JsonObject();
        foreach (var item in GetMany(options, "vector"))
        {
            var split = item.Split('=', 2, StringSplitOptions.TrimEntries);
            if (split.Length != 2 || string.IsNullOrWhiteSpace(split[0]))
            {
                throw new InvalidOperationException("--vector must use Name=r,g,b,a.");
            }
            result[split[0]] = ParseColorArray(split[1], "--vector");
        }
        return result;
    }

    private static JsonObject ParseTextureParameterMap(Dictionary<string, List<string>> options)
    {
        var result = new JsonObject();
        foreach (var item in GetMany(options, "texture"))
        {
            var split = item.Split('=', 2, StringSplitOptions.TrimEntries);
            if (split.Length != 2 || string.IsNullOrWhiteSpace(split[0]))
            {
                throw new InvalidOperationException("--texture must use Name=/Game/Texture.");
            }
            if (!IsGameAssetPath(split[1]))
            {
                throw new InvalidOperationException("--texture value must be a /Game/... texture asset path.");
            }
            result[split[0]] = split[1];
        }
        return result;
    }

    private static JsonObject BuildUefnPublishValidationBoundary(JsonObject config)
    {
        var uefnProject = (string?)config["uefnProject"] ?? "";
        var uefnExe = ResolveDefaultUefnEditorExe();
        var urc2Exe = @"C:\Program Files\Epic Games\Fortnite\FortniteGame\Binaries\Win64\urc2.exe";
        return new JsonObject
        {
            ["schemaVersion"] = "1.0.0",
            ["status"] = "out_of_scope",
            ["automatedHeadlessValidationAvailable"] = false,
            ["publishReady"] = false,
            ["blocksPublishReady"] = false,
            ["blocksMigrationExport"] = false,
            ["reason"] = "UEFN publishing, memory calculation, Creator Portal readiness, and moderation are out of scope for this project. UEFN project ingestion is verified separately by the UEFN Python bridge.",
            ["uefnProject"] = uefnProject,
            ["localTooling"] = new JsonObject
            {
                ["unrealEditorFortniteExe"] = uefnExe,
                ["unrealEditorFortniteExeExists"] = File.Exists(uefnExe),
                ["urc2Exe"] = urc2Exe,
                ["urc2ExeExists"] = File.Exists(urc2Exe),
                ["urc2Scope"] = "revision_control_only"
            },
            ["officialEvidence"] = new JsonArray
            {
                new JsonObject
                {
                    ["url"] = "https://dev.epicgames.com/documentation/fortnite/publishing-projects-in-unreal-editor-for-fortnite",
                    ["finding"] = "Publishing flow begins in UEFN with session launch and memory calculation, then continues in Creator Portal."
                },
                new JsonObject
                {
                    ["url"] = "https://dev.epicgames.com/documentation/fortnite/importing-assets-in-unreal-editor-for-fortnite",
                    ["finding"] = "UEFN import accepts only supported asset types and failed criteria can reject imports."
                },
                new JsonObject
                {
                    ["url"] = "https://dev.epicgames.com/documentation/fortnite/unreal-revision-control-command-line-interface-in-unreal-editor-for-fortnite",
                    ["finding"] = "Documented UEFN CLI coverage is Unreal Revision Control, not publish validation."
                }
            },
            ["requiredManualGates"] = new JsonArray
            {
                "None for publishing because publication is out of scope.",
                "Run verify-uefn after migration to prove the project can see and load the staged assets."
            }
        };
    }

    private static JsonObject BuildUefnProjectVerificationBoundary(JsonObject config)
    {
        var uefnProject = (string?)config["uefnProject"] ?? "";
        var uefnExe = ResolveDefaultUefnEditorExe();
        return new JsonObject
        {
            ["schemaVersion"] = "1.0.0",
            ["status"] = "required_after_export",
            ["runtime"] = "uefn_python_bridge_auto",
            ["blocksMigrationExport"] = false,
            ["blocksProductionReady"] = true,
            ["reason"] = "Direct UE migration proves files were written, but the UEFN project must still load the migrated assets in UEFN itself.",
            ["uefnProject"] = uefnProject,
            ["localTooling"] = new JsonObject
            {
                ["unrealEditorFortniteExe"] = uefnExe,
                ["unrealEditorFortniteExeExists"] = File.Exists(uefnExe)
            },
            ["verificationCommand"] = "verify-uefn --packet <packet-id-or-path> --runtime auto",
            ["checks"] = new JsonArray
            {
                "Expected migrated files exist under the configured UEFN Content directory and match the post-export SHA-256/size evidence.",
                "UEFN Python reports that the running project identity matches the configured UEFN project or Content path.",
                "Each requested /Game asset is visible to UEFN EditorAssetLibrary.",
                "Each requested /Game asset loads in UEFN and reports an asset class.",
                "Each migrated package and dependency listed in the packet is visible/loadable in UEFN.",
                "Failures produce a JSON report and nonzero CLI exit."
            }
        };
    }

    private static JsonObject BuildHostEvidence(JsonObject plan, string uefnContentPath)
    {
        var files = new JsonArray();
        foreach (var node in (plan["package_files"] as JsonArray) ?? [])
        {
            if (node is not JsonObject file)
            {
                continue;
            }
            var source = (string?)file["source_file"] ?? "";
            var dest = (string?)file["destination_file"] ?? "";
            var requiresExternalProvenance = (bool?)file["requires_external_provenance"] == true;
            var provenance = file["import_provenance"] as JsonObject;
            var provenanceRecordPath = (string?)file["provenance_record_path"] ?? (string?)provenance?["provenanceRecordPath"];
            files.Add(new JsonObject
            {
                ["package"] = (string?)file["package"],
                ["sourceFile"] = source,
                ["sourceExists"] = File.Exists(source),
                ["sourceSha256"] = File.Exists(source) ? Sha256File(source) : null,
                ["sourceLastWriteUtc"] = File.Exists(source) ? File.GetLastWriteTimeUtc(source).ToString("O") : null,
                ["destinationFile"] = dest,
                ["destinationInsideUefnContent"] = IsUnder(dest, uefnContentPath),
                ["destinationExists"] = File.Exists(dest),
                ["destinationSha256"] = File.Exists(dest) ? Sha256File(dest) : null,
                ["destinationLastWriteUtc"] = File.Exists(dest) ? File.GetLastWriteTimeUtc(dest).ToString("O") : null,
                ["requiresExternalProvenance"] = requiresExternalProvenance,
                ["provenanceRecordPath"] = provenanceRecordPath,
                ["provenanceRecordExists"] = !string.IsNullOrWhiteSpace(provenanceRecordPath) && File.Exists(provenanceRecordPath),
                ["provenanceRecordSha256"] = !string.IsNullOrWhiteSpace(provenanceRecordPath) && File.Exists(provenanceRecordPath) ? Sha256File(provenanceRecordPath) : null,
                ["quarantineId"] = (string?)provenance?["quarantineId"],
                ["provenancePackage"] = (string?)provenance?["package"]
            });
        }
        return new JsonObject
        {
            ["generatedUtc"] = DateTimeOffset.UtcNow.ToString("O"),
            ["uefnContentPath"] = uefnContentPath,
            ["files"] = files
        };
    }

    private static List<string> ValidateHostEvidence(JsonObject packet)
    {
        var errors = new List<string>();
        foreach (var file in ((packet["hostEvidence"]?["files"] as JsonArray) ?? []).OfType<JsonObject>())
        {
            var source = (string?)file["sourceFile"] ?? "";
            var dest = (string?)file["destinationFile"] ?? "";
            if ((bool?)file["sourceExists"] != true)
            {
                errors.Add($"Source package file is missing: {source}");
            }
            if ((bool?)file["destinationInsideUefnContent"] != true)
            {
                errors.Add($"Destination is outside configured UEFN Content: {dest}");
            }
            if ((bool?)file["requiresExternalProvenance"] == true && (bool?)file["provenanceRecordExists"] != true)
            {
                errors.Add($"Required provenance record is missing for exported package: {source}");
            }
        }
        return errors;
    }

    private static List<string> ValidatePlanProvenanceGate(JsonObject? plan)
    {
        var errors = new List<string>();
        if (plan is null)
        {
            errors.Add("Packet is missing a plan.");
            return errors;
        }
        if (plan["provenance_gate"] is not JsonObject gate)
        {
            errors.Add("Packet lacks an imported-asset provenance gate. Recreate the export plan before approval/export.");
            return errors;
        }
        if (!string.Equals((string?)gate["status"], "passed", StringComparison.OrdinalIgnoreCase))
        {
            errors.Add($"Imported-asset provenance gate is {(string?)gate["status"] ?? "missing"}.");
            foreach (var issue in ((gate["issues"] as JsonArray) ?? []).OfType<JsonObject>())
            {
                var severity = (string?)issue["severity"] ?? "unknown";
                var code = (string?)issue["code"] ?? "provenance.issue";
                var package = (string?)issue["package"] ?? "unknown package";
                var message = (string?)issue["message"] ?? "no message";
                errors.Add($"{severity} {code} for {package}: {message}");
            }
        }
        return errors;
    }

    private static int ApprovePacket(Dictionary<string, List<string>> options)
    {
        var packetPath = ResolvePacketPath(Get(options, "packet"));
        var packet = JsonNode.Parse(File.ReadAllText(packetPath))!.AsObject();
        var expectedHash = (string?)packet["packetHash"];
        var actualHash = HashPacketForApproval(packet);
        if (!string.Equals(expectedHash, actualHash, StringComparison.OrdinalIgnoreCase))
        {
            return Fail("Packet content hash does not match. Recreate the export plan before approval.");
        }

        var validation = packet["plan"]?["validation"]?.AsObject();
        var errors = (double?)validation?["error_count"] ?? 0;
        var waivers = (double?)validation?["waiver_required_count"] ?? 0;
        var allowWaivers = Has(options, "allow-waivers");
        var hostEvidenceErrors = ValidateHostEvidence(packet);
        var provenanceGateErrors = ValidatePlanProvenanceGate(packet["plan"]?.AsObject());
        if (hostEvidenceErrors.Count > 0 || provenanceGateErrors.Count > 0)
        {
            foreach (var error in hostEvidenceErrors.Concat(provenanceGateErrors))
            {
                Console.Error.WriteLine(error);
            }
            return 1;
        }
        var uefnPublishValidation = packet["plan"]?["uefn_publish_validation"]?.AsObject();
        if (uefnPublishValidation is null)
        {
            return Fail("Packet lacks UEFN boundary metadata. Recreate the export plan before approval.");
        }
        var uefnValidationStatus = (string?)uefnPublishValidation["status"] ?? "unknown";
        var acknowledgeUefnValidation = Has(options, "acknowledge-uefn-validation-required");
        if (string.Equals(uefnValidationStatus, "manual_required", StringComparison.OrdinalIgnoreCase) && !acknowledgeUefnValidation)
        {
            return Fail("This legacy packet marks UEFN publish validation as manual-required. Re-run approve with --acknowledge-uefn-validation-required to approve migration only; current packets mark publishing out of scope and require verify-uefn after export.");
        }
        if (errors > 0)
        {
            return Fail($"Packet has {errors:0} validation error(s); approval refused.");
        }
        if (waivers > 0 && !allowWaivers)
        {
            return Fail($"Packet has {waivers:0} waiver-required item(s). Re-run approve with --allow-waivers to make that explicit.");
        }

        packet["approval"] = new JsonObject
        {
            ["approvedUtc"] = DateTimeOffset.UtcNow.ToString("O"),
            ["approvedPacketHash"] = expectedHash,
            ["allowWaivers"] = allowWaivers,
            ["uefnPublishValidationAcknowledged"] = acknowledgeUefnValidation,
            ["expiresUtc"] = DateTimeOffset.UtcNow.AddHours(24).ToString("O"),
            ["approvedBy"] = Environment.UserName
        };
        SaveJson(packetPath, packet);
        Console.WriteLine($"Approved {packetPath}");
        return 0;
    }

    private static int ExecuteApprovedExport(Dictionary<string, List<string>> options)
    {
        var config = LoadConfig();
        var packetPath = ResolvePacketPath(Get(options, "packet"));
        var packet = JsonNode.Parse(File.ReadAllText(packetPath))!.AsObject();
        var approval = packet["approval"]?.AsObject();
        if (approval is null)
        {
            return Fail("Packet is not approved. Run approve first.");
        }

        var expectedHash = (string?)approval["approvedPacketHash"];
        var actualHash = HashPacketForApproval(packet);
        if (!string.Equals(expectedHash, actualHash, StringComparison.OrdinalIgnoreCase))
        {
            return Fail("Approved packet hash is stale. Recreate and approve the export plan.");
        }
        if (DateTimeOffset.TryParse((string?)approval["expiresUtc"], out var expires) && expires < DateTimeOffset.UtcNow)
        {
            return Fail("Approval expired. Recreate or reapprove the packet.");
        }
        var uefnPublishValidation = packet["plan"]?["uefn_publish_validation"]?.AsObject();
        if (uefnPublishValidation is null)
        {
            return Fail("Approved packet predates UEFN boundary metadata. Recreate and approve the export plan.");
        }
        if (string.Equals((string?)uefnPublishValidation["status"], "manual_required", StringComparison.OrdinalIgnoreCase)
            && (bool?)approval["uefnPublishValidationAcknowledged"] != true)
        {
            return Fail("Approved legacy packet did not acknowledge that UEFN publish validation is manual-required. Recreate and approve the export plan.");
        }

        var provenanceGateErrors = ValidatePlanProvenanceGate(packet["plan"]?.AsObject());
        if (provenanceGateErrors.Count > 0)
        {
            foreach (var error in provenanceGateErrors)
            {
                Console.Error.WriteLine(error);
            }
            return 1;
        }

        var uefnContentPath = (string?)config["uefnContentPath"] ?? throw new InvalidOperationException("config.uefnContentPath is missing");
        var currentEvidence = BuildHostEvidence(packet["plan"]!.AsObject(), uefnContentPath);
        var evidenceDiff = CompareEvidence(packet["hostEvidence"]!.AsObject(), currentEvidence);
        if (evidenceDiff.Count > 0)
        {
            Console.Error.WriteLine("Packet is stale:");
            foreach (var diff in evidenceDiff)
            {
                Console.Error.WriteLine($"  {diff}");
            }
            return 1;
        }

        var rollbackManifest = CreateRollbackManifest(packet, uefnContentPath);
        var request = packet["request"]!.DeepClone().AsObject();
        request["approved"] = true;
        request["allow_waivers"] = (bool?)approval["allowWaivers"] ?? false;
        if (packet["plan"]?["validation_override"] is JsonObject validationOverride)
        {
            request["validation_override"] = validationOverride.DeepClone();
        }
        var id = (string?)packet["packetId"] ?? Path.GetFileNameWithoutExtension(packetPath);
        var requestPath = Path.Combine(StateRoot(), "requests", $"ExecuteExport-{id}.json");
        var reportPath = Path.Combine(StateRoot(), "reports", $"ExecuteExport-{id}.json");
        SaveJson(requestPath, request);

        var exit = RunUnrealCommandlet(config, "ExecuteExport", requestPath, reportPath, CommandletTimeoutSeconds(options));
        var reportStatusExit = exit;
        if (File.Exists(reportPath))
        {
            var exportReport = JsonNode.Parse(File.ReadAllText(reportPath))!.AsObject();
            AugmentExportReportWithPostExportFileEvidence(exportReport, uefnContentPath);
            if (string.Equals((string?)exportReport["status"], "failed", StringComparison.OrdinalIgnoreCase)
                || string.Equals((string?)exportReport["status"], "blocked", StringComparison.OrdinalIgnoreCase))
            {
                reportStatusExit = 1;
            }
            if (exportReport["plan"] is JsonObject exportPlan)
            {
                exportPlan["uefn_project_verification"] = packet["plan"]?["uefn_project_verification"]?.DeepClone();
                exportPlan["uefn_publish_validation"] = packet["plan"]?["uefn_publish_validation"]?.DeepClone();
                exportPlan["publish_ready"] = false;
                exportPlan["publish_status"] = "out_of_scope";
                SaveJson(reportPath, exportReport);
            }
        }
        packet["export"] = new JsonObject
        {
            ["executedUtc"] = DateTimeOffset.UtcNow.ToString("O"),
            ["requestPath"] = requestPath,
            ["reportPath"] = reportPath,
            ["rollbackManifest"] = rollbackManifest,
            ["processExitCode"] = exit,
            ["exitCode"] = reportStatusExit
        };
        SaveJson(packetPath, packet);
        Console.WriteLine(reportPath);
        Console.WriteLine($"Rollback manifest: {rollbackManifest}");
        return reportStatusExit;
    }

    private static void AugmentExportReportWithPostExportFileEvidence(JsonObject exportReport, string uefnContentPath)
    {
        var expectedFiles = exportReport["expected_files"] as JsonArray;
        if (expectedFiles is null || expectedFiles.Count == 0)
        {
            return;
        }

        var checks = new JsonArray();
        foreach (var file in expectedFiles.OfType<JsonObject>())
        {
            var destination = (string?)file["destination_file"] ?? "";
            var exists = File.Exists(destination);
            var check = new JsonObject
            {
                ["checked_by"] = "host_after_execute_export",
                ["package"] = (string?)file["package"],
                ["destination_file"] = destination,
                ["inside_uefn_content"] = IsUnder(destination, uefnContentPath),
                ["exists"] = exists
            };
            file["post_export_exists"] = exists;
            file["post_export_inside_uefn_content"] = (bool?)check["inside_uefn_content"];
            if (exists)
            {
                var info = new FileInfo(destination);
                var sha256 = Sha256File(destination);
                check["size_bytes"] = info.Length;
                check["sha256"] = sha256;
                check["last_write_utc"] = info.LastWriteTimeUtc.ToString("O");
                file["post_export_size_bytes"] = info.Length;
                file["post_export_sha256"] = sha256;
                file["post_export_last_write_utc"] = info.LastWriteTimeUtc.ToString("O");
            }
            checks.Add(check);
        }

        exportReport["post_export_file_checks"] = checks;
    }

    private static int VerifyUefn(Dictionary<string, List<string>> options)
    {
        var config = LoadConfig();
        var requestedRuntime = NormalizeUefnVerificationRuntime(Get(options, "runtime") ?? "auto");
        if (requestedRuntime.Equals("pending-status", StringComparison.OrdinalIgnoreCase))
        {
            return ReportUefnPendingStartupVerificationStatus(config, options);
        }

        var assets = new HashSet<string>(CollectAssets(options), StringComparer.OrdinalIgnoreCase);
        var packageFiles = new JsonArray();
        var packetPathOptions = GetMany(options, "packet")
            .Where(value => !string.IsNullOrWhiteSpace(value))
            .ToList();
        var hashBackedCurrentUefnContentFilesOnly = packetPathOptions.Any(IsAllExportedCurrentHashBackedUefnContentFilesSelector);
        var currentUefnContentFilesOnly = packetPathOptions.Any(IsAllExportedCurrentUefnContentFilesSelector)
            || hashBackedCurrentUefnContentFilesOnly;
        var packetPaths = ResolveVerificationPacketPaths(packetPathOptions);
        var packageFileIndexByKey = new Dictionary<string, int>(StringComparer.OrdinalIgnoreCase);
        var packageFileCandidateCount = 0;
        var packageFileSkippedCount = 0;
        var packageFileSkippedOutsideContentCount = 0;
        var packageFileSkippedMissingCount = 0;
        var packageFileSkippedExpectedHashMissingCount = 0;
        var packageFileSkippedExpectedSizeMissingCount = 0;
        var packageFileSkippedHashEvidenceMissingCount = 0;
        var packageFileSkipReasonCounts = new Dictionary<string, int>(StringComparer.OrdinalIgnoreCase);
        var skippedPackageFiles = new JsonArray();
        var uefnContentPath = (string?)config["uefnContentPath"] ?? "";
        void IncrementPackageFileSkipReason(string reason)
        {
            packageFileSkipReasonCounts[reason] = packageFileSkipReasonCounts.TryGetValue(reason, out var skipReasonCount)
                ? skipReasonCount + 1
                : 1;
        }
        foreach (var resolvedPacketPath in packetPaths)
        {
            var packet = JsonNode.Parse(File.ReadAllText(resolvedPacketPath))!.AsObject();
            var postExportEvidence = BuildPostExportFileEvidenceByDestination(packet);
            var assetClassByPackage = BuildPacketAssetClassByPackage(packet);
            var packetId = Path.GetFileNameWithoutExtension(resolvedPacketPath);
            var packetExecutedUtc = (string?)packet["export"]?["executedUtc"] ?? "";
            if (!currentUefnContentFilesOnly)
            {
                foreach (var asset in ((packet["request"]?["assets"] as JsonArray) ?? []).OfType<JsonValue>())
                {
                    var value = asset.GetValue<string>();
                    if (IsGameAssetPath(value))
                    {
                        assets.Add(value);
                    }
                }
            }
            foreach (var file in ((packet["plan"]?["package_files"] as JsonArray) ?? []).OfType<JsonObject>())
            {
                var cloned = file.DeepClone().AsObject();
                cloned["packet_path"] = resolvedPacketPath;
                cloned["packet_id"] = packetId;
                cloned["packet_executed_utc"] = packetExecutedUtc;
                ApplyPacketAssetClassEvidence(cloned, assetClassByPackage);
                ApplyPostExportFileEvidence(cloned, postExportEvidence);
                RefreshVerificationPackageFileDestinationState(cloned, uefnContentPath);
                packageFileCandidateCount++;
                if (currentUefnContentFilesOnly)
                {
                    var destination = (string?)cloned["destination_file"] ?? "";
                    var insideContent = (bool?)cloned["destination_inside_uefn_content"] == true;
                    var destinationExists = (bool?)cloned["destination_exists"] == true;
                    var expectedSha256 = ((string?)cloned["expected_destination_sha256"] ?? "").Trim();
                    var expectedSizeBytes = (long?)cloned["expected_destination_size_bytes"];
                    var expectedHashMissing = string.IsNullOrWhiteSpace(expectedSha256);
                    var expectedSizeMissing = !expectedSizeBytes.HasValue;
                    var hashEvidenceMissing = hashBackedCurrentUefnContentFilesOnly
                        && (expectedHashMissing || expectedSizeMissing);
                    if (!insideContent || !destinationExists || hashEvidenceMissing)
                    {
                        packageFileSkippedCount++;
                        if (!insideContent)
                        {
                            packageFileSkippedOutsideContentCount++;
                            IncrementPackageFileSkipReason("destination_outside_configured_uefn_content");
                        }
                        if (!destinationExists)
                        {
                            packageFileSkippedMissingCount++;
                            IncrementPackageFileSkipReason("destination_missing_from_configured_uefn_content");
                        }
                        if (hashBackedCurrentUefnContentFilesOnly && expectedHashMissing)
                        {
                            packageFileSkippedExpectedHashMissingCount++;
                            IncrementPackageFileSkipReason("expected_destination_sha256_missing");
                        }
                        if (hashBackedCurrentUefnContentFilesOnly && expectedSizeMissing)
                        {
                            packageFileSkippedExpectedSizeMissingCount++;
                            IncrementPackageFileSkipReason("expected_destination_size_missing");
                        }
                        if (hashEvidenceMissing)
                        {
                            packageFileSkippedHashEvidenceMissingCount++;
                        }

                        var skipReason = !insideContent
                            ? "destination_outside_configured_uefn_content"
                            : !destinationExists
                                ? "destination_missing_from_configured_uefn_content"
                                : expectedHashMissing
                                    ? "expected_destination_sha256_missing"
                                    : "expected_destination_size_missing";

                        skippedPackageFiles.Add(new JsonObject
                        {
                            ["package"] = (string?)cloned["package"],
                            ["destination_file"] = destination,
                            ["packet_id"] = packetId,
                            ["packet_path"] = resolvedPacketPath,
                            ["destination_inside_uefn_content"] = insideContent,
                            ["destination_exists"] = destinationExists,
                            ["expected_destination_sha256_present"] = !expectedHashMissing,
                            ["expected_destination_size_bytes_present"] = !expectedSizeMissing,
                            ["expected_destination_hash_source"] = (string?)cloned["expected_destination_hash_source"] ?? "",
                            ["skip_reason"] = skipReason
                        });
                        continue;
                    }
                }
                AddVerificationPackageFile(
                    packageFiles,
                    packageFileIndexByKey,
                    cloned,
                    allowOverwrite: packetPaths.Count > 1);
            }
        }

        var packageFileDeduplicatedOrSupersededCount = Math.Max(0, packageFileCandidateCount - packageFileSkippedCount - packageFiles.Count);
        var packageFileSkipReasonCountsJson = new JsonObject();
        foreach (var pair in packageFileSkipReasonCounts.OrderBy(pair => pair.Key, StringComparer.OrdinalIgnoreCase))
        {
            packageFileSkipReasonCountsJson[pair.Key] = pair.Value;
        }

        if (assets.Count == 0 && packageFiles.Count == 0)
        {
            return Fail("At least one --asset or --packet is required.");
        }

        var timeoutSeconds = ParseIntOption(Get(options, "timeout-seconds") ?? "1200", "--timeout-seconds");
        var uefnExe = ResolveUefnEditorExe(config);
        var runningUefnProcesses = GetRunningProcessIdsByExecutableName(uefnExe);
        var hostRuntimeDiagnostics = BuildUefnVerificationHostRuntimeDiagnostics(config, uefnExe);
        var revisionControlIgnore = BuildUefnBridgeRevisionControlIgnoreStatus(config);
        var autoRunningEditorRequiresRestart = (bool?)hostRuntimeDiagnostics["restart_required_for_running_processes"] == true;
        var autoLocalProjectPythonReloadRequired = (bool?)hostRuntimeDiagnostics["local_project_python_user_setting_reload_required"] == true;
        var autoManualBridgeCanRun = UefnManualBridgeCanRunInCurrentEditor(hostRuntimeDiagnostics);
        var autoManualBridgeCanActivate = UefnManualBridgeCanBeActivatedInCurrentEditor(hostRuntimeDiagnostics);
        var remoteMessageBusReady = (bool?)hostRuntimeDiagnostics["remote_execution_message_bus_ready"] == true;
        var remoteMessageBusStatus = ((string?)hostRuntimeDiagnostics["remote_execution_message_bus_status"] ?? "").Trim();
        var pythonRemoteExecutionSocketReady = (bool?)hostRuntimeDiagnostics["python_remote_execution_socket_bound_by_uefn"] == true;
        var pythonRemoteExecutionSocketStatus = ((string?)hostRuntimeDiagnostics["python_remote_execution_socket_status"] ?? "").Trim();
        var httpBridgeProbe = ProbeUefnHttpVerificationBridge(TimeSpan.FromMilliseconds(500));
        var httpBridgeReady = string.Equals((string?)httpBridgeProbe["status"], "running", StringComparison.OrdinalIgnoreCase);
        var autoPythonActivationSurface = BuildUefnPythonActivationSurfaceDiagnostics(config, uefnExe, hostRuntimeDiagnostics, httpBridgeProbe);
        var autoPythonActivationStatus = ((string?)autoPythonActivationSurface["status"] ?? "").Trim();
        var autoPythonInterpreterNotInitialized = string.Equals(
            autoPythonActivationStatus,
            "python_enabled_interpreter_not_initialized",
            StringComparison.OrdinalIgnoreCase);

        string AutoPendingSelection(string prefix)
        {
            if (autoManualBridgeCanRun)
            {
                return $"{prefix}_pending_manual_bridge";
            }

            if (autoManualBridgeCanActivate)
            {
                return $"{prefix}_pending_manual_activation";
            }

            return autoPythonInterpreterNotInitialized
                ? $"{prefix}_pending_python_interpreter_not_initialized"
                : $"{prefix}_pending_activation_surface_unproven";
        }

        var effectiveRuntime = requestedRuntime.Equals("auto", StringComparison.OrdinalIgnoreCase)
            ? (httpBridgeReady ? "http-bridge" : runningUefnProcesses.Count > 0 && !autoRunningEditorRequiresRestart && remoteMessageBusReady && pythonRemoteExecutionSocketReady ? "remote" : "pending")
            : requestedRuntime;
        var autoSelection = runningUefnProcesses.Count == 0
            ? "auto_no_live_uefn_pending_open_editor"
            : httpBridgeReady
                ? "auto_existing_live_uefn_http_bridge"
                : !remoteMessageBusReady
                ? remoteMessageBusStatus.Equals("missing_messaging_argument", StringComparison.OrdinalIgnoreCase)
                        ? AutoPendingSelection("auto_running_uefn_missing_messaging")
                        : remoteMessageBusStatus.Equals("unknown_command_line_unavailable", StringComparison.OrdinalIgnoreCase)
                            ? AutoPendingSelection("auto_running_uefn_message_bus_unknown")
                            : AutoPendingSelection("auto_running_uefn_message_bus_unavailable")
                : autoRunningEditorRequiresRestart
                    ? autoLocalProjectPythonReloadRequired && !autoManualBridgeCanActivate
                        ? "auto_running_uefn_precedes_local_project_python_permission_pending_reopen"
                        : AutoPendingSelection("auto_running_uefn_precedes_startup_remote_config")
                    : !pythonRemoteExecutionSocketReady
                    ? pythonRemoteExecutionSocketStatus.Equals("not_bound_by_uefn", StringComparison.OrdinalIgnoreCase)
                        ? AutoPendingSelection("auto_running_uefn_python_remote_execution_socket_unbound")
                        : AutoPendingSelection("auto_running_uefn_python_remote_execution_socket_unknown")
                    : "auto_existing_live_uefn_remote_execution";

        var id = $"{DateTimeOffset.UtcNow:yyyyMMddHHmmss}-{Guid.NewGuid():N}"[..24];
        var requestPath = Path.Combine(StateRoot(), "requests", $"VerifyUefn-{id}.json");
        var reportPath = Path.Combine(StateRoot(), "reports", $"VerifyUefn-{id}.json");
        var scriptPath = Path.Combine(StateRoot(), "scripts", $"VerifyUefn-{id}.py");
        var uefnProjectMounts = BuildUefnProjectMounts(config);
        var request = new JsonObject
        {
            ["schemaVersion"] = "1.0.0",
            ["createdUtc"] = DateTimeOffset.UtcNow.ToString("O"),
            ["uefn_project"] = (string?)config["uefnProject"],
            ["uefn_content_path"] = (string?)config["uefnContentPath"],
            ["uefn_project_mounts"] = new JsonArray(uefnProjectMounts.Select(x => JsonValue.Create(x)).ToArray()),
            ["packet_path"] = packetPaths.Count == 1 ? packetPaths[0] : null,
            ["packet_paths"] = new JsonArray(packetPaths.Select(path => JsonValue.Create(path)).ToArray()),
            ["packet_count"] = packetPaths.Count,
            ["packet_selection"] = new JsonObject
            {
                ["mode"] = hashBackedCurrentUefnContentFilesOnly
                    ? "all_exported_current_hash_backed_uefn_content_files"
                    : currentUefnContentFilesOnly
                    ? "all_exported_current_uefn_content_files"
                    : packetPathOptions.Count > 0 ? "packet_paths" : "asset_only",
                ["packet_options"] = new JsonArray(packetPathOptions.Select(value => JsonValue.Create(value)).ToArray()),
                ["current_uefn_content_files_only"] = currentUefnContentFilesOnly,
                ["hash_backed_current_uefn_content_files_only"] = hashBackedCurrentUefnContentFilesOnly,
                ["requires_expected_destination_sha256"] = hashBackedCurrentUefnContentFilesOnly,
                ["requires_expected_destination_size_bytes"] = hashBackedCurrentUefnContentFilesOnly,
                ["candidate_package_file_count"] = packageFileCandidateCount,
                ["selected_package_file_count"] = packageFiles.Count,
                ["deduplicated_or_superseded_package_file_count"] = packageFileDeduplicatedOrSupersededCount,
                ["skipped_package_file_count"] = packageFileSkippedCount,
                ["skipped_outside_uefn_content_count"] = packageFileSkippedOutsideContentCount,
                ["skipped_missing_destination_count"] = packageFileSkippedMissingCount,
                ["skipped_expected_hash_missing_count"] = packageFileSkippedExpectedHashMissingCount,
                ["skipped_expected_size_missing_count"] = packageFileSkippedExpectedSizeMissingCount,
                ["skipped_hash_evidence_missing_count"] = packageFileSkippedHashEvidenceMissingCount,
                ["skipped_destination_counts_are_nonexclusive"] = true,
                ["skipped_reason_counts"] = packageFileSkipReasonCountsJson,
                ["skipped_package_files"] = skippedPackageFiles
            },
            ["requested_runtime"] = requestedRuntime,
            ["effective_runtime"] = effectiveRuntime,
            ["verification_runtime"] = UefnVerificationRuntimeName(effectiveRuntime),
            ["verification_bridge"] = new JsonObject
            {
                ["mode"] = UefnVerificationBridgeMode(effectiveRuntime),
                ["selection"] = requestedRuntime.Equals("auto", StringComparison.OrdinalIgnoreCase)
                    ? autoSelection
                    : "explicit",
                ["running_process_ids"] = CloneJsonArray(runningUefnProcesses),
                ["host_runtime_diagnostics"] = hostRuntimeDiagnostics,
                ["revision_control_ignore"] = revisionControlIgnore,
                ["manual_bridge_start_command"] = BuildUefnManualBridgeStartCommand(config),
                ["manual_bridge_python_console_command"] = BuildUefnManualBridgePythonConsoleCommand(config),
                ["manual_bridge_unreal_console_command"] = BuildUefnManualBridgeUnrealConsoleCommand(config),
                ["manual_bridge_script_path"] = BuildUefnManualBridgeScriptPath(config),
                ["package_bridge_python_console_command"] = BuildUefnPackageBridgePythonConsoleCommand(config),
                ["package_bridge_init_path"] = BuildUefnBridgePackageInitPath(config),
                ["http_bridge_python_console_command"] = BuildUefnHttpBridgePythonConsoleCommand(config),
                ["http_bridge_unreal_console_command"] = BuildUefnHttpBridgeUnrealConsoleCommand(config),
                ["http_bridge_script_path"] = BuildUefnHttpBridgeScriptPath(config),
                ["http_bridge_status_path"] = BuildUefnHttpBridgeStatusPath(config),
                ["http_bridge_probe"] = httpBridgeProbe.DeepClone(),
                ["python_activation_surface"] = autoPythonActivationSurface.DeepClone(),
                ["manual_bridge_activation"] = BuildUefnManualBridgeActivation(hostRuntimeDiagnostics)
            },
            ["assets"] = new JsonArray(assets.OrderBy(x => x, StringComparer.OrdinalIgnoreCase).Select(x => JsonValue.Create(x)).ToArray()),
            ["package_files"] = packageFiles
        };
        SaveJson(requestPath, request);
        File.WriteAllText(scriptPath, BuildUefnVerificationPython(requestPath, reportPath), Encoding.UTF8);
        var verifierSyntaxCheck = RunUefnPythonSyntaxCheck(config, scriptPath, "generated_uefn_verifier");
        if (request["verification_bridge"] is JsonObject verificationBridge)
        {
            verificationBridge["generated_verifier_syntax_check"] = verifierSyntaxCheck.DeepClone();
        }
        SaveJson(requestPath, request);
        if (!PythonSyntaxCheckPassed(verifierSyntaxCheck))
        {
            WriteUefnBridgeFailureReport(
                reportPath,
                "uefn.generated_verifier_python_syntax_failed",
                "Generated UEFN verification Python failed syntax compilation with the UEFN-bundled Python runtime.",
                new JsonObject
                {
                    ["request_path"] = requestPath,
                    ["verifier_script"] = scriptPath,
                    ["generated_verifier_syntax_check"] = verifierSyntaxCheck.DeepClone(),
                    ["host_runtime_diagnostics"] = hostRuntimeDiagnostics.DeepClone(),
                    ["revision_control_ignore"] = revisionControlIgnore.DeepClone()
                },
                UefnVerificationRuntimeName(effectiveRuntime));
            Console.WriteLine(reportPath);
            return 1;
        }

        if (IsFreshUefnLaunchRuntime(effectiveRuntime)
            && runningUefnProcesses.Count == 0
            && !Has(options, "allow-unstable-uefn-launch"))
        {
            WriteUefnBridgeFailureReport(
                reportPath,
                "uefn.unsafe_launch_runtime_requires_opt_in",
                "This UEFN verification runtime launches a fresh UnrealEditorFortnite process. Fresh UEFN launches are opt-in because previous startup and commandlet probes produced crashes or silent bridge activation failures. Use the manual pending bridge path, or pass --allow-unstable-uefn-launch only for an intentional diagnostic experiment.",
                new JsonObject
                {
                    ["request_path"] = requestPath,
                    ["verifier_script"] = scriptPath,
                    ["requested_runtime"] = requestedRuntime,
                    ["effective_runtime"] = effectiveRuntime,
                    ["safe_runtime"] = "pending",
                    ["safe_status_runtime"] = "pending-status",
                    ["manual_bridge_start_command"] = BuildUefnManualBridgeStartCommand(config),
                    ["manual_bridge_python_console_command"] = BuildUefnManualBridgePythonConsoleCommand(config),
                    ["manual_bridge_unreal_console_command"] = BuildUefnManualBridgeUnrealConsoleCommand(config),
                    ["manual_bridge_script_path"] = BuildUefnManualBridgeScriptPath(config),
                    ["package_bridge_python_console_command"] = BuildUefnPackageBridgePythonConsoleCommand(config),
                    ["package_bridge_init_path"] = BuildUefnBridgePackageInitPath(config),
                    ["http_bridge_python_console_command"] = BuildUefnHttpBridgePythonConsoleCommand(config),
                    ["http_bridge_unreal_console_command"] = BuildUefnHttpBridgeUnrealConsoleCommand(config),
                    ["http_bridge_script_path"] = BuildUefnHttpBridgeScriptPath(config),
                    ["http_bridge_probe"] = httpBridgeProbe.DeepClone(),
                    ["host_runtime_diagnostics"] = hostRuntimeDiagnostics.DeepClone(),
                    ["revision_control_ignore"] = revisionControlIgnore.DeepClone()
                },
                UefnVerificationRuntimeName(effectiveRuntime));
            AugmentUefnReportWithHostFilePreflight(reportPath, request);
            Console.WriteLine(reportPath);
            return 1;
        }

        var exit = effectiveRuntime switch
        {
            "commandlet" => RunUefnPythonCommandletVerification(config, scriptPath, reportPath, timeoutSeconds),
            "editor-script" => RunUefnEditorExecutePythonScriptVerification(config, scriptPath, reportPath, timeoutSeconds),
            "http-bridge" => RunUefnHttpBridgeVerification(config, requestPath, scriptPath, reportPath, timeoutSeconds),
            "reflection" => RunUefnAssetReflectionDigestVerification(config, request, requestPath, reportPath),
            "asset-registry" => RunUefnAssetRegistryCacheVerification(config, request, requestPath, reportPath),
            "remote" => RunUefnRemoteExistingPythonVerification(config, scriptPath, reportPath, uefnProjectMounts, timeoutSeconds),
            "startup" => RunUefnStartupPythonVerification(config, requestPath, scriptPath, reportPath, timeoutSeconds),
            "pending" => RunUefnPendingStartupVerification(
                config,
                requestPath,
                scriptPath,
                reportPath,
                timeoutSeconds,
                requestedRuntime.Equals("auto", StringComparison.OrdinalIgnoreCase) ? autoSelection : "explicit_pending_runtime"),
            _ => throw new InvalidOperationException($"Unhandled UEFN verification runtime: {effectiveRuntime}")
        };
        if (File.Exists(reportPath))
        {
            AugmentUefnReportWithHostFilePreflight(reportPath, request);
            if (effectiveRuntime.Equals("remote", StringComparison.OrdinalIgnoreCase))
            {
                TryQueuePendingStartupVerificationAfterRemoteFailure(config, requestPath, scriptPath, reportPath, timeoutSeconds);
            }
            Console.WriteLine(reportPath);
            var report = JsonNode.Parse(File.ReadAllText(reportPath))?.AsObject();
            if (!string.Equals((string?)report?["status"], "passed", StringComparison.OrdinalIgnoreCase))
            {
                return 1;
            }
        }
        else if (exit == 0)
        {
            Console.Error.WriteLine($"UEFN verification did not write a report: {reportPath}");
            return 1;
        }
        return exit;
    }

    private static void AddVerificationPackageFile(
        JsonArray packageFiles,
        Dictionary<string, int> packageFileIndexByKey,
        JsonObject packageFile,
        bool allowOverwrite)
    {
        var key = VerificationPackageFileKey(packageFile);
        if (allowOverwrite
            && !string.IsNullOrWhiteSpace(key)
            && packageFileIndexByKey.TryGetValue(key, out var existingIndex))
        {
            packageFiles[existingIndex] = packageFile;
            return;
        }

        if (!string.IsNullOrWhiteSpace(key))
        {
            packageFileIndexByKey[key] = packageFiles.Count;
        }
        packageFiles.Add(packageFile);
    }

    private static string VerificationPackageFileKey(JsonObject packageFile)
    {
        var destination = (string?)packageFile["destination_file"] ?? "";
        var destinationKey = NormalizeHostPathKey(destination);
        if (!string.IsNullOrWhiteSpace(destinationKey))
        {
            return $"destination:{destinationKey}";
        }

        var package = NormalizePackageKey((string?)packageFile["package"]);
        return string.IsNullOrWhiteSpace(package) ? "" : $"package:{package}";
    }

    private static Dictionary<string, JsonObject> BuildPostExportFileEvidenceByDestination(JsonObject packet)
    {
        var result = new Dictionary<string, JsonObject>(StringComparer.OrdinalIgnoreCase);
        var exportReportPath = (string?)packet["export"]?["reportPath"];
        if (string.IsNullOrWhiteSpace(exportReportPath) || !File.Exists(exportReportPath))
        {
            return result;
        }

        JsonObject? exportReport;
        try
        {
            exportReport = JsonNode.Parse(File.ReadAllText(exportReportPath))?.AsObject();
        }
        catch
        {
            return result;
        }
        if (exportReport is null)
        {
            return result;
        }

        foreach (var check in ((exportReport["post_export_file_checks"] as JsonArray) ?? []).OfType<JsonObject>())
        {
            var destination = (string?)check["destination_file"] ?? "";
            var key = NormalizeHostPathKey(destination);
            if (!string.IsNullOrWhiteSpace(key))
            {
                result[key] = check;
            }
        }

        foreach (var file in ((exportReport["expected_files"] as JsonArray) ?? []).OfType<JsonObject>())
        {
            var destination = (string?)file["destination_file"] ?? "";
            var key = NormalizeHostPathKey(destination);
            var sha256 = (string?)file["post_export_sha256"];
            if (string.IsNullOrWhiteSpace(key) || string.IsNullOrWhiteSpace(sha256) || result.ContainsKey(key))
            {
                continue;
            }

            result[key] = new JsonObject
            {
                ["checked_by"] = "host_after_execute_export",
                ["package"] = (string?)file["package"],
                ["destination_file"] = destination,
                ["inside_uefn_content"] = (bool?)file["post_export_inside_uefn_content"],
                ["exists"] = (bool?)file["post_export_exists"],
                ["size_bytes"] = (long?)file["post_export_size_bytes"],
                ["sha256"] = sha256,
                ["last_write_utc"] = (string?)file["post_export_last_write_utc"]
            };
        }

        return result;
    }

    private static void ApplyPostExportFileEvidence(JsonObject packageFile, IReadOnlyDictionary<string, JsonObject> postExportEvidence)
    {
        var destination = (string?)packageFile["destination_file"] ?? "";
        var key = NormalizeHostPathKey(destination);
        if (string.IsNullOrWhiteSpace(key) || !postExportEvidence.TryGetValue(key, out var evidence))
        {
            return;
        }

        packageFile["expected_destination_sha256"] = (string?)evidence["sha256"];
        packageFile["expected_destination_size_bytes"] = (long?)evidence["size_bytes"];
        packageFile["expected_destination_last_write_utc"] = (string?)evidence["last_write_utc"];
        packageFile["expected_destination_hash_source"] = (string?)evidence["checked_by"] ?? "host_after_execute_export";
    }

    private sealed record PacketAssetClassEvidence(string AssetClass, string Source);

    private static Dictionary<string, PacketAssetClassEvidence> BuildPacketAssetClassByPackage(JsonObject packet)
    {
        var result = new Dictionary<string, PacketAssetClassEvidence>(StringComparer.OrdinalIgnoreCase);
        AddAssetClassRecords(result, packet["plan"]?["assets"] as JsonArray, "packet_plan_asset");
        AddAssetClassRecords(result, packet["plan"]?["validation"]?["assets"] as JsonArray, "packet_validation_asset");
        AddAssetClassRecords(result, packet["plan"]?["commandlet_validation_baseline"]?["assets"] as JsonArray, "packet_commandlet_validation_baseline_asset");
        AddAssetClassRecords(result, packet["plan"]?["live_validation"]?["assets"] as JsonArray, "packet_live_validation_asset");
        AddAssetClassRecords(result, packet["plan"]?["package_files"] as JsonArray, "packet_package_file");
        AddAssetClassRecords(result, packet["export"]?["expectedFiles"] as JsonArray, "packet_export_expected_file");
        AddAssetClassRecords(result, packet["export"]?["expected_files"] as JsonArray, "packet_export_expected_file");
        return result;
    }

    private static void AddAssetClassRecords(Dictionary<string, PacketAssetClassEvidence> result, JsonArray? records, string source)
    {
        if (records is null)
        {
            return;
        }

        foreach (var record in records.OfType<JsonObject>())
        {
            var assetClass = FirstJsonString(record, "asset_class", "assetClass");
            if (string.IsNullOrWhiteSpace(assetClass))
            {
                continue;
            }

            var package = FirstJsonString(record, "package");
            if (string.IsNullOrWhiteSpace(package))
            {
                package = PackageFromObjectPath(FirstJsonString(record, "object_path", "objectPath", "asset_path", "assetPath", "requested_path", "requestedPath"));
            }

            if (!string.IsNullOrWhiteSpace(package))
            {
                result[NormalizePackageKey(package)] = new PacketAssetClassEvidence(assetClass, source);
            }
        }
    }

    private static string? FirstJsonString(JsonObject record, params string[] names)
    {
        foreach (var name in names)
        {
            var value = (string?)record[name];
            if (!string.IsNullOrWhiteSpace(value))
            {
                return value;
            }
        }

        return null;
    }

    private static string PackageFromObjectPath(string? objectPath)
    {
        var value = (objectPath ?? "").Trim();
        var dot = value.LastIndexOf('.');
        if (dot > "/Game/".Length)
        {
            return value[..dot];
        }

        return value;
    }

    private static void ApplyPacketAssetClassEvidence(JsonObject packageFile, IReadOnlyDictionary<string, PacketAssetClassEvidence> assetClassByPackage)
    {
        var package = (string?)packageFile["package"];
        if (string.IsNullOrWhiteSpace(package))
        {
            return;
        }

        var existingAssetClass = ((string?)packageFile["asset_class"] ?? "").Trim();
        var existingAssetClassSource = ((string?)packageFile["asset_class_source"] ?? "").Trim();
        if (!assetClassByPackage.TryGetValue(NormalizePackageKey(package), out var evidence) || string.IsNullOrWhiteSpace(evidence.AssetClass))
        {
            if (!string.IsNullOrWhiteSpace(existingAssetClass) && string.IsNullOrWhiteSpace(existingAssetClassSource))
            {
                packageFile["asset_class_source"] = "packet_package_file";
            }
            return;
        }

        if (!string.IsNullOrWhiteSpace(existingAssetClass))
        {
            if (string.IsNullOrWhiteSpace(existingAssetClassSource))
            {
                packageFile["asset_class_source"] = existingAssetClass.Equals(evidence.AssetClass, StringComparison.OrdinalIgnoreCase)
                    ? evidence.Source
                    : "packet_package_file";
            }
            return;
        }

        packageFile["asset_class"] = evidence.AssetClass;
        packageFile["asset_class_source"] = evidence.Source;
    }

    private static void RefreshVerificationPackageFileDestinationState(JsonObject packageFile, string uefnContentPath)
    {
        var destination = (string?)packageFile["destination_file"] ?? "";
        var exists = File.Exists(destination);
        packageFile["destination_exists"] = exists;
        packageFile["destination_state_checked_by"] = "host_before_uefn_verification_request";
        packageFile["destination_inside_uefn_content"] = IsUnder(destination, uefnContentPath);
        if (!exists)
        {
            packageFile.Remove("destination_size_bytes");
            packageFile.Remove("destination_sha256");
            packageFile.Remove("destination_last_write_utc");
            return;
        }

        var info = new FileInfo(destination);
        packageFile["destination_size_bytes"] = info.Length;
        packageFile["destination_sha256"] = Sha256File(destination);
        packageFile["destination_last_write_utc"] = info.LastWriteTimeUtc.ToString("O");
    }

    private static void AugmentUefnReportWithHostFilePreflight(string reportPath, JsonObject request)
    {
        var report = JsonNode.Parse(File.ReadAllText(reportPath))?.AsObject();
        if (report is null)
        {
            return;
        }

        var reportRuntime = (string?)report["runtime"] ?? "";
        var isReflectionRuntime = reportRuntime.Equals(
            "uefn_generated_verse_asset_reflection",
            StringComparison.OrdinalIgnoreCase)
            || reportRuntime.Equals(
                "uefn_generated_verse_asset_reflection_digest",
                StringComparison.OrdinalIgnoreCase);
        var isAssetRegistryRuntime = reportRuntime.Equals(
            "uefn_generated_asset_registry_cache",
            StringComparison.OrdinalIgnoreCase);
        var isHostGeneratedUefnRuntime = isReflectionRuntime || isAssetRegistryRuntime;

        if (report["bridge"] is not JsonObject bridge)
        {
            bridge = new JsonObject();
            report["bridge"] = bridge;
        }

        var requestBridge = request["verification_bridge"] as JsonObject;
        if (requestBridge?["host_runtime_diagnostics"] is JsonObject hostRuntimeDiagnostics)
        {
            bridge["host_runtime_diagnostics"] = hostRuntimeDiagnostics.DeepClone();
            bridge["manual_bridge_activation"] = BuildUefnManualBridgeActivation(hostRuntimeDiagnostics);
            if (!isHostGeneratedUefnRuntime
                && (bool?)hostRuntimeDiagnostics["restart_required_for_running_processes"] == true)
            {
                var manualBridgeCanRun = UefnManualBridgeCanRunInCurrentEditor(hostRuntimeDiagnostics);
                var localProjectPythonReloadRequired = (bool?)hostRuntimeDiagnostics["local_project_python_user_setting_reload_required"] == true;
                if (localProjectPythonReloadRequired && !manualBridgeCanRun)
                {
                    AppendReportIssueIfMissing(
                        report,
                        "error",
                        "uefn.running_editor_precedes_local_project_python_permission",
                        (string?)hostRuntimeDiagnostics["restart_reason"]
                        ?? "A running UEFN editor started before the local Valkyrie per-project Python permission was enabled for this project id; reopen the configured UEFN project before expecting Python interpreter initialization or bridge activation.");
                }
                AppendReportIssueIfMissing(
                    report,
                    "error",
                    "uefn.running_editor_precedes_bridge_config",
                    manualBridgeCanRun
                        ? "A running UEFN editor started before the latest startup/remote bridge config, so those automatic paths require an editor restart. The live log still shows Python initialized/enabled and the target project loaded, so package_bridge_python_console_command or manual_bridge_python_console_command can run in the current UEFN Python console, or manual_bridge_unreal_console_command can run in UE's console command box."
                        : (string?)hostRuntimeDiagnostics["restart_reason"]
                    ?? "A running UEFN editor must be restarted before the prepared Python remote-execution config can take effect.");
            }
        }
        if (requestBridge?["revision_control_ignore"] is JsonObject revisionControlIgnore)
        {
            bridge["revision_control_ignore"] = revisionControlIgnore.DeepClone();
            if (!isHostGeneratedUefnRuntime && !UefnBridgeRevisionControlIgnorePassed(revisionControlIgnore))
            {
                AppendReportIssueIfMissing(
                    report,
                    "error",
                    "uefn.bridge_revision_control_ignore_missing",
                    "UEFN verification bridge files are written under Content/Python, but the configured UEFN project .urcignore does not cover Content/Python. Run prepare-uefn-bridge before treating bridge-based verification as production-safe.");
            }
        }

        var existingChecks = report["file_checks"] as JsonArray;
        if (existingChecks is { Count: > 0 })
        {
            SaveJson(reportPath, report);
            return;
        }

        var packageFiles = request["package_files"] as JsonArray;
        if (packageFiles is null || packageFiles.Count == 0)
        {
            SaveJson(reportPath, report);
            return;
        }

        var contentRoot = (string?)request["uefn_content_path"] ?? "";
        var checks = new JsonArray();
        var hostPreflightIssueCount = 0;
        var hostPreflightPassedCheckCount = 0;
        var hostPreflightFailedCheckCount = 0;
        var hostPreflightIssueCodeCounts = new Dictionary<string, int>(StringComparer.OrdinalIgnoreCase);
        void AddHostPreflightIssue(string code, string message, string destination)
        {
            report["status"] = "failed";
            hostPreflightIssueCount++;
            hostPreflightIssueCodeCounts[code] = hostPreflightIssueCodeCounts.TryGetValue(code, out var count)
                ? count + 1
                : 1;
            if (report["issues"] is not JsonArray issues)
            {
                issues = new JsonArray();
                report["issues"] = issues;
            }

            issues.Add(new JsonObject
            {
                ["severity"] = "error",
                ["code"] = code,
                ["message"] = message,
                ["destination_file"] = destination
            });
        }

        foreach (var packageFile in packageFiles.OfType<JsonObject>())
        {
            var destination = (string?)packageFile["destination_file"] ?? "";
            var exists = File.Exists(destination);
            var expectedSha256 = (string?)packageFile["expected_destination_sha256"] ?? "";
            var expectedSizeBytes = (long?)packageFile["expected_destination_size_bytes"];
            var checkIssueCodes = new JsonArray();
            var check = new JsonObject
            {
                ["checked_by"] = isReflectionRuntime
                    ? "host_preflight_for_uefn_reflection"
                    : isAssetRegistryRuntime
                    ? "host_preflight_for_uefn_asset_registry"
                    : "host_preflight_before_uefn_python",
                ["package"] = (string?)packageFile["package"],
                ["destination_file"] = destination,
                ["inside_uefn_content"] = IsUnder(destination, contentRoot),
                ["exists"] = exists,
                ["expected_sha256"] = expectedSha256,
                ["expected_size_bytes"] = expectedSizeBytes,
                ["expected_hash_source"] = (string?)packageFile["expected_destination_hash_source"] ?? ""
            };

            void AddCheckIssue(string code, string message)
            {
                checkIssueCodes.Add(code);
                AddHostPreflightIssue(code, message, destination);
            }

            if (string.IsNullOrWhiteSpace(expectedSha256))
            {
                AddCheckIssue(
                    "uefn.host_preflight_expected_hash_missing",
                    "post-export expected file hash is missing before UEFN ingestion verification");
            }
            if (exists)
            {
                var info = new FileInfo(destination);
                var actualSha256 = Sha256File(destination);
                check["size_bytes"] = info.Length;
                check["sha256"] = actualSha256;
                if (!string.IsNullOrWhiteSpace(expectedSha256))
                {
                    check["sha256_matches_expected"] = string.Equals(actualSha256, expectedSha256, StringComparison.OrdinalIgnoreCase);
                    if ((bool?)check["sha256_matches_expected"] != true)
                    {
                        AddCheckIssue(
                            "uefn.host_preflight_file_hash_mismatch",
                            "host preflight found a migrated file hash mismatch before UEFN ingestion verification");
                    }
                }
                if (expectedSizeBytes.HasValue)
                {
                    check["size_matches_expected"] = info.Length == expectedSizeBytes.Value;
                    if ((bool?)check["size_matches_expected"] != true)
                    {
                        AddCheckIssue(
                            "uefn.host_preflight_file_size_mismatch",
                            "host preflight found a migrated file size mismatch before UEFN ingestion verification");
                    }
                }
            }
            else
            {
                AddCheckIssue(
                    "uefn.host_preflight_file_missing",
                    "host preflight could not find an expected migrated file before UEFN ingestion verification");
            }
            if ((bool?)check["inside_uefn_content"] != true)
            {
                AddCheckIssue(
                    "uefn.host_preflight_path_outside_content",
                    "host preflight found a destination outside the configured UEFN Content folder");
            }
            check["issue_codes"] = checkIssueCodes;
            check["blocking_issue_count"] = checkIssueCodes.Count;
            check["status"] = checkIssueCodes.Count == 0 ? "passed" : "failed";
            if (checkIssueCodes.Count == 0)
            {
                hostPreflightPassedCheckCount++;
            }
            else
            {
                hostPreflightFailedCheckCount++;
            }
            checks.Add(check);
        }

        report["file_checks"] = checks;
        var hostPreflightIssueCodeCountsJson = new JsonObject();
        foreach (var pair in hostPreflightIssueCodeCounts.OrderBy(pair => pair.Key, StringComparer.OrdinalIgnoreCase))
        {
            hostPreflightIssueCodeCountsJson[pair.Key] = pair.Value;
        }
        bridge["host_file_preflight"] = new JsonObject
        {
            ["status"] = "completed",
            ["checked_file_count"] = checks.Count,
            ["passed_file_count"] = hostPreflightPassedCheckCount,
            ["failed_file_count"] = hostPreflightFailedCheckCount,
            ["issue_count"] = hostPreflightIssueCount,
            ["issue_code_counts"] = hostPreflightIssueCodeCountsJson,
            ["note"] = isReflectionRuntime
                ? "Host file checks are diagnostic only; reflection verification passes only when UEFN generated project Verse reflection outputs for the running editor session and reflected every requested package."
                : isAssetRegistryRuntime
                ? "Host file checks are diagnostic only; asset-registry verification passes only when UEFN generated a current-session Asset Registry cache, indexed every requested package path, and either indexed nearby class metadata or the matching UEFN Content package still matches post-export SHA-256/size evidence and contains expected class metadata."
                : "Host file checks are diagnostic only; UEFN asset ingestion is not passed until UEFN Python loads the assets."
        };
        SaveJson(reportPath, report);
    }

    private static void AppendReportIssueIfMissing(JsonObject report, string severity, string code, string message)
    {
        if (report["issues"] is not JsonArray issues)
        {
            issues = new JsonArray();
            report["issues"] = issues;
        }

        if (issues
            .OfType<JsonObject>()
            .Any(issue => string.Equals((string?)issue["code"], code, StringComparison.OrdinalIgnoreCase)))
        {
            return;
        }

        if (severity.Equals("error", StringComparison.OrdinalIgnoreCase))
        {
            report["status"] = "failed";
        }

        issues.Add(new JsonObject
        {
            ["severity"] = severity,
            ["code"] = code,
            ["message"] = message
        });
    }

    private static int ReportUefnPendingStartupVerificationStatus(JsonObject config, Dictionary<string, List<string>> options)
    {
        var id = $"{DateTimeOffset.UtcNow:yyyyMMddHHmmss}-{Guid.NewGuid():N}"[..24];
        var reportPath = Path.Combine(StateRoot(), "reports", $"VerifyUefnPendingStatus-{id}.json");
        var contentPath = (string?)config["uefnContentPath"] ?? throw new InvalidOperationException("config.uefnContentPath is missing");
        var pendingPathOption = Get(options, "pending-path") ?? Get(options, "pending");
        var pendingPath = string.IsNullOrWhiteSpace(pendingPathOption)
            ? Path.Combine(contentPath, "Python", "codex_uefn_verify_pending.json")
            : pendingPathOption;
        if (!Path.IsPathRooted(pendingPath))
        {
            pendingPath = Path.GetFullPath(Path.Combine(WorkspaceRoot(), pendingPath));
        }

        var waitSeconds = ParseIntOption(Get(options, "wait-seconds") ?? Get(options, "watch-seconds") ?? "0", "--wait-seconds");
        if (waitSeconds < 0)
        {
            throw new InvalidOperationException("--wait-seconds must be zero or greater.");
        }
        var pollSeconds = ParseIntOption(Get(options, "poll-seconds") ?? "5", "--poll-seconds");
        if (pollSeconds < 1)
        {
            throw new InvalidOperationException("--poll-seconds must be at least 1.");
        }

        var uefnExe = ResolveUefnEditorExe(config);
        var hostRuntimeDiagnostics = BuildUefnVerificationHostRuntimeDiagnostics(config, uefnExe);
        var revisionControlIgnore = BuildUefnBridgeRevisionControlIgnoreStatus(config);
        var restartRequired = (bool?)hostRuntimeDiagnostics["restart_required_for_running_processes"] == true;
        var localProjectPythonReloadRequired = (bool?)hostRuntimeDiagnostics["local_project_python_user_setting_reload_required"] == true;
        var restartReason = ((string?)hostRuntimeDiagnostics["restart_reason"] ?? "").Trim();
        var manualBridgeCanRunInCurrentEditor = UefnManualBridgeCanRunInCurrentEditor(hostRuntimeDiagnostics);
        var manualBridgeCanActivateInCurrentEditor = UefnManualBridgeCanBeActivatedInCurrentEditor(hostRuntimeDiagnostics);

        DateTimeOffset? waitStartedUtc = null;
        DateTimeOffset? waitEndedUtc = null;
        var waitPollCount = 0;
        var waitOutcome = waitSeconds > 0 ? "timeout" : "not_requested";
        if (waitSeconds > 0)
        {
            waitStartedUtc = DateTimeOffset.UtcNow;
            var deadlineUtc = waitStartedUtc.Value.AddSeconds(waitSeconds);
            while (true)
            {
                waitPollCount++;
                var snapshot = ReadUefnPendingStartupVerificationSnapshot(pendingPath);
                if (snapshot.Passed)
                {
                    waitOutcome = "passed";
                    break;
                }
                if (snapshot.TerminalFailure)
                {
                    waitOutcome = "terminal_failure";
                    break;
                }
                if (restartRequired && !manualBridgeCanActivateInCurrentEditor)
                {
                    waitOutcome = "blocked_restart_required";
                    break;
                }

                var now = DateTimeOffset.UtcNow;
                if (now >= deadlineUtc)
                {
                    waitOutcome = "timeout";
                    break;
                }

                var sleepSeconds = Math.Min(pollSeconds, Math.Max(1, (int)Math.Ceiling((deadlineUtc - now).TotalSeconds)));
                System.Threading.Thread.Sleep(TimeSpan.FromSeconds(sleepSeconds));
            }
            waitEndedUtc = DateTimeOffset.UtcNow;
        }

        if (waitSeconds > 0)
        {
            hostRuntimeDiagnostics = BuildUefnVerificationHostRuntimeDiagnostics(config, uefnExe);
            restartRequired = (bool?)hostRuntimeDiagnostics["restart_required_for_running_processes"] == true;
            localProjectPythonReloadRequired = (bool?)hostRuntimeDiagnostics["local_project_python_user_setting_reload_required"] == true;
            restartReason = ((string?)hostRuntimeDiagnostics["restart_reason"] ?? "").Trim();
            manualBridgeCanRunInCurrentEditor = UefnManualBridgeCanRunInCurrentEditor(hostRuntimeDiagnostics);
            manualBridgeCanActivateInCurrentEditor = UefnManualBridgeCanBeActivatedInCurrentEditor(hostRuntimeDiagnostics);
        }

        var pendingDirectory = Path.GetDirectoryName(pendingPath) ?? Path.Combine(contentPath, "Python");
        var bridgeStatusPath = Path.Combine(pendingDirectory, "codex_uefn_verify_bridge_status.json");
        var httpBridgeStatusPath = BuildUefnHttpBridgeStatusPath(config);
        var httpBridgeProbe = ProbeUefnHttpVerificationBridge(TimeSpan.FromMilliseconds(500));
        var httpBridgeReady = string.Equals((string?)httpBridgeProbe["status"], "running", StringComparison.OrdinalIgnoreCase);
        var httpBridgeRuntimeState = BuildUefnHttpBridgeRuntimeState(config, uefnExe, httpBridgeProbe, hostRuntimeDiagnostics);
        var pythonActivationSurface = BuildUefnPythonActivationSurfaceDiagnostics(config, uefnExe, hostRuntimeDiagnostics, httpBridgeProbe);
        var pythonActivationStatus = ((string?)pythonActivationSurface["status"] ?? "").Trim();
        var pythonInterpreterNotInitialized = string.Equals(
            pythonActivationStatus,
            "python_enabled_interpreter_not_initialized",
            StringComparison.OrdinalIgnoreCase);
        var pythonActivationNotObserved = string.Equals(
            pythonActivationStatus,
            "python_available_activation_not_observed",
            StringComparison.OrdinalIgnoreCase);
        var issues = new JsonArray();
        var nextActions = new JsonArray();
        var manualBridgeActivation = BuildUefnManualBridgeActivation(hostRuntimeDiagnostics);
        var restartGate = new JsonObject
        {
            ["status"] = restartRequired
                ? manualBridgeCanRunInCurrentEditor
                    ? "manual_bridge_available"
                    : manualBridgeCanActivateInCurrentEditor
                        ? "manual_bridge_activation_available"
                        : "blocked"
                : "clear",
            ["restart_required"] = restartRequired,
            ["reason"] = restartRequired ? restartReason : "",
            ["running_uefn_process_count"] = (int?)hostRuntimeDiagnostics["running_uefn_process_count"] ?? 0,
            ["startup_reload_cutoff_utc"] = (string?)hostRuntimeDiagnostics["startup_reload_cutoff_utc"],
            ["startup_or_remote_requires_restart"] = restartRequired,
            ["local_project_python_permission_reload_required"] = localProjectPythonReloadRequired,
            ["manual_bridge_can_run_without_restart"] = manualBridgeCanRunInCurrentEditor,
            ["manual_bridge_can_activate_without_restart"] = manualBridgeCanActivateInCurrentEditor,
            ["manual_bridge_status"] = (string?)manualBridgeActivation["status"],
            ["can_complete_pending_startup_without_editor_restart"] = !restartRequired || manualBridgeCanRunInCurrentEditor || manualBridgeCanActivateInCurrentEditor
        };
        if (restartRequired)
        {
            restartGate["next_safe_command_after_restart"] = "verify-uefn --runtime pending-status --wait-seconds 30 --poll-seconds 2";
        }

        var bridge = new JsonObject
        {
            ["host_runtime_diagnostics"] = hostRuntimeDiagnostics,
            ["startup_restart_gate"] = restartGate,
            ["manual_bridge_activation"] = manualBridgeActivation,
            ["revision_control_ignore"] = revisionControlIgnore,
            ["manual_bridge_start_command"] = BuildUefnManualBridgeStartCommand(config),
            ["manual_bridge_python_console_command"] = BuildUefnManualBridgePythonConsoleCommand(config),
            ["manual_bridge_unreal_console_command"] = BuildUefnManualBridgeUnrealConsoleCommand(config),
            ["manual_bridge_script_path"] = BuildUefnManualBridgeScriptPath(config),
            ["package_bridge_python_console_command"] = BuildUefnPackageBridgePythonConsoleCommand(config),
            ["package_bridge_init_path"] = BuildUefnBridgePackageInitPath(config),
            ["http_bridge_python_console_command"] = BuildUefnHttpBridgePythonConsoleCommand(config),
            ["http_bridge_unreal_console_command"] = BuildUefnHttpBridgeUnrealConsoleCommand(config),
            ["http_bridge_script_path"] = BuildUefnHttpBridgeScriptPath(config),
            ["http_bridge_status_path"] = httpBridgeStatusPath,
            ["http_bridge_status_exists"] = !string.IsNullOrWhiteSpace(httpBridgeStatusPath) && File.Exists(httpBridgeStatusPath),
            ["http_bridge_probe"] = httpBridgeProbe.DeepClone(),
            ["http_bridge_runtime_state"] = httpBridgeRuntimeState,
            ["python_activation_surface"] = pythonActivationSurface,
            ["bridge_callback_policy"] = BuildUefnBridgeCallbackPolicy(uefnExe),
            ["startup_bridge_status_path"] = bridgeStatusPath,
            ["startup_bridge_status_exists"] = File.Exists(bridgeStatusPath)
        };
        if (File.Exists(bridgeStatusPath))
        {
            try
            {
                bridge["startup_bridge_status"] = JsonNode.Parse(File.ReadAllText(bridgeStatusPath))?.DeepClone();
            }
            catch (Exception ex)
            {
                bridge["startup_bridge_status_read_error"] = ex.Message;
            }
        }
        if (!string.IsNullOrWhiteSpace(httpBridgeStatusPath) && File.Exists(httpBridgeStatusPath))
        {
            try
            {
                bridge["http_bridge_status"] = JsonNode.Parse(File.ReadAllText(httpBridgeStatusPath))?.DeepClone();
            }
            catch (Exception ex)
            {
                bridge["http_bridge_status_read_error"] = ex.Message;
            }
        }

        var report = new JsonObject
        {
            ["schemaVersion"] = "1.0.0",
            ["tool"] = "CodexUefnTools.Cli",
            ["mode"] = "verify_uefn_pending_status",
            ["runtime"] = "uefn_editor_python_startup_pending_status",
            ["status"] = "failed",
            ["generatedUtc"] = DateTimeOffset.UtcNow.ToString("O"),
            ["pending_path"] = pendingPath,
            ["pending_exists"] = File.Exists(pendingPath),
            ["bridge"] = bridge,
            ["startup_restart_gate"] = restartGate.DeepClone(),
            ["issues"] = issues,
            ["nextActions"] = nextActions
        };
        if (waitSeconds > 0)
        {
            report["wait"] = new JsonObject
            {
                ["requested_seconds"] = waitSeconds,
                ["poll_seconds"] = pollSeconds,
                ["poll_count"] = waitPollCount,
                ["started_utc"] = waitStartedUtc?.ToString("O"),
                ["ended_utc"] = waitEndedUtc?.ToString("O"),
                ["outcome"] = waitOutcome
            };
        }

        void AddIssue(string code, string message)
        {
            issues.Add(new JsonObject
            {
                ["severity"] = "error",
                ["code"] = code,
                ["message"] = message
            });
        }

        if (!UefnBridgeRevisionControlIgnorePassed(revisionControlIgnore))
        {
            AddIssue(
                "uefn.pending_bridge_revision_control_ignore_missing",
                "The queued/manual UEFN verification bridge uses Content/Python files, but the UEFN project .urcignore does not cover Content/Python. Run prepare-uefn-bridge before treating pending bridge verification as production-safe.");
        }

        if (!File.Exists(pendingPath))
        {
            AddIssue("uefn.pending_startup_verification_missing", "No queued UEFN startup verification request exists at the pending bridge path.");
            SaveJson(reportPath, report);
            Console.WriteLine(reportPath);
            return 1;
        }

        JsonObject? pending = null;
        try
        {
            pending = JsonNode.Parse(File.ReadAllText(pendingPath))?.AsObject();
        }
        catch (Exception ex)
        {
            AddIssue("uefn.pending_startup_verification_unreadable", $"Queued UEFN startup verification JSON could not be read: {ex.Message}");
        }

        if (pending is null)
        {
            SaveJson(reportPath, report);
            Console.WriteLine(reportPath);
            return 1;
        }

        report["pending"] = pending.DeepClone();
        var pendingStatus = ((string?)pending["status"] ?? "").Trim().ToLowerInvariant();
        var pendingSyntaxStatus = ((string?)pending["python_syntax_status"] ?? "").Trim().ToLowerInvariant();
        if (pendingSyntaxStatus == "failed")
        {
            AddIssue("uefn.pending_startup_python_syntax_failed", "The queued UEFN startup verifier or bridge failed syntax compilation before UEFN startup verification could run.");
        }
        var requestId = (string?)pending["request_id"] ?? "";
        var expectedRequestId = Get(options, "request-id");
        if (!string.IsNullOrWhiteSpace(expectedRequestId) && !string.Equals(expectedRequestId, requestId, StringComparison.OrdinalIgnoreCase))
        {
            AddIssue("uefn.pending_startup_verification_request_mismatch", $"Queued UEFN startup verification request_id '{requestId}' does not match expected request_id '{expectedRequestId}'.");
        }

        var linkedReportPath = (string?)pending["report_path"] ?? "";
        JsonObject? linkedReport = null;
        if (!string.IsNullOrWhiteSpace(linkedReportPath) && File.Exists(linkedReportPath))
        {
            try
            {
                linkedReport = JsonNode.Parse(File.ReadAllText(linkedReportPath))?.AsObject();
            }
            catch (Exception ex)
            {
                AddIssue("uefn.pending_startup_verification_report_unreadable", $"Linked UEFN verification report could not be read: {ex.Message}");
            }
        }

        var linkedStatus = (string?)linkedReport?["status"] ?? "";
        var linkedPendingProvenancePassed = PendingStartupReportProvenancePassed(
            pending,
            linkedReport,
            pendingPath,
            out var linkedPendingProvenanceReason);
        report["linked_report"] = new JsonObject
        {
            ["path"] = linkedReportPath,
            ["exists"] = !string.IsNullOrWhiteSpace(linkedReportPath) && File.Exists(linkedReportPath),
            ["status"] = linkedStatus,
            ["runtime"] = (string?)linkedReport?["runtime"],
            ["bridge_mode"] = (string?)linkedReport?["bridge"]?["mode"],
            ["request_id"] = (string?)linkedReport?["bridge"]?["request_id"],
            ["pending_file"] = (string?)linkedReport?["bridge"]?["pending_file"],
            ["issue_count"] = linkedReport?["issues"] is JsonArray linkedIssues ? linkedIssues.Count : null,
            ["pending_provenance_passed"] = linkedPendingProvenancePassed,
            ["pending_provenance_reason"] = linkedPendingProvenanceReason
        };

        if (pendingStatus is "queued" or "pending" or "retry")
        {
            AddIssue("uefn.pending_startup_verification_not_completed", "The UEFN startup verification request is still queued and has not produced a passing in-UEFN report.");
            var runningEditorCount = (int?)hostRuntimeDiagnostics["running_uefn_process_count"] ?? 0;
            if ((bool?)hostRuntimeDiagnostics["restart_required_for_running_processes"] == true)
            {
                if (manualBridgeCanRunInCurrentEditor || manualBridgeCanActivateInCurrentEditor)
                {
                    AddIssue(
                        manualBridgeCanRunInCurrentEditor
                            ? "uefn.pending_manual_bridge_required_current_editor"
                            : "uefn.pending_manual_bridge_activation_required",
                        manualBridgeCanRunInCurrentEditor
                            ? "The open UEFN editor predates the latest startup/remote bridge config, but its live log shows Python initialized/enabled and the configured project loaded. Run package_bridge_python_console_command or manual_bridge_python_console_command in the currently open UEFN Python console, or manual_bridge_unreal_console_command in UE's console command box; restart is only required for the startup/remote auto path."
                            : "The open UEFN editor predates the latest startup/remote bridge config and does not have a proven initialized Python surface. Keep the pending verifier failed closed until interpreter initialization, a running HTTP bridge, a Python remote node, or a matching in-UEFN bridge report is observed.");
                }
                else if ((bool?)hostRuntimeDiagnostics["local_project_python_user_setting_reload_required"] == true)
                {
                    AddIssue(
                        "uefn.pending_local_project_python_permission_reload_required",
                        string.IsNullOrWhiteSpace(restartReason)
                            ? "A running UEFN editor started before the local Valkyrie per-project Python permission was enabled for this project id; reopen the configured UEFN project before expecting the queued verifier, Python interpreter initialization, or manual bridge activation."
                            : restartReason);
                    AddIssue(
                        "uefn.pending_startup_verification_requires_editor_restart",
                        string.IsNullOrWhiteSpace(restartReason)
                            ? "A running UEFN editor must be restarted before the queued startup verifier can be expected to run inside UEFN."
                            : restartReason);
                }
                else
                {
                    AddIssue(
                        "uefn.pending_startup_verification_requires_editor_restart",
                        string.IsNullOrWhiteSpace(restartReason)
                            ? "A running UEFN editor must be restarted before the queued startup verifier can be expected to run inside UEFN."
                            : restartReason);
                }
            }
            else if (runningEditorCount <= 0 && !httpBridgeReady)
            {
                AddIssue(
                    "uefn.pending_bridge_requires_open_uefn_editor",
                    "No running UEFN editor or live HTTP verification bridge is available to execute the queued verifier. Open the configured UEFN project and start the HTTP bridge or manual pending bridge from UEFN.");
            }
            else if ((bool?)bridge["startup_bridge_status_exists"] != true
                && runningEditorCount > 0
                && hostRuntimeDiagnostics["editor_log_evidence"] is JsonObject logEvidence
                && (bool?)logEvidence["python_enabled"] == true
                && (bool?)logEvidence["startup_script_logged"] != true
                && (bool?)logEvidence["init_unreal_logged"] != true
                && (bool?)logEvidence["codex_bridge_logged"] != true
                && (bool?)logEvidence["python_remote_execution_logged"] != true)
            {
                if ((bool?)logEvidence["python_interpreter_initialized"] != true)
                {
                    if (manualBridgeCanActivateInCurrentEditor)
                    {
                        AddIssue(
                            "uefn.pending_manual_bridge_activation_required",
                            "UEFN is running and its log shows the Python setting enabled, but this session did not log Python interpreter initialization, the startup-script runner, the configured Codex startup/init bridge, or Python remote execution. Do not treat settings-level Python as a bridge-capable runtime; package-load verification remains failed until UEFN writes a matching bridge result.");
                    }
                    else
                    {
                        AddIssue(
                            "uefn.pending_python_interpreter_not_initialized",
                            "UEFN is running and its log shows the Python setting enabled, but this session did not log Python interpreter initialization, the startup-script runner, the configured Codex startup/init bridge, or Python remote execution. This is a settings-only Python state, not a bridge-capable runtime.");
                    }
                }
                else
                {
                    AddIssue(
                        "uefn.pending_startup_bridge_not_loaded_by_uefn",
                        "UEFN is running and its log shows Python initialized/enabled, but this session did not log the configured Codex startup/init bridge and did not advertise Python remote execution. This is a UEFN runtime activation limitation for the current install; run the package or manual bridge command inside UEFN's Python console instead of using crash-prone fresh-launch diagnostics.");
                }
            }
        }
        else if (pendingStatus == "running")
        {
            AddIssue("uefn.pending_startup_verification_running", "The UEFN startup verification request is marked running and has not produced a passing in-UEFN report yet.");
        }
        else if (pendingStatus == "failed")
        {
            AddIssue("uefn.pending_startup_verification_failed", "The UEFN startup verification request completed with failure status.");
        }
        else if (pendingStatus == "completed")
        {
            if (linkedReport is null)
            {
                AddIssue("uefn.pending_startup_verification_report_missing", "The pending request is completed but the linked UEFN verification report is missing.");
            }
            else if (!string.Equals(linkedStatus, "passed", StringComparison.OrdinalIgnoreCase))
            {
                AddIssue("uefn.pending_startup_verification_report_failed", $"The pending request is completed but the linked UEFN verification report status is '{linkedStatus}'.");
            }
            else if (!linkedPendingProvenancePassed)
            {
                AddIssue(
                    "uefn.pending_startup_verification_report_provenance_failed",
                    $"The pending request is completed and the linked report is passed, but the linked report does not prove it came from the queued UEFN startup bridge: {linkedPendingProvenanceReason}");
            }
        }
        else
        {
            AddIssue("uefn.pending_startup_verification_status_unknown", $"Queued UEFN startup verification has unrecognized status '{pendingStatus}'.");
        }

        if (issues.Count == 0)
        {
            report["status"] = "passed";
        }
        else if (httpBridgeReady)
        {
            nextActions.Add("Run verify-uefn --packet <packet-id-or-path> --runtime http-bridge for a live in-UEFN verification through the running HTTP bridge.");
            nextActions.Add("For this already queued startup/manual request, run the manual bridge command or queue a fresh http-bridge verification for the same packet.");
        }
        else if (manualBridgeCanRunInCurrentEditor)
        {
            nextActions.Add("Run http_bridge_python_console_command in the currently open UEFN Python console to start the live HTTP verifier, then run verify-uefn --packet <packet-id-or-path> --runtime http-bridge.");
            nextActions.Add("Run package_bridge_python_console_command or manual_bridge_python_console_command in the currently open UEFN Python console, or manual_bridge_unreal_console_command in UE's console command box.");
            nextActions.Add("Then run: verify-uefn --runtime pending-status --wait-seconds 30 --poll-seconds 2");
            if (restartRequired)
            {
                nextActions.Add("Restart UEFN only if you want startup/remote auto bridge activation instead of the manual console bridge.");
            }
        }
        else if (restartRequired)
        {
            nextActions.Add("Restart or open the configured UEFN project so it can load the current Python bridge config.");
            if (pythonInterpreterNotInitialized)
            {
                nextActions.Add("After the reopen, rerun uefn-readiness; do not run package/manual bridge commands unless the report proves Python interpreter initialization, a running HTTP bridge, a Python remote node, or another real in-editor activation surface.");
                nextActions.Add("Use verify-uefn --runtime reflection only as partial UEFN-generated visibility evidence while the editor remains settings-only.");
            }
            else if (manualBridgeCanRunInCurrentEditor || manualBridgeCanActivateInCurrentEditor || pythonActivationNotObserved)
            {
                nextActions.Add("If no Python remote node appears after the reopen, start package/manual/HTTP bridge verification only from a proven in-editor Python activation surface.");
            }
            else
            {
                nextActions.Add("After the reopen, rerun uefn-readiness and require a concrete runtime surface before package-load verification can pass.");
            }
            nextActions.Add("After restart, run: verify-uefn --runtime pending-status --wait-seconds 30 --poll-seconds 2");
        }
        else if (pythonInterpreterNotInitialized)
        {
            nextActions.Add("Do not run package/manual bridge commands as if this editor is bridge-ready; current live evidence is settings-level Python without interpreter initialization.");
            nextActions.Add("Find or enable a real in-editor Python activation surface, then rerun uefn-readiness and start HTTP/manual bridge verification only after that surface is proven.");
            nextActions.Add("Use verify-uefn --runtime reflection only as partial UEFN-generated visibility evidence until full package-load verification is available.");
        }
        else if (pendingStatus is "queued" or "pending" or "retry")
        {
            nextActions.Add("Open the configured UEFN project and run http_bridge_python_console_command in UEFN's Python console, then use verify-uefn --packet <packet-id-or-path> --runtime http-bridge.");
            nextActions.Add("Alternatively, run package_bridge_python_console_command or manual_bridge_python_console_command in UEFN's Python console, or manual_bridge_unreal_console_command in UE's console command box to complete this queued pending request, but only when the editor exposes a real initialized Python surface.");
            nextActions.Add("Then run: verify-uefn --runtime pending-status --wait-seconds 30 --poll-seconds 2");
        }

        SaveJson(reportPath, report);
        Console.WriteLine(reportPath);
        return string.Equals((string?)report["status"], "passed", StringComparison.OrdinalIgnoreCase) ? 0 : 1;
    }

    private static UefnPendingStartupVerificationSnapshot ReadUefnPendingStartupVerificationSnapshot(string pendingPath)
    {
        if (!File.Exists(pendingPath))
        {
            return new UefnPendingStartupVerificationSnapshot(false, false);
        }

        JsonObject? pending;
        try
        {
            pending = JsonNode.Parse(File.ReadAllText(pendingPath))?.AsObject();
        }
        catch
        {
            return new UefnPendingStartupVerificationSnapshot(false, false);
        }

        if (pending is null)
        {
            return new UefnPendingStartupVerificationSnapshot(false, false);
        }

        var pendingSyntaxStatus = ((string?)pending["python_syntax_status"] ?? "").Trim();
        if (pendingSyntaxStatus.Equals("failed", StringComparison.OrdinalIgnoreCase))
        {
            return new UefnPendingStartupVerificationSnapshot(false, true);
        }

        var pendingStatus = ((string?)pending["status"] ?? "").Trim();
        var linkedReportPath = (string?)pending["report_path"] ?? "";
        JsonObject? linkedReport = null;
        if (!string.IsNullOrWhiteSpace(linkedReportPath) && File.Exists(linkedReportPath))
        {
            try
            {
                linkedReport = JsonNode.Parse(File.ReadAllText(linkedReportPath))?.AsObject();
            }
            catch
            {
                linkedReport = null;
            }
        }

        if (pendingStatus.Equals("completed", StringComparison.OrdinalIgnoreCase))
        {
            var passed = PendingStartupReportProvenancePassed(
                pending,
                linkedReport,
                pendingPath,
                out _);
            return new UefnPendingStartupVerificationSnapshot(passed, !passed);
        }

        if (pendingStatus.Equals("failed", StringComparison.OrdinalIgnoreCase))
        {
            return new UefnPendingStartupVerificationSnapshot(false, true);
        }

        return new UefnPendingStartupVerificationSnapshot(false, false);
    }

    private readonly record struct UefnPendingStartupVerificationSnapshot(bool Passed, bool TerminalFailure);

    private static bool PendingStartupReportProvenancePassed(
        JsonObject? pending,
        JsonObject? linkedReport,
        string pendingPath,
        out string reason)
    {
        reason = "";
        if (pending is null)
        {
            reason = "pending request is missing";
            return false;
        }
        if (linkedReport is null)
        {
            reason = "linked report is missing";
            return false;
        }

        var linkedStatus = ((string?)linkedReport["status"] ?? "").Trim();
        if (!linkedStatus.Equals("passed", StringComparison.OrdinalIgnoreCase))
        {
            reason = $"linked report status is '{linkedStatus}'";
            return false;
        }

        var pendingRuntime = ((string?)pending["runtime"] ?? "").Trim();
        var linkedRuntime = ((string?)linkedReport["runtime"] ?? "").Trim();
        if (!pendingRuntime.Equals("uefn_editor_python_startup_pending_bridge", StringComparison.OrdinalIgnoreCase)
            || !linkedRuntime.Equals(pendingRuntime, StringComparison.OrdinalIgnoreCase))
        {
            reason = $"runtime mismatch pending='{pendingRuntime}' linked='{linkedRuntime}'";
            return false;
        }

        var pendingBridgeMode = ((string?)pending["bridge_mode"] ?? "").Trim();
        var linkedBridgeMode = ((string?)linkedReport["bridge"]?["mode"] ?? "").Trim();
        if (!pendingBridgeMode.Equals("project_startup_pending_json_init_unreal", StringComparison.OrdinalIgnoreCase)
            || !linkedBridgeMode.Equals(pendingBridgeMode, StringComparison.OrdinalIgnoreCase))
        {
            reason = $"bridge mode mismatch pending='{pendingBridgeMode}' linked='{linkedBridgeMode}'";
            return false;
        }

        var pendingRequestId = ((string?)pending["request_id"] ?? "").Trim();
        var linkedRequestId = ((string?)linkedReport["bridge"]?["request_id"] ?? "").Trim();
        if (string.IsNullOrWhiteSpace(pendingRequestId)
            || !linkedRequestId.Equals(pendingRequestId, StringComparison.OrdinalIgnoreCase))
        {
            reason = $"request id mismatch pending='{pendingRequestId}' linked='{linkedRequestId}'";
            return false;
        }

        var pendingRequestPath = ((string?)pending["request_path"] ?? "").Trim();
        var linkedRequestPath = ((string?)linkedReport["request_path"] ?? "").Trim();
        if (string.IsNullOrWhiteSpace(pendingRequestPath)
            || string.IsNullOrWhiteSpace(linkedRequestPath)
            || !NormalizeHostPathKey(linkedRequestPath).Equals(NormalizeHostPathKey(pendingRequestPath), StringComparison.OrdinalIgnoreCase))
        {
            reason = $"request path mismatch pending='{pendingRequestPath}' linked='{linkedRequestPath}'";
            return false;
        }

        var linkedPendingFile = ((string?)linkedReport["bridge"]?["pending_file"] ?? "").Trim();
        if (string.IsNullOrWhiteSpace(linkedPendingFile)
            || !NormalizeHostPathKey(linkedPendingFile).Equals(NormalizeHostPathKey(pendingPath), StringComparison.OrdinalIgnoreCase))
        {
            reason = $"pending file mismatch expected='{pendingPath}' linked='{linkedPendingFile}'";
            return false;
        }

        if ((bool?)linkedReport["unknown_is_pass"] != false)
        {
            reason = "linked report did not preserve unknown_is_pass=false";
            return false;
        }

        if ((bool?)linkedReport["project_context"]?["identity_verified"] != true)
        {
            reason = "linked report did not verify the UEFN project identity";
            return false;
        }

        reason = "passed";
        return true;
    }

    private static bool ReportHasIssue(JsonObject report, string code)
    {
        return ((report["issues"] as JsonArray) ?? [])
            .OfType<JsonObject>()
            .Any(issue => string.Equals((string?)issue["code"], code, StringComparison.OrdinalIgnoreCase));
    }

    private static string NormalizeUefnVerificationRuntime(string runtime)
    {
        var normalized = runtime.Trim().ToLowerInvariant();
        return normalized switch
        {
            "" or "auto" => "auto",
            "commandlet" or "python-commandlet" or "python_script_commandlet" => "commandlet",
            "http-bridge" or "http" or "live-http" or "live-bridge" or "verification-bridge" or "uefn-http-bridge" => "http-bridge",
            "reflection" or "asset-reflection" or "verse-reflection" or "verse-digest" or "asset-digest" => "reflection",
            "asset-registry" or "registry" or "uefn-asset-registry" or "asset-registry-cache" or "cached-asset-registry" => "asset-registry",
            "remote" or "live" or "editor" or "live-editor" or "remote-execution" => "remote",
            "editor-script" or "execute-python-script" or "execute-python" or "editor-execute-python" or "editor-exec" => "editor-script",
            "startup" or "startup-bridge" or "editor-startup" => "startup",
            "pending" or "manual" or "manual-bridge" or "manual-pending" or "defer" or "deferred" or "startup-pending" or "pending-startup" => "pending",
            "pending-status" or "status" or "startup-status" or "pending_startup_status" => "pending-status",
            _ => throw new InvalidOperationException($"Unsupported --runtime for verify-uefn: {runtime}. Use auto, http-bridge, remote, reflection, asset-registry, manual, pending, pending-status, editor-script, startup, or commandlet.")
        };
    }

    private static string UefnVerificationRuntimeName(string runtime)
        => runtime switch
        {
            "commandlet" => "uefn_python_script_commandlet",
            "http-bridge" => "uefn_editor_python_http_bridge",
            "reflection" => "uefn_generated_verse_asset_reflection",
            "asset-registry" => "uefn_generated_asset_registry_cache",
            "remote" => "uefn_editor_python_remote_execution",
            "editor-script" => "uefn_editor_execute_python_script",
            "startup" => "uefn_editor_python_startup_bridge",
            "pending" => "uefn_editor_python_startup_pending_bridge",
            "pending-status" => "uefn_editor_python_startup_pending_status",
            _ => runtime
        };

    private static bool IsFreshUefnLaunchRuntime(string runtime)
        => runtime.Equals("commandlet", StringComparison.OrdinalIgnoreCase)
           || runtime.Equals("editor-script", StringComparison.OrdinalIgnoreCase)
           || runtime.Equals("startup", StringComparison.OrdinalIgnoreCase);

    private static JsonObject BuildUefnBridgeCallbackPolicy(string uefnExe)
    {
        var policy = new JsonObject
        {
            ["status"] = "configured",
            ["purpose"] = "verification-only pending/manual UEFN bridge scheduling",
            ["preferred_runtime_api"] = "unreal.register_slate_pre_tick_callback",
            ["fallback_runtime_apis"] = new JsonArray(
                "unreal.register_ticker_callback",
                "unreal.register_slate_post_tick_callback"),
            ["registered_status_event"] = "callback_registered",
            ["registered_status_fields"] = new JsonArray("callback_api", "callback_interval_seconds"),
            ["unregisters_callback_after_terminal_state"] = true,
            ["unsupported_behavior"] = "fail closed with uefn.startup_bridge_bootstrap_failed"
        };

        var typeHintPath = ResolveUefnPythonTypeHintPath(uefnExe);
        var typeHintCheck = new JsonObject
        {
            ["path"] = typeHintPath,
            ["exists"] = !string.IsNullOrWhiteSpace(typeHintPath) && File.Exists(typeHintPath)
        };

        if (!string.IsNullOrWhiteSpace(typeHintPath) && File.Exists(typeHintPath))
        {
            try
            {
                var text = File.ReadAllText(typeHintPath, Encoding.UTF8);
                typeHintCheck["register_slate_pre_tick_callback"] = text.Contains("register_slate_pre_tick_callback", StringComparison.Ordinal);
                typeHintCheck["unregister_slate_pre_tick_callback"] = text.Contains("unregister_slate_pre_tick_callback", StringComparison.Ordinal);
                typeHintCheck["register_slate_post_tick_callback"] = text.Contains("register_slate_post_tick_callback", StringComparison.Ordinal);
                typeHintCheck["unregister_slate_post_tick_callback"] = text.Contains("unregister_slate_post_tick_callback", StringComparison.Ordinal);
                typeHintCheck["register_ticker_callback"] = text.Contains("register_ticker_callback", StringComparison.Ordinal);
                typeHintCheck["evidence"] = "local_installed_uefn_python_type_hints";
            }
            catch (Exception ex)
            {
                typeHintCheck["read_error"] = ex.Message;
            }
        }

        policy["local_type_hint_check"] = typeHintCheck;
        return policy;
    }

    private static string ResolveUefnPythonTypeHintPath(string uefnExe)
    {
        try
        {
            if (string.IsNullOrWhiteSpace(uefnExe))
            {
                return "";
            }

            var win64Dir = Path.GetDirectoryName(uefnExe);
            var binariesDir = win64Dir is null ? null : Directory.GetParent(win64Dir);
            var fortniteGameDir = binariesDir?.Parent;
            var fortniteRoot = fortniteGameDir?.Parent;
            if (fortniteRoot is null)
            {
                return "";
            }

            return Path.Combine(
                fortniteRoot.FullName,
                "Engine",
                "Plugins",
                "Experimental",
                "PythonScriptPlugin",
                "Content",
                "Python",
                "test_type_hints.py");
        }
        catch
        {
            return "";
        }
    }

    private static JsonObject BuildUefnPythonActivationSurfaceDiagnostics(
        JsonObject config,
        string uefnExe,
        JsonObject? hostRuntimeDiagnostics = null,
        JsonObject? httpBridgeProbe = null)
    {
        var effectiveHostDiagnostics = hostRuntimeDiagnostics ?? BuildUefnVerificationHostRuntimeDiagnostics(config, uefnExe);
        var effectiveHttpProbe = httpBridgeProbe ?? ProbeUefnHttpVerificationBridge(TimeSpan.FromMilliseconds(500));
        var logEvidence = effectiveHostDiagnostics["editor_log_evidence"] as JsonObject;
        var runningEditorCount = (int?)effectiveHostDiagnostics["running_uefn_process_count"] ?? 0;
        var pythonEnabled = (bool?)logEvidence?["python_enabled"] == true;
        var pythonInterpreterInitialized = (bool?)logEvidence?["python_interpreter_initialized"] == true;
        var targetProjectLogged = (bool?)logEvidence?["target_project_logged"] == true;
        var pythonLifecycleDynamic = (bool?)logEvidence?["python_lifecycle_dynamic_config_logged"] == true;
        var pythonEnabledViaUserSettingsLog = (bool?)logEvidence?["python_enabled_via_user_settings_log"] == true;
        var pythonEnabledViaEnableCommandLineLog = (bool?)logEvidence?["python_enabled_via_enable_command_line_log"] == true;
        var pythonEnabledViaForceCommandLineLog = (bool?)logEvidence?["python_enabled_via_force_command_line_log"] == true;
        var startupScriptsRunnerLogged = (bool?)logEvidence?["python_startup_scripts_runner_logged"] == true;
        var startupScriptLogged = (bool?)logEvidence?["startup_script_logged"] == true;
        var initUnrealLogged = (bool?)logEvidence?["init_unreal_logged"] == true;
        var codexBridgeLogged = (bool?)logEvidence?["codex_bridge_logged"] == true;
        var manualCommandObserved = (bool?)logEvidence?["manual_python_command_observed"] == true;
        var remoteExecutionLogged = (bool?)logEvidence?["python_remote_execution_logged"] == true;
        var remoteExecutionErrorLogged = (bool?)logEvidence?["python_remote_execution_error_logged"] == true;
        var remoteExecutionBroadcastFailed = (bool?)logEvidence?["python_remote_execution_broadcast_failed"] == true;
        var pythonPluginInitializationWarningLogged = (bool?)logEvidence?["python_plugin_initialization_warning_logged"] == true;
        var pythonStartupScriptErrorLogged = (bool?)logEvidence?["python_startup_script_error_logged"] == true;
        var httpBridgeRunning = string.Equals((string?)effectiveHttpProbe["status"], "running", StringComparison.OrdinalIgnoreCase);
        var verseMessageServer = effectiveHostDiagnostics["verse_message_server"] as JsonObject ?? new JsonObject();
        var verseMessageServerActive = string.Equals((string?)verseMessageServer["status"], "verse_message_server_active", StringComparison.OrdinalIgnoreCase);
        var pythonRemoteExecutionSocketStatus = (string?)effectiveHostDiagnostics["python_remote_execution_socket_status"] ?? "";
        var pythonRemoteExecutionSocketBound = (bool?)effectiveHostDiagnostics["python_remote_execution_socket_bound_by_uefn"] == true;
        var pythonRemoteExecutionSocketIssue = (string?)effectiveHostDiagnostics["python_remote_execution_socket_issue"] ?? "";
        var localProjectPythonSetting = effectiveHostDiagnostics["local_project_python_user_setting"] as JsonObject
            ?? BuildUefnLocalProjectPythonUserSettingDiagnostics(config);
        var localProjectPythonEnabled = (bool?)localProjectPythonSetting["enabled"];
        var localProjectPythonStatus = (string?)localProjectPythonSetting["status"] ?? "";
        var localEditorPythonMode = effectiveHostDiagnostics["local_editor_python_mode"] as JsonObject
            ?? BuildUefnLocalEditorPythonModeDiagnostics();
        var valkyrieRestrictiveMode = (bool?)localEditorPythonMode["bValkyrieRestrictiveMode"];
        var valkyrieMode = (bool?)localEditorPythonMode["bValkyrieMode"];
        var enablePythonOverride = (string?)localEditorPythonMode["enablePythonOverride"] ?? "";
        var runningProcessesWithEnablePythonArg = (int?)effectiveHostDiagnostics["running_uefn_processes_with_enable_python_arg_count"] ?? 0;
        var runningProcessesWithForceEnablePythonArg = (int?)effectiveHostDiagnostics["running_uefn_processes_with_force_enable_python_arg_count"] ?? 0;
        var runningProcessesWithDisablePythonArg = (int?)effectiveHostDiagnostics["running_uefn_processes_with_disable_python_arg_count"] ?? 0;
        var runningProcessesWithExecutePythonScriptArg = (int?)effectiveHostDiagnostics["running_uefn_processes_with_execute_python_script_arg_count"] ?? 0;
        var remoteExecutionActivationObserved = remoteExecutionLogged && !remoteExecutionErrorLogged;
        var fullPackageLoadVerificationAvailable = httpBridgeRunning || codexBridgeLogged;
        var pythonActivationProbe = effectiveHostDiagnostics["python_activation_probe"] as JsonObject
            ?? BuildUefnPythonActivationProbeEvidence(config, effectiveHostDiagnostics);
        var pythonActivationProbeObserved = string.Equals((string?)pythonActivationProbe["status"], "observed_current_session", StringComparison.OrdinalIgnoreCase)
            && (bool?)pythonActivationProbe["current_session_observed"] == true
            && (bool?)pythonActivationProbe["probe_failed"] != true;

        var activationObserved = startupScriptLogged
            || initUnrealLogged
            || codexBridgeLogged
            || (manualCommandObserved && codexBridgeLogged)
            || remoteExecutionActivationObserved
            || pythonActivationProbeObserved;
        var status = httpBridgeRunning
            ? "http_bridge_running"
            : startupScriptLogged
                || initUnrealLogged
                || codexBridgeLogged
                || (manualCommandObserved && codexBridgeLogged)
                || remoteExecutionActivationObserved
                ? "python_activation_observed"
                : pythonActivationProbeObserved
                    ? "python_probe_observed_bridge_not_started"
                    : runningEditorCount <= 0
                        ? "needs_open_uefn_editor"
                        : pythonEnabled && targetProjectLogged && !pythonInterpreterInitialized
                            ? "python_enabled_interpreter_not_initialized"
                        : pythonEnabled && targetProjectLogged
                            ? "python_available_activation_not_observed"
                            : "not_proven";
        var coldBootActivationEvidence = BuildUefnPythonColdBootActivationEvidence(
            effectiveHostDiagnostics,
            pythonInterpreterInitialized,
            startupScriptsRunnerLogged,
            startupScriptLogged,
            initUnrealLogged,
            codexBridgeLogged,
            httpBridgeRunning);
        var activationBlockerClassification = BuildUefnPythonActivationBlockerClassification(
            status,
            runningEditorCount,
            pythonEnabled,
            pythonInterpreterInitialized,
            targetProjectLogged,
            pythonLifecycleDynamic,
            pythonEnabledViaUserSettingsLog,
            pythonEnabledViaEnableCommandLineLog,
            pythonEnabledViaForceCommandLineLog,
            startupScriptsRunnerLogged,
            startupScriptLogged,
            initUnrealLogged,
            codexBridgeLogged,
            manualCommandObserved,
            remoteExecutionLogged,
            remoteExecutionErrorLogged,
            remoteExecutionBroadcastFailed,
            httpBridgeRunning,
            pythonRemoteExecutionSocketStatus,
            pythonRemoteExecutionSocketBound,
            runningProcessesWithEnablePythonArg,
            runningProcessesWithForceEnablePythonArg,
            runningProcessesWithExecutePythonScriptArg,
            localProjectPythonEnabled,
            valkyrieRestrictiveMode);
        activationBlockerClassification["cold_boot_activation_evidence"] = coldBootActivationEvidence.DeepClone();
        if ((bool?)coldBootActivationEvidence["init_unreal_not_executed_after_cold_boot"] == true)
        {
            activationBlockerClassification["local_blocker"] =
                "The live UEFN process started after the generated Content/Python bridge files were written, but the log/status files still do not prove Python interpreter initialization, init_unreal.py execution, or bridge startup.";
        }
        activationBlockerClassification["verse_message_server"] = verseMessageServer.DeepClone();
        activationBlockerClassification["verse_message_server_is_package_load_runtime"] = false;

        var manualUiProbeArtifacts = BuildLatestUefnActivationUiArtifacts();
        var manualUiProbeEvidence = BuildUefnActivationUiProbeEvidence(manualUiProbeArtifacts);
        activationBlockerClassification["manual_ui_probe_evidence"] = manualUiProbeEvidence.DeepClone();

        var result = new JsonObject
        {
            ["status"] = status,
            ["purpose"] = "diagnose the local UEFN Python activation surface for verification-only package-load checks",
            ["uefn_executable"] = uefnExe,
            ["uefn_project"] = (string?)config["uefnProject"],
            ["uefn_content_path"] = (string?)config["uefnContentPath"],
            ["installed_uefn_python_plugin"] = BuildInstalledUefnPythonPluginDiagnostics(config),
            ["reference_unreal_python_plugin_source"] = BuildReferenceUnrealPythonPluginSourceDiagnostics(config),
            ["researched_open_source_agent_bridge_modes"] = BuildUefnOpenSourceBridgeRuntimeComparison(),
            ["live_editor_evidence"] = new JsonObject
            {
                ["running_uefn_process_count"] = runningEditorCount,
                ["project_python_enabled"] = (bool?)effectiveHostDiagnostics["project_python_enabled"],
                ["local_project_python_enabled"] = localProjectPythonEnabled,
                ["local_project_python_status"] = localProjectPythonStatus,
                ["local_project_python_user_setting"] = localProjectPythonSetting.DeepClone(),
                ["local_editor_python_mode"] = localEditorPythonMode.DeepClone(),
                ["valkyrie_mode"] = valkyrieMode,
                ["valkyrie_restrictive_mode"] = valkyrieRestrictiveMode,
                ["enable_python_override"] = enablePythonOverride,
                ["python_script_plugin_mounted"] = (bool?)logEvidence?["python_script_plugin_mounted"] == true,
                ["python_enabled"] = pythonEnabled,
                ["python_enabled_via_user_settings_log"] = pythonEnabledViaUserSettingsLog,
                ["python_enabled_via_enable_command_line_log"] = pythonEnabledViaEnableCommandLineLog,
                ["python_enabled_via_force_command_line_log"] = pythonEnabledViaForceCommandLineLog,
                ["python_interpreter_initialized"] = pythonInterpreterInitialized,
                ["python_lifecycle_dynamic_config_logged"] = pythonLifecycleDynamic,
                ["python_lifecycle_static_config_logged"] = (bool?)logEvidence?["python_lifecycle_static_config_logged"] == true,
                ["target_project_logged"] = targetProjectLogged,
                ["udp_messaging_logged"] = (bool?)logEvidence?["udp_messaging_logged"] == true,
                ["unreal_message_bus_ready"] = (bool?)logEvidence?["unreal_message_bus_ready"] == true,
                ["python_startup_scripts_runner_logged"] = startupScriptsRunnerLogged,
                ["startup_script_logged"] = startupScriptLogged,
                ["init_unreal_logged"] = initUnrealLogged,
                ["codex_bridge_logged"] = codexBridgeLogged,
                ["manual_python_command_observed"] = manualCommandObserved,
                ["python_activation_probe_observed_current_session"] = pythonActivationProbeObserved,
                ["python_remote_execution_logged"] = remoteExecutionLogged,
                ["python_remote_execution_error_logged"] = remoteExecutionErrorLogged,
                ["python_remote_execution_broadcast_failed"] = remoteExecutionBroadcastFailed,
                ["python_plugin_initialization_warning_logged"] = pythonPluginInitializationWarningLogged,
                ["python_startup_script_error_logged"] = pythonStartupScriptErrorLogged,
                ["python_remote_execution_activation_observed"] = remoteExecutionActivationObserved,
                ["log_summary"] = (string?)logEvidence?["summary"] ?? "",
                ["remote_execution_message_bus_status"] = (string?)effectiveHostDiagnostics["remote_execution_message_bus_status"] ?? "",
                ["remote_execution_message_bus_ready"] = (bool?)effectiveHostDiagnostics["remote_execution_message_bus_ready"] == true,
                ["remote_execution_message_bus_ready_source"] = (string?)effectiveHostDiagnostics["remote_execution_message_bus_ready_source"] ?? "",
                ["verse_message_server_active"] = verseMessageServerActive,
                ["verse_message_server_is_package_load_runtime"] = false,
                ["verse_message_server_status"] = (string?)verseMessageServer["status"] ?? "",
                ["python_remote_execution_socket_status"] = pythonRemoteExecutionSocketStatus,
                ["python_remote_execution_socket_bound_by_uefn"] = pythonRemoteExecutionSocketBound,
                ["python_remote_execution_socket_issue"] = pythonRemoteExecutionSocketIssue,
                ["python_remote_execution_expected_multicast_group_endpoint"] = (string?)effectiveHostDiagnostics["python_remote_execution_expected_multicast_group_endpoint"] ?? "",
                ["python_remote_execution_expected_multicast_bind_address"] = (string?)effectiveHostDiagnostics["python_remote_execution_expected_multicast_bind_address"] ?? "",
                ["python_remote_execution_expected_multicast_port"] = (int?)effectiveHostDiagnostics["python_remote_execution_expected_multicast_port"],
                ["running_uefn_processes_with_enable_python_arg_count"] = runningProcessesWithEnablePythonArg,
                ["running_uefn_processes_with_force_enable_python_arg_count"] = runningProcessesWithForceEnablePythonArg,
                ["running_uefn_processes_with_disable_python_arg_count"] = runningProcessesWithDisablePythonArg,
                ["running_uefn_processes_with_execute_python_script_arg_count"] = runningProcessesWithExecutePythonScriptArg,
                ["restart_required_for_running_processes"] = (bool?)effectiveHostDiagnostics["restart_required_for_running_processes"] == true
            },
            ["http_bridge_probe"] = effectiveHttpProbe.DeepClone(),
            ["python_activation_probe"] = pythonActivationProbe.DeepClone(),
            ["python_activation_probe_observed_current_session"] = pythonActivationProbeObserved,
            ["pythonActivationProbePythonConsoleCommand"] = BuildUefnPythonActivationProbePythonConsoleCommand(config),
            ["pythonActivationProbeUnrealConsoleCommand"] = BuildUefnPythonActivationProbeUnrealConsoleCommand(config),
            ["manual_ui_probe_artifacts"] = manualUiProbeArtifacts,
            ["manual_ui_probe_evidence"] = manualUiProbeEvidence,
            ["activation_observed"] = activationObserved,
            ["http_bridge_running"] = httpBridgeRunning,
            ["verse_message_server"] = verseMessageServer.DeepClone(),
            ["full_package_load_verification_available"] = fullPackageLoadVerificationAvailable,
            ["cold_boot_activation_evidence"] = coldBootActivationEvidence,
            ["activation_blocker_classification"] = activationBlockerClassification,
            ["python_runtime_activation_diagnosis"] = BuildUefnPythonRuntimeActivationDiagnosis(
                runningEditorCount,
                pythonEnabled,
                pythonInterpreterInitialized,
                targetProjectLogged,
                httpBridgeRunning,
                codexBridgeLogged,
                manualCommandObserved,
                remoteExecutionLogged,
                remoteExecutionErrorLogged,
                remoteExecutionBroadcastFailed,
                pythonPluginInitializationWarningLogged,
                pythonStartupScriptErrorLogged,
                pythonLifecycleDynamic,
                pythonEnabledViaUserSettingsLog,
                pythonEnabledViaEnableCommandLineLog,
                pythonEnabledViaForceCommandLineLog,
                runningProcessesWithEnablePythonArg,
                runningProcessesWithForceEnablePythonArg,
                runningProcessesWithDisablePythonArg,
                runningProcessesWithExecutePythonScriptArg,
                pythonRemoteExecutionSocketStatus,
                pythonRemoteExecutionSocketBound,
                pythonRemoteExecutionSocketIssue,
                localProjectPythonEnabled,
                localProjectPythonStatus,
                valkyrieRestrictiveMode,
                enablePythonOverride)
        };

        result["conclusion"] = status switch
        {
            "http_bridge_running" => "The verification-only UEFN HTTP bridge is reachable; run verify-uefn --runtime http-bridge for package-load checks.",
            "python_activation_observed" => "UEFN log evidence shows Python activation, but a reachable HTTP verifier was not confirmed; use pending-status or start the HTTP bridge before claiming full package-load verification.",
            "python_probe_observed_bridge_not_started" => "The minimal UEFN Python activation probe executed in the current session, but no Codex bridge marker, HTTP listener, or completed package-load verification exists yet. Start the HTTP/manual bridge from the same in-editor Python surface before claiming UEFN package-load verification.",
            "python_enabled_interpreter_not_initialized" => localProjectPythonEnabled == false
                ? "The live UEFN session has stock Python settings enabled and the configured project loaded, but UEFN's Valkyrie local per-project Python toggle is disabled for this project id. Full package-load verification remains non-pass until that local gate is enabled and the project is reopened."
                : pythonLifecycleDynamic
                    ? "The live UEFN session has Engine.Python.IsPythonLifeCycleDynamic:1, the Python setting enabled, and the configured project loaded, but the log does not prove the Python interpreter initialized. Full package-load verification remains non-pass until a real in-editor Python activation surface initializes Python and runs the bridge."
                    : "The live UEFN session has the Python setting enabled and the configured project loaded, but the log does not prove the Python interpreter initialized. Full package-load verification remains non-pass until a real in-editor Python activation surface runs the bridge.",
            "python_available_activation_not_observed" => pythonRemoteExecutionSocketBound
                ? "The live UEFN session has Python enabled, the configured project loaded, and the Python remote-execution socket is bound, but no Codex startup/init/manual bridge marker or completed package-load verification was observed. Full package-load verification remains non-pass until a bridge activation surface runs inside UEFN."
                : "The live UEFN session has Python initialized/enabled and the configured project loaded, but no Codex startup/init/manual bridge marker was observed and the configured Python remote-execution socket is not bound by UEFN. Full package-load verification remains non-pass until a bridge activation surface runs inside UEFN.",
            "needs_open_uefn_editor" => "No live UEFN editor is running; open the configured project and start the verification bridge from an in-editor Python activation surface.",
            _ => "The local UEFN Python activation surface is not proven. Keep UEFN package-load verification failed closed."
        };

        return result;
    }

    private static JsonObject BuildUefnPythonColdBootActivationEvidence(
        JsonObject hostRuntimeDiagnostics,
        bool pythonInterpreterInitialized,
        bool startupScriptsRunnerLogged,
        bool startupScriptLogged,
        bool initUnrealLogged,
        bool codexBridgeLogged,
        bool httpBridgeRunning)
    {
        var runningProcesses = hostRuntimeDiagnostics["running_uefn_processes"] as JsonArray ?? new JsonArray();
        var runningEditorCount = (int?)hostRuntimeDiagnostics["running_uefn_process_count"] ?? runningProcesses.Count;
        var startedBeforeBridgeConfigCount = 0;
        var startedAfterBridgeConfigCount = 0;
        var unknownStartCutoffCount = 0;
        var processSummaries = new JsonArray();

        foreach (var process in runningProcesses.OfType<JsonObject>())
        {
            var startedBeforeBridgeConfig = (bool?)process["started_before_latest_uefn_python_bridge_config"];
            if (startedBeforeBridgeConfig == true)
            {
                startedBeforeBridgeConfigCount++;
            }
            else if (startedBeforeBridgeConfig == false)
            {
                startedAfterBridgeConfigCount++;
            }
            else
            {
                unknownStartCutoffCount++;
            }

            processSummaries.Add(new JsonObject
            {
                ["process_id"] = (int?)process["process_id"],
                ["process_name"] = (string?)process["process_name"] ?? "",
                ["start_time_utc"] = (string?)process["start_time_utc"] ?? "",
                ["responding"] = (bool?)process["responding"],
                ["started_before_latest_uefn_python_bridge_config"] = startedBeforeBridgeConfig,
                ["messaging_arg_present"] = (bool?)process["messaging_arg_present"],
                ["enable_python_arg_present"] = (bool?)process["enable_python_arg_present"],
                ["force_enable_python_arg_present"] = (bool?)process["force_enable_python_arg_present"],
                ["python_remote_execution_socket_bound"] = (bool?)process["python_remote_execution_socket_bound"]
            });
        }

        var startupInitExists = (bool?)hostRuntimeDiagnostics["startup_init_exists"] == true;
        var startupBridgeExists = (bool?)hostRuntimeDiagnostics["startup_bridge_exists"] == true;
        var startupScriptExists = (bool?)hostRuntimeDiagnostics["startup_script_exists"] == true;
        var startupStatusExists = (bool?)hostRuntimeDiagnostics["startup_status_exists"] == true;
        var restartRequired = (bool?)hostRuntimeDiagnostics["restart_required_for_running_processes"] == true;
        var allKnownRunningProcessesStartedAfterBridgeConfig = runningEditorCount > 0
            && startedBeforeBridgeConfigCount == 0
            && unknownStartCutoffCount == 0;
        var coldBootAfterGeneratedBridgeFiles = startupInitExists
            && startupBridgeExists
            && startupScriptExists
            && allKnownRunningProcessesStartedAfterBridgeConfig
            && !restartRequired;
        var initUnrealNotExecutedAfterColdBoot = coldBootAfterGeneratedBridgeFiles
            && !pythonInterpreterInitialized
            && !startupScriptsRunnerLogged
            && !startupScriptLogged
            && !initUnrealLogged
            && !codexBridgeLogged
            && !httpBridgeRunning
            && !startupStatusExists;

        return new JsonObject
        {
            ["status"] = initUnrealNotExecutedAfterColdBoot
                ? "cold_boot_without_python_init_or_init_unreal_execution"
                : coldBootAfterGeneratedBridgeFiles
                    ? "cold_boot_after_bridge_files_observed"
                    : "not_cold_boot_proven",
            ["purpose"] = "distinguish stale-editor bridge reload problems from a live UEFN session that started after the generated Content/Python bridge files but still did not initialize Python",
            ["cold_boot_after_generated_bridge_files"] = coldBootAfterGeneratedBridgeFiles,
            ["init_unreal_not_executed_after_cold_boot"] = initUnrealNotExecutedAfterColdBoot,
            ["all_known_running_processes_started_after_bridge_config"] = allKnownRunningProcessesStartedAfterBridgeConfig,
            ["running_uefn_process_count"] = runningEditorCount,
            ["started_before_bridge_config_count"] = startedBeforeBridgeConfigCount,
            ["started_after_bridge_config_count"] = startedAfterBridgeConfigCount,
            ["unknown_start_cutoff_count"] = unknownStartCutoffCount,
            ["restart_required_for_running_processes"] = restartRequired,
            ["startup_reload_cutoff_utc"] = (string?)hostRuntimeDiagnostics["startup_reload_cutoff_utc"] ?? "",
            ["startup_init_path"] = (string?)hostRuntimeDiagnostics["startup_init_path"] ?? "",
            ["startup_init_exists"] = startupInitExists,
            ["startup_init_last_write_utc"] = (string?)hostRuntimeDiagnostics["startup_init_last_write_utc"] ?? "",
            ["startup_bridge_path"] = (string?)hostRuntimeDiagnostics["startup_bridge_path"] ?? "",
            ["startup_bridge_exists"] = startupBridgeExists,
            ["startup_bridge_last_write_utc"] = (string?)hostRuntimeDiagnostics["startup_bridge_last_write_utc"] ?? "",
            ["startup_script_path"] = (string?)hostRuntimeDiagnostics["startup_script_path"] ?? "",
            ["startup_script_exists"] = startupScriptExists,
            ["startup_script_last_write_utc"] = (string?)hostRuntimeDiagnostics["startup_script_last_write_utc"] ?? "",
            ["startup_status_path"] = (string?)hostRuntimeDiagnostics["startup_status_path"] ?? "",
            ["startup_status_exists"] = startupStatusExists,
            ["python_interpreter_initialized"] = pythonInterpreterInitialized,
            ["startup_scripts_runner_logged"] = startupScriptsRunnerLogged,
            ["startup_script_logged"] = startupScriptLogged,
            ["init_unreal_logged"] = initUnrealLogged,
            ["codex_bridge_logged"] = codexBridgeLogged,
            ["http_bridge_running"] = httpBridgeRunning,
            ["running_processes"] = processSummaries,
            ["diagnosis"] = initUnrealNotExecutedAfterColdBoot
                ? "The generated bridge files were present before the current UEFN process started, so this is not just a stale-file reload problem. The missing evidence is UEFN Python interpreter initialization and startup script execution."
                : "Cold-boot evidence does not independently prove that UEFN skipped init_unreal.py after the generated bridge files were available."
        };
    }

    private static JsonObject BuildUefnPythonActivationBlockerClassification(
        string activationStatus,
        int runningEditorCount,
        bool pythonEnabled,
        bool pythonInterpreterInitialized,
        bool targetProjectLogged,
        bool pythonLifecycleDynamic,
        bool pythonEnabledViaUserSettingsLog,
        bool pythonEnabledViaEnableCommandLineLog,
        bool pythonEnabledViaForceCommandLineLog,
        bool startupScriptsRunnerLogged,
        bool startupScriptLogged,
        bool initUnrealLogged,
        bool codexBridgeLogged,
        bool manualCommandObserved,
        bool remoteExecutionLogged,
        bool remoteExecutionErrorLogged,
        bool remoteExecutionBroadcastFailed,
        bool httpBridgeRunning,
        string pythonRemoteExecutionSocketStatus,
        bool pythonRemoteExecutionSocketBound,
        int runningProcessesWithEnablePythonArg,
        int runningProcessesWithForceEnablePythonArg,
        int runningProcessesWithExecutePythonScriptArg,
        bool? localProjectPythonEnabled,
        bool? valkyrieRestrictiveMode)
    {
        var fullPackageLoadRuntimeAvailable = httpBridgeRunning || codexBridgeLogged;
        var status = fullPackageLoadRuntimeAvailable
            ? "full_package_load_runtime_available"
            : runningEditorCount <= 0
                ? "no_live_loaded_uefn_editor"
                : pythonEnabled && targetProjectLogged && !pythonInterpreterInitialized
                    ? "settings_level_python_without_interpreter_initialization"
                    : pythonEnabled && targetProjectLogged && !pythonRemoteExecutionSocketBound
                        ? "live_python_without_remote_or_codex_bridge"
                        : "uefn_activation_surface_not_proven";

        var localBlocker = status switch
        {
            "full_package_load_runtime_available" => "A running HTTP bridge or Codex bridge marker is present; package-load verification can use the live bridge path.",
            "no_live_loaded_uefn_editor" => "No loaded UEFN editor is available to initialize Python or run the verification bridge.",
            "settings_level_python_without_interpreter_initialization" => "The live UEFN session proves project load plus Python settings, but not Python interpreter initialization.",
            "live_python_without_remote_or_codex_bridge" => "UEFN has some Python/project evidence, but no running HTTP bridge, Codex bridge marker, or UEFN-owned Python remote-execution socket.",
            _ => "The UEFN bridge activation surface has not produced enough evidence for full package-load verification."
        };

        var present = new JsonArray();
        void AddPresent(string value, bool include)
        {
            if (include)
            {
                present.Add(value);
            }
        }

        AddPresent("live_uefn_process", runningEditorCount > 0);
        AddPresent("target_project_logged", targetProjectLogged);
        AddPresent("python_setting_enabled", pythonEnabled);
        AddPresent("python_lifecycle_dynamic_config_logged", pythonLifecycleDynamic);
        AddPresent("python_enabled_via_user_settings_log", pythonEnabledViaUserSettingsLog);
        AddPresent("python_enabled_via_enable_command_line_log", pythonEnabledViaEnableCommandLineLog);
        AddPresent("python_enabled_via_force_command_line_log", pythonEnabledViaForceCommandLineLog);
        AddPresent("enable_python_command_line_arg_present", runningProcessesWithEnablePythonArg > 0);
        AddPresent("force_enable_python_command_line_arg_present", runningProcessesWithForceEnablePythonArg > 0);
        AddPresent("execute_python_script_command_line_arg_present", runningProcessesWithExecutePythonScriptArg > 0);
        AddPresent("local_project_python_enabled", localProjectPythonEnabled == true);
        AddPresent("valkyrie_restrictive_mode_true", valkyrieRestrictiveMode == true);
        AddPresent("startup_scripts_runner_logged", startupScriptsRunnerLogged);
        AddPresent("startup_script_logged", startupScriptLogged);
        AddPresent("init_unreal_logged", initUnrealLogged);
        AddPresent("codex_bridge_logged", codexBridgeLogged);
        AddPresent("manual_python_command_observed", manualCommandObserved);
        AddPresent("python_activation_probe_observed_current_session", string.Equals(activationStatus, "python_probe_observed_bridge_not_started", StringComparison.OrdinalIgnoreCase));
        AddPresent("python_remote_execution_logged", remoteExecutionLogged);
        AddPresent("python_remote_execution_socket_bound_by_uefn", pythonRemoteExecutionSocketBound);
        AddPresent("http_bridge_running", httpBridgeRunning);

        var missing = new JsonArray();
        void AddMissing(string value, bool include)
        {
            if (include)
            {
                missing.Add(value);
            }
        }

        AddMissing("live_uefn_process", runningEditorCount <= 0);
        AddMissing("target_project_logged", !targetProjectLogged);
        AddMissing("python_setting_enabled", !pythonEnabled);
        AddMissing("python_interpreter_initialized", !pythonInterpreterInitialized);
        AddMissing("startup_scripts_runner_logged", !startupScriptsRunnerLogged);
        AddMissing("init_unreal_logged", !initUnrealLogged);
        AddMissing("codex_bridge_marker", !codexBridgeLogged);
        AddMissing("manual_or_package_bridge_command_observed", !manualCommandObserved);
        AddMissing("http_bridge_listener", !httpBridgeRunning);
        AddMissing("uefn_owned_python_remote_execution_socket", !pythonRemoteExecutionSocketBound);
        AddMissing("clean_python_remote_execution_log", remoteExecutionErrorLogged || remoteExecutionBroadcastFailed);

        return new JsonObject
        {
            ["status"] = status,
            ["activation_surface_status"] = activationStatus,
            ["runtime_mode_others_use"] = "live_loaded_editor_python_bridge",
            ["runtime_mode_this_project_should_use_for_uefn_verification"] = "verification_only_live_uefn_python_http_or_pending_bridge",
            ["ue_authoring_export_runtime_is_wrong"] = false,
            ["wrong_runtime_scope"] = "Direct/fresh UEFN script execution is the wrong production verification gate; UE commandlets/live UE remain the right authoring/export runtime.",
            ["full_package_load_runtime_available_now"] = fullPackageLoadRuntimeAvailable,
            ["settings_level_python_is_sufficient"] = false,
            ["udp_messaging_is_sufficient"] = false,
            ["command_line_python_flags_are_sufficient"] = false,
            ["reflection_is_full_package_load_proof"] = false,
            ["local_blocker"] = localBlocker,
            ["present_runtime_evidence"] = present,
            ["missing_runtime_evidence"] = missing,
            ["python_remote_execution_socket_status"] = pythonRemoteExecutionSocketStatus,
            ["python_remote_execution_socket_bound_by_uefn"] = pythonRemoteExecutionSocketBound,
            ["python_remote_execution_logged"] = remoteExecutionLogged,
            ["python_remote_execution_error_logged"] = remoteExecutionErrorLogged,
            ["python_remote_execution_broadcast_failed"] = remoteExecutionBroadcastFailed,
            ["working_project_runtime_requirements"] = new JsonArray(
                "loaded UEFN editor",
                "initialized UEFN Python interpreter",
                "Content/Python package, init_unreal.py, Python console/dashboard import, or Python remote-execution node",
                "loopback HTTP/socket bridge or completed pending bridge report",
                "Unreal API work dispatched from the live editor thread or tick callbacks"),
            ["applied_open_source_findings"] = new JsonArray(
                "Content/Python codex_uefn_verify package entrypoint",
                "loopback HTTP verification bridge",
                "queued Unreal API work drained on editor ticks",
                "targeted package checks only; no broad UEFN root scans",
                ".urcignore coverage for verification-only Content/Python files"),
            ["must_remain_failed_until"] = "a running HTTP bridge, Python remote node, Codex bridge marker, or completed matching pending report proves package-load execution inside the loaded UEFN project"
        };
    }

    private static JsonObject BuildUefnPythonRuntimeActivationDiagnosis(
        int runningEditorCount,
        bool pythonEnabled,
        bool pythonInterpreterInitialized,
        bool targetProjectLogged,
        bool httpBridgeRunning,
        bool codexBridgeLogged,
        bool manualCommandObserved,
        bool remoteExecutionLogged,
        bool remoteExecutionErrorLogged,
        bool remoteExecutionBroadcastFailed,
        bool pythonPluginInitializationWarningLogged,
        bool pythonStartupScriptErrorLogged,
        bool pythonLifecycleDynamic,
        bool pythonEnabledViaUserSettingsLog,
        bool pythonEnabledViaEnableCommandLineLog,
        bool pythonEnabledViaForceCommandLineLog,
        int runningProcessesWithEnablePythonArg,
        int runningProcessesWithForceEnablePythonArg,
        int runningProcessesWithDisablePythonArg,
        int runningProcessesWithExecutePythonScriptArg,
        string pythonRemoteExecutionSocketStatus,
        bool pythonRemoteExecutionSocketBound,
        string pythonRemoteExecutionSocketIssue,
        bool? localProjectPythonEnabled,
        string localProjectPythonStatus,
        bool? valkyrieRestrictiveMode,
        string enablePythonOverride)
    {
        var status = "not_proven";
        var issue = "UEFN has not produced evidence that a verification bridge ran inside the live editor.";
        var nextAction = "Open the configured UEFN project and start the reported HTTP/manual bridge from a loaded editor Python surface, then rerun verify-uefn.";

        if (httpBridgeRunning)
        {
            status = "http_bridge_running";
            issue = "The loopback HTTP verifier is reachable.";
            nextAction = "Run verify-uefn --runtime http-bridge for package-load checks.";
        }
        else if (runningEditorCount <= 0)
        {
            status = "no_running_uefn_editor";
            issue = "No UEFN editor process is running, so live Python activation cannot be observed.";
        }
        else if (!pythonEnabled)
        {
            status = "python_not_enabled_or_not_logged";
            issue = "The live UEFN log does not prove Python is enabled in this session.";
            nextAction = "Enable Python for the configured UEFN project, restart if required, and rerun uefn-readiness.";
        }
        else if (!targetProjectLogged)
        {
            status = "target_project_not_observed";
            issue = "The live UEFN log does not prove the configured target project is loaded.";
            nextAction = "Open the configured UEFN project, then rerun uefn-readiness.";
        }
        else if (!pythonInterpreterInitialized)
        {
            if (localProjectPythonEnabled == false)
            {
                status = "uefn_local_project_python_disabled";
                issue = "The live UEFN log proves the target project is loaded and stock Python settings are enabled, but UEFN's Valkyrie local per-project Python setting is disabled for this project id. That matches the observed runtime: no interpreter initialization, no startup-script runner, and no remote-execution socket.";
                nextAction = "Enable Python locally for this UEFN project, then restart/reopen the project before expecting startup scripts, remote execution, or the verification bridge to initialize.";
            }
            else
            {
                status = "python_enabled_interpreter_not_initialized";
                issue = pythonLifecycleDynamic
                    ? "The live UEFN log proves the target project is loaded and records Engine.Python.IsPythonLifeCycleDynamic:1 plus a Python-enabled setting, but it does not show the Python interpreter initialization line or startup-script runner. Treat this as a dynamic/settings-only Python state that still needs an in-editor activation step."
                    : "The live UEFN log proves the Python setting is enabled and the target project is loaded, but it does not show the Python interpreter initialization line or startup-script runner. Treat this as a settings-only Python state that still needs an in-editor activation step.";
                if (valkyrieRestrictiveMode == true)
                {
                    issue += " The local editor profile also has bValkyrieRestrictiveMode=True; this is recorded as a relevant remaining gate, but the tool does not mutate it or claim it alone proves the blocker.";
                }
                nextAction = localProjectPythonEnabled == true
                    ? valkyrieRestrictiveMode == true
                        ? "Find or enable a real in-editor Python activation surface before running bridge commands. If testing Valkyrie restrictive mode, do it as an explicit, reversible local-setting experiment and require bridge-result evidence before claiming package-load verification."
                        : "Find or enable a real in-editor Python activation surface before running bridge commands, then require interpreter, HTTP bridge, or completed pending-report evidence before claiming package-load verification."
                    : "Resolve the UEFN local per-project Python setting state, then start the HTTP/manual bridge and rerun uefn-readiness.";
            }
        }
        else if (remoteExecutionBroadcastFailed)
        {
            status = "python_remote_execution_broadcast_failed";
            issue = "UEFN logged a Python remote-execution broadcast-channel failure; the remote node cannot be treated as usable.";
        }
        else if (pythonPluginInitializationWarningLogged)
        {
            status = "python_command_before_plugin_initialized";
            issue = "UEFN logged a Python command before PythonScriptPlugin initialization; this early command path is not a reliable bridge activation surface.";
        }
        else if (pythonStartupScriptErrorLogged)
        {
            status = "python_startup_or_codex_bridge_error_logged";
            issue = "UEFN logged an error or warning involving the startup/init/Codex bridge path.";
        }
        else if (codexBridgeLogged)
        {
            status = "codex_bridge_marker_observed";
            issue = "The live log contains a Codex bridge marker, but no running HTTP verifier was reached in the host probe.";
            nextAction = "Run verify-uefn --runtime pending-status or restart the reported HTTP bridge if full package-load verification is still unavailable.";
        }
        else if (remoteExecutionLogged && remoteExecutionErrorLogged)
        {
            status = "python_remote_execution_logged_errors";
            issue = "UEFN logged Python remote-execution activity with errors, so the remote path is not proven usable.";
        }
        else if (pythonRemoteExecutionSocketBound && remoteExecutionLogged)
        {
            status = "remote_socket_bound_without_codex_bridge";
            issue = "The Python remote-execution socket/logging exists, but no Codex bridge marker or package-load verifier result was observed.";
        }
        else if (!pythonRemoteExecutionSocketBound)
        {
            status = "python_remote_execution_socket_not_bound_by_uefn";
            issue = string.IsNullOrWhiteSpace(pythonRemoteExecutionSocketIssue)
                ? "UEFN has Python enabled and the project loaded, but the configured Python remote-execution UDP socket is not owned by the UEFN process."
                : pythonRemoteExecutionSocketIssue;
            nextAction = "Use the HTTP/manual in-editor bridge path; do not treat UdpMessaging alone as Python remote-execution readiness.";
        }
        else if (manualCommandObserved && !codexBridgeLogged)
        {
            status = "manual_python_command_observed_without_codex_bridge_marker";
            issue = "The log shows a Python command, but not the Codex bridge marker required for package-load verification.";
        }

        return new JsonObject
        {
            ["status"] = status,
            ["runtime_mode"] = "live_loaded_uefn_editor_python_bridge",
            ["issue"] = issue,
            ["next_action"] = nextAction,
            ["expected_python_remote_execution_multicast_port"] = 6766,
            ["python_interpreter_initialized"] = pythonInterpreterInitialized,
            ["python_lifecycle_dynamic_config_logged"] = pythonLifecycleDynamic,
            ["python_enabled_via_user_settings_log"] = pythonEnabledViaUserSettingsLog,
            ["python_enabled_via_enable_command_line_log"] = pythonEnabledViaEnableCommandLineLog,
            ["python_enabled_via_force_command_line_log"] = pythonEnabledViaForceCommandLineLog,
            ["local_project_python_enabled"] = localProjectPythonEnabled,
            ["local_project_python_status"] = localProjectPythonStatus,
            ["valkyrie_restrictive_mode"] = valkyrieRestrictiveMode,
            ["enable_python_override"] = enablePythonOverride,
            ["valkyrie_restrictive_mode_can_prove_blocker"] = false,
            ["running_uefn_processes_with_enable_python_arg_count"] = runningProcessesWithEnablePythonArg,
            ["running_uefn_processes_with_force_enable_python_arg_count"] = runningProcessesWithForceEnablePythonArg,
            ["running_uefn_processes_with_disable_python_arg_count"] = runningProcessesWithDisablePythonArg,
            ["running_uefn_processes_with_execute_python_script_arg_count"] = runningProcessesWithExecutePythonScriptArg,
            ["command_line_python_flags_assessment"] = BuildUefnCommandLinePythonFlagsAssessment(
                runningProcessesWithEnablePythonArg,
                runningProcessesWithForceEnablePythonArg,
                runningProcessesWithDisablePythonArg,
                runningProcessesWithExecutePythonScriptArg,
                pythonEnabledViaEnableCommandLineLog,
                pythonEnabledViaForceCommandLineLog,
                pythonInterpreterInitialized),
            ["python_remote_execution_socket_status"] = pythonRemoteExecutionSocketStatus,
            ["python_remote_execution_socket_bound_by_uefn"] = pythonRemoteExecutionSocketBound,
            ["manual_python_command_observed_without_codex_bridge_marker"] = manualCommandObserved && !codexBridgeLogged,
            ["full_package_load_requires"] = "running HTTP bridge or a completed Codex pending/manual bridge report with matching provenance"
        };
    }

    private static JsonObject BuildUefnCommandLinePythonFlagsAssessment(
        int runningProcessesWithEnablePythonArg,
        int runningProcessesWithForceEnablePythonArg,
        int runningProcessesWithDisablePythonArg,
        int runningProcessesWithExecutePythonScriptArg,
        bool pythonEnabledViaEnableCommandLineLog,
        bool pythonEnabledViaForceCommandLineLog,
        bool pythonInterpreterInitialized)
    {
        var status = "not_present";
        var reason = "No running UEFN process command line was observed with -EnablePython, -ForceEnablePython, or -ExecutePythonScript.";
        if (runningProcessesWithDisablePythonArg > 0)
        {
            status = "disable_python_present";
            reason = "At least one running UEFN process command line includes -DisablePython, which overrides normal Python activation.";
        }
        else if (pythonInterpreterInitialized)
        {
            status = "interpreter_initialized";
            reason = "The live log proves the Python interpreter initialized.";
        }
        else if (runningProcessesWithForceEnablePythonArg > 0 && !pythonEnabledViaForceCommandLineLog)
        {
            status = "force_enable_arg_present_without_force_enable_log";
            reason = "The running UEFN command line includes -ForceEnablePython, but the live log does not contain the normal force-enable Python log or interpreter initialization evidence.";
        }
        else if (runningProcessesWithEnablePythonArg > 0 && !pythonEnabledViaEnableCommandLineLog)
        {
            status = "enable_arg_present_without_enable_log";
            reason = "The running UEFN command line includes -EnablePython, but the live log does not contain the normal command-line enable Python log or interpreter initialization evidence.";
        }
        else if (runningProcessesWithExecutePythonScriptArg > 0)
        {
            status = "execute_python_script_arg_present_without_initialization";
            reason = "The running UEFN command line includes -ExecutePythonScript, but the live log does not prove interpreter initialization.";
        }
        else if (runningProcessesWithForceEnablePythonArg > 0 || runningProcessesWithEnablePythonArg > 0)
        {
            status = "python_args_present_without_initialization";
            reason = "The running UEFN command line contains Python enable flags, but the live log does not prove interpreter initialization.";
        }

        return new JsonObject
        {
            ["status"] = status,
            ["reason"] = reason,
            ["enable_python_arg_process_count"] = runningProcessesWithEnablePythonArg,
            ["force_enable_python_arg_process_count"] = runningProcessesWithForceEnablePythonArg,
            ["disable_python_arg_process_count"] = runningProcessesWithDisablePythonArg,
            ["execute_python_script_arg_process_count"] = runningProcessesWithExecutePythonScriptArg,
            ["python_enabled_via_enable_command_line_log"] = pythonEnabledViaEnableCommandLineLog,
            ["python_enabled_via_force_command_line_log"] = pythonEnabledViaForceCommandLineLog,
            ["python_interpreter_initialized"] = pythonInterpreterInitialized
        };
    }

    private static JsonObject BuildInstalledUefnPythonPluginDiagnostics(JsonObject config)
    {
        var result = new JsonObject();
        try
        {
            var installRoot = ResolveUefnInstallRoot(config);
            var pluginRoot = Path.Combine(installRoot, "Engine", "Plugins", "Experimental", "PythonScriptPlugin");
            var contentPythonPath = Path.Combine(pluginRoot, "Content", "Python");
            var commonEditorDll = Path.Combine(installRoot, "FortniteGame", "Binaries", "Win64", "UnrealEditorFortnite-Common-Win64-Shipping.dll");
            result["uefn_install_root"] = installRoot;
            result["plugin_root"] = pluginRoot;
            result["exists"] = Directory.Exists(pluginRoot);
            result["content_python_path"] = contentPythonPath;
            result["content_python_exists"] = Directory.Exists(contentPythonPath);
            result["remote_execution_py"] = BuildFilePresenceCheck(Path.Combine(contentPythonPath, "remote_execution.py"));
            result["type_hints_py"] = BuildFilePresenceCheck(Path.Combine(contentPythonPath, "test_type_hints.py"));
            result["unreal_core_py"] = BuildFilePresenceCheck(Path.Combine(contentPythonPath, "unreal_core.py"));
            result["debugpy_unreal_py"] = BuildFilePresenceCheck(Path.Combine(contentPythonPath, "debugpy_unreal.py"));
            result["source_dir_exists"] = Directory.Exists(Path.Combine(pluginRoot, "Source"));
            result["uplugin_exists"] = File.Exists(Path.Combine(pluginRoot, "PythonScriptPlugin.uplugin"));
            result["valkyrie_local_python_binary_evidence"] = BuildValkyrieLocalPythonBinaryEvidence(commonEditorDll);
            result["runtime_force_enable_binary_evidence"] = BuildUefnPythonRuntimeForceEnableBinaryEvidence(commonEditorDll);
            result["execute_python_icon_exists"] = Directory.Exists(pluginRoot)
                && Directory.EnumerateFiles(pluginRoot, "*ExecutePython*", SearchOption.AllDirectories).Any();
            result["installed_runtime_surface"] = "packaged_uefn_python_content";
            result["note"] = "Installed UEFN exposes Python runtime helper files; menu/console activation still depends on the live editor UI/runtime surface.";
        }
        catch (Exception ex)
        {
            result["exists"] = false;
            result["error"] = ex.Message;
        }

        return result;
    }

    private static JsonObject BuildReferenceUnrealPythonPluginSourceDiagnostics(JsonObject config)
    {
        var pluginRoot = ResolveReferenceUnrealPythonScriptPluginPath(config);
        var pluginSource = Path.Combine(pluginRoot, "Source", "PythonScriptPlugin", "Private", "PythonScriptPlugin.cpp");
        var publicPluginHeader = Path.Combine(pluginRoot, "Source", "PythonScriptPlugin", "Public", "IPythonScriptPlugin.h");
        var librarySource = Path.Combine(pluginRoot, "Source", "PythonScriptPlugin", "Private", "PythonScriptLibrary.cpp");
        var commandletSource = Path.Combine(pluginRoot, "Source", "PythonScriptPlugin", "Private", "PythonScriptCommandlet.cpp");
        var remoteSource = Path.Combine(pluginRoot, "Source", "PythonScriptPlugin", "Private", "PythonScriptRemoteExecution.cpp");
        var settingsHeader = Path.Combine(pluginRoot, "Source", "PythonScriptPlugin", "Private", "PythonScriptPluginSettings.h");
        var settingsSource = Path.Combine(pluginRoot, "Source", "PythonScriptPlugin", "Private", "PythonScriptPluginSettings.cpp");
        var editorPythonExecuterHeader = Path.Combine(pluginRoot, "Source", "PythonScriptPlugin", "Private", "EditorUtilities", "EditorPythonExecuter.h");
        var editorPythonExecuterSource = Path.Combine(pluginRoot, "Source", "PythonScriptPlugin", "Private", "EditorUtilities", "EditorPythonExecuter.cpp");
        var engineRoot = ((string?)config["engineRoot"] ?? "").Trim();
        var parseExecCommandsSource = Path.Combine(engineRoot, "Source", "Runtime", "Engine", "Private", "ParseExecCommands.cpp");
        var unrealEngineSource = Path.Combine(engineRoot, "Source", "Runtime", "Engine", "Private", "UnrealEngine.cpp");

        return new JsonObject
        {
            ["plugin_root"] = pluginRoot,
            ["exists"] = !string.IsNullOrWhiteSpace(pluginRoot) && Directory.Exists(pluginRoot),
            ["uplugin_exists"] = !string.IsNullOrWhiteSpace(pluginRoot) && File.Exists(Path.Combine(pluginRoot, "PythonScriptPlugin.uplugin")),
            ["python_initialize_entrypoint"] = BuildSourceNeedleCheck(pluginSource, "bool FPythonScriptPlugin::InitializePython()"),
            ["python_configure_and_initialize_entrypoint"] = BuildSourceNeedleCheck(pluginSource, "void FPythonScriptPlugin::ConfigureAndInitializePython()"),
            ["python_initialized_delegate_supported"] = BuildSourceNeedleCheck(publicPluginHeader, "OnPythonInitialized()"),
            ["python_register_on_initialized_supported"] = BuildSourceNeedleCheck(publicPluginHeader, "RegisterOnPythonInitialized"),
            ["runtime_force_enable_entrypoint_public"] = BuildSourceNeedleCheck(publicPluginHeader, "ForceEnablePythonAtRuntime"),
            ["runtime_force_enable_requires_initialized_check"] = BuildSourceNeedleCheck(publicPluginHeader, "Use IsPythonInitialized to verify that it actually initialized"),
            ["runtime_force_enable_requests_initialize"] = BuildSourceNeedleCheck(pluginSource, "ConfigureAndInitializePython();"),
            ["runtime_force_enable_runs_startup_scripts_after_tick"] = BuildSourceNeedleCheck(pluginSource, "RunStartupScripts();"),
            ["runtime_force_enable_log"] = BuildSourceNeedleCheck(pluginSource, "Python enabled via IPythonScriptPlugin::ForceEnablePythonAtRuntime"),
            ["output_log_enable_python_menu_registered"] = BuildSourceNeedleCheck(pluginSource, "OutputLog.ConsoleInputBox.CmdExecMenu"),
            ["output_log_enable_python_menu_calls_force_enable"] = BuildSourceNeedleCheck(pluginSource, "FExecuteAction::CreateLambda([This] { This->ForceEnablePythonAtRuntime(); })"),
            ["execute_python_script_forces_python_at_runtime"] = BuildSourceNeedleCheck(editorPythonExecuterSource, "IPythonScriptPlugin::Get()->ForceEnablePythonAtRuntime()"),
            ["command_executor_registered"] = BuildSourceNeedleCheck(pluginSource, "IConsoleCommandExecutor::ModularFeatureName()"),
            ["python_command_executor_present"] = BuildSourceNeedleCheck(pluginSource, "FPythonCommandExecutor"),
            ["python_repl_executor_present"] = BuildSourceNeedleCheck(pluginSource, "FPythonREPLCommandExecutor"),
            ["console_executor_registered_after_initialize"] = BuildSourceNeedleCheck(pluginSource, "RegisterModularFeature(IConsoleCommandExecutor::ModularFeatureName(), &CmdExec)"),
            ["repl_executor_registered_after_initialize"] = BuildSourceNeedleCheck(pluginSource, "RegisterModularFeature(IConsoleCommandExecutor::ModularFeatureName(), &CmdREPLExec)"),
            ["execute_python_menu_registered"] = BuildSourceNeedleCheck(pluginSource, "Execute Python Script"),
            ["startup_scripts_supported"] = BuildSourceNeedleCheck(pluginSource, "StartupScripts"),
            ["init_unreal_supported"] = BuildSourceNeedleCheck(pluginSource, "init_unreal.py"),
            ["commandlet_runs_startup_scripts"] = BuildSourceNeedleCheck(commandletSource, "RunStartupScripts()"),
            ["commandlet_script_argument_supported"] = BuildSourceNeedleCheck(commandletSource, "-Script"),
            ["remote_execution_created_after_initialize"] = BuildSourceNeedleCheck(pluginSource, "RemoteExecution = MakeUnique<FPythonScriptRemoteExecution>(this)"),
            ["remote_execution_tick_requires_plugin_tick"] = BuildSourceNeedleCheck(pluginSource, "RemoteExecution->Tick(InDeltaTime)"),
            ["remote_execution_config_gate"] = BuildSourceNeedleCheck(remoteSource, "bRemoteExecution"),
            ["remote_execution_enabled_setting_gate"] = BuildSourceNeedleCheck(remoteSource, "GetDefault<UPythonScriptPluginSettings>()->bRemoteExecution"),
            ["remote_execution_bind_setting"] = BuildSourceNeedleCheck(settingsHeader, "RemoteExecutionMulticastBindAddress"),
            ["remote_execution_default_loopback"] = BuildSourceNeedleCheck(settingsSource, "127.0.0.1"),
            ["remote_execution_default_group_endpoint"] = BuildSourceNeedleCheck(settingsSource, "239.0.0.1:6766"),
            ["remote_execution_broadcast_socket_name"] = BuildSourceNeedleCheck(remoteSource, "PythonRemoteExecutionBroadcastSocket"),
            ["remote_execution_bound_to_configured_port"] = BuildSourceNeedleCheck(remoteSource, "BoundToPort(MulticastGroupEndpoint.Port)"),
            ["remote_execution_joined_to_configured_group"] = BuildSourceNeedleCheck(remoteSource, "JoinedToGroup(MulticastGroupEndpoint.Address, MulticastBindAddress)"),
            ["remote_execution_broadcast_failure_log"] = BuildSourceNeedleCheck(remoteSource, "Failed to open remote execution broadcast channel"),
            ["python_library_before_init_warning"] = BuildSourceNeedleCheck(librarySource, "Attempt to execute python command before PythonScriptPlugin is initialized"),
            ["python_plugin_before_init_warning"] = BuildSourceNeedleCheck(pluginSource, "Attempt to execute python command before PythonScriptPlugin is initialized"),
            ["execute_python_script_deferred_until_python_initialized"] = BuildSourceNeedleCheck(editorPythonExecuterSource, "RegisterOnPythonInitialized"),
            ["execute_python_script_not_replaceable_by_exec_cmds"] = BuildSourceNeedleCheck(editorPythonExecuterHeader, "This could not be replaced with \"ExecCmds=\""),
            ["engine_queues_exec_cmds_from_command_line"] = BuildSourceNeedleCheck(unrealEngineSource, "ParseExecCmdsFromCommandLine(TEXT(\"ExecCmds\"))"),
            ["exec_cmds_queue_deferred_commands"] = BuildSourceNeedleCheck(parseExecCommandsSource, "GEngine->DeferredCommands.Add(Command)"),
            ["remote_execution_runtime_assessment"] = new JsonObject
            {
                ["status"] = "remote_execution_requires_initialized_python_plugin_bremoteexecution_and_bound_multicast_socket",
                ["expected_runtime_mode"] = "live_loaded_editor_python_bridge",
                ["reason"] = "Reference UE PythonScriptPlugin source creates and ticks Python remote execution only after Python initialization, gates it on bRemoteExecution, and opens a multicast broadcast socket on the configured endpoint."
            },
            ["command_line_python_runtime_assessment"] = new JsonObject
            {
                ["status"] = "exec_cmds_not_a_safe_python_bridge_activation_surface",
                ["preferred_runtime_mode"] = "live_loaded_editor_python_bridge",
                ["reason"] = "Reference UE PythonScriptPlugin source says ExecutePythonScript waits for editor/Python readiness and cannot be replaced by ExecCmds; ExecCmds only queues deferred console commands from the command line."
            },
            ["runtime_force_enable_assessment"] = new JsonObject
            {
                ["status"] = "force_enable_can_request_python_but_must_be_verified_by_initialization_log",
                ["preferred_runtime_mode"] = "live_loaded_editor_python_bridge",
                ["reason"] = "Reference UE source supports a live-editor force-enable path, but the API contract says callers must verify IsPythonInitialized before treating it as an initialized bridge-capable runtime."
            },
            ["manual_py_console_command_source_backed"] = BuildSourceNeedleCheck(pluginSource, "TEXT(\"py \\\"%s\\\"\")"),
            ["exec_runtime_py_console_command_supported"] = BuildSourceNeedleCheck(pluginSource, "FParse::Command(&Cmd, TEXT(\"PY\"))"),
            ["exec_runtime_py_console_command_deferred_until_initialized"] = BuildSourceNeedleCheck(pluginSource, "DeferredCommands.Add(Cmd)"),
            ["manual_py_console_command_assessment"] = new JsonObject
            {
                ["status"] = "source_backed_but_not_an_initializer",
                ["preferred_runtime_mode"] = "loaded_editor_python_console_or_menu_after_interpreter_initialization",
                ["reason"] = "Reference UE source backs the py file command used by the manual bridge, but the runtime Exec path only runs it after IsPythonInitialized or defers it until initialization. It does not by itself prove that UEFN initialized Python."
            },
            ["evidence_source"] = "local_ue_reference_source"
        };
    }

    private static JsonArray BuildUefnOpenSourceBridgeRuntimeComparison()
    {
        return new JsonArray
        {
            new JsonObject
            {
                ["project"] = "undergroundrap/UEFN-TOOLBELT",
                ["url"] = "https://github.com/undergroundrap/UEFN-TOOLBELT",
                ["observed_runtime_mode"] = "uefn_content_python_init_unreal_dashboard_http_mcp_bridge",
                ["mechanism"] = "UEFN Content/Python package with init_unreal.py startup support, dashboard/console launch commands, and live-editor Python tools including HTTP/MCP-style bridge behavior.",
                ["requires"] = "UEFN Python interpreter initialization, the project Content/Python tree, and a usable in-editor startup, console, dashboard, or package import activation surface.",
                ["uefn_applicability"] = "Confirms the project should keep Content/Python, init_unreal.py, package import, and HTTP bridge activation paths. It is not a headless bypass when local UEFN does not run init_unreal.py or expose a Python console/dashboard command path.",
                ["project_impact"] = "Keep the generated init_unreal.py and packageBridgePythonConsoleCommand, and classify settings-only Python as a non-pass until one of those live UEFN activation paths actually runs."
            },
            new JsonObject
            {
                ["project"] = "quangdang46/uefn-verse-mcp",
                ["url"] = "https://github.com/quangdang46/uefn-verse-mcp",
                ["observed_runtime_mode"] = "uefn_content_python_package_http_bridge",
                ["mechanism"] = "UEFN Content/Python package is imported from an in-editor Python console, starts a localhost HTTP listener, queues Unreal API work onto Slate post-tick callbacks, anchors paths from __file__ because UEFN project_content_dir can resolve to FortniteGame, drains one command per tick by default, and rejects saturated HTTP queues with backpressure.",
                ["requires"] = "Loaded UEFN editor, usable in-editor Python interpreter or Python console import surface, project Content/Python files on sys.path or inserted manually, and normal editor tick callbacks.",
                ["uefn_applicability"] = "Directly applicable as a verification-only bridge shape, but it still does not bypass the need for UEFN to initialize Python and execute the package import.",
                ["project_impact"] = "Keep the codex_uefn_verify package entrypoint, package_bridge_python_console_command, __file__ path anchoring, Slate tick dispatch, bounded queue depth, and HTTP 503 saturation behavior while keeping fail-closed interpreter and HTTP listener checks."
            },
            new JsonObject
            {
                ["project"] = "runreal/unreal-mcp",
                ["url"] = "https://github.com/runreal/unreal-mcp",
                ["observed_runtime_mode"] = "unreal_builtin_python_remote_execution",
                ["mechanism"] = "MCP server uses the unreal-remote-execution client to discover an Unreal Editor Python node, open a command connection, and run Python through Epic's remote execution protocol.",
                ["requires"] = "Python Editor Script Plugin enabled, Enable Remote Execution enabled, initialized Python interpreter, and the Python remote-execution multicast/socket surface.",
                ["uefn_applicability"] = "Not a bypass for UEFN. It is applicable only after UEFN has already initialized Python and exposes the same remote-execution socket.",
                ["project_impact"] = "Keep the verify-uefn remote runtime as optional and pass-only; never infer remote-readiness from UdpMessaging alone."
            },
            new JsonObject
            {
                ["project"] = "nils-soderman/unreal-remote-execution",
                ["url"] = "https://github.com/nils-soderman/unreal-remote-execution",
                ["observed_runtime_mode"] = "unreal_builtin_python_remote_execution_protocol_client",
                ["mechanism"] = "TypeScript implementation of Epic's Python remote execution protocol using multicast discovery and a TCP command channel.",
                ["requires"] = "A live Unreal Editor node broadcasting Python remote execution, normally on 239.0.0.1:6766 with a loopback command endpoint.",
                ["uefn_applicability"] = "Useful as protocol confirmation, but it still depends on UEFN publishing an initialized Python remote node.",
                ["project_impact"] = "The CLI's socket/process diagnostics must fail closed when no UEFN-owned Python remote-execution socket is observed."
            },
            new JsonObject
            {
                ["project"] = "appleweed/UnrealMCPBridge",
                ["url"] = "https://github.com/appleweed/UnrealMCPBridge",
                ["observed_runtime_mode"] = "custom_unreal_editor_cxx_plugin_socket_bridge",
                ["mechanism"] = "Editor module adds a toolbar button, starts a 127.0.0.1 TCP socket server, and calls IPythonScriptPlugin::ExecPythonCommandEx inside the editor process.",
                ["requires"] = "Installable Editor C++ plugin, PythonScriptPlugin dependency, toolbar/menu activation, and normal Unreal Editor module loading.",
                ["uefn_applicability"] = "Not directly applicable to a .uefnproject verification bridge because UEFN projects cannot be treated as normal C++ editor-plugin hosts for this workflow.",
                ["project_impact"] = "Do not pivot this project to a custom UEFN C++ plugin bridge. Use UE-side exports plus a small verification-only UEFN Python bridge when UEFN exposes an initialized Python surface."
            }
        };
    }

    private static string ResolveReferenceUnrealPythonScriptPluginPath(JsonObject config)
    {
        var engineRoot = ((string?)config["engineRoot"] ?? "").Trim();
        if (string.IsNullOrWhiteSpace(engineRoot))
        {
            return "";
        }

        var candidates = new List<string>
        {
            Path.Combine(engineRoot, "Plugins", "Experimental", "PythonScriptPlugin")
        };

        try
        {
            var dir = new DirectoryInfo(engineRoot);
            while (dir is not null && !string.Equals(dir.Name, "Engine", StringComparison.OrdinalIgnoreCase))
            {
                dir = dir.Parent;
            }
            if (dir is not null)
            {
                candidates.Add(Path.Combine(dir.FullName, "Plugins", "Experimental", "PythonScriptPlugin"));
            }
        }
        catch
        {
            // Fall back to the direct engineRoot candidate.
        }

        return candidates.FirstOrDefault(Directory.Exists) ?? candidates[0];
    }

    private static JsonObject BuildFilePresenceCheck(string path)
    {
        var result = new JsonObject
        {
            ["path"] = path,
            ["exists"] = !string.IsNullOrWhiteSpace(path) && File.Exists(path)
        };
        if ((bool?)result["exists"] == true)
        {
            var info = new FileInfo(path);
            result["last_write_utc"] = info.LastWriteTimeUtc.ToString("O");
            result["size_bytes"] = info.Length;
        }
        return result;
    }

    private static JsonObject BuildSourceNeedleCheck(string path, string needle)
    {
        var result = new JsonObject
        {
            ["path"] = path,
            ["needle"] = needle,
            ["exists"] = !string.IsNullOrWhiteSpace(path) && File.Exists(path),
            ["present"] = false
        };
        if ((bool?)result["exists"] != true)
        {
            return result;
        }

        try
        {
            result["present"] = File.ReadAllText(path, Encoding.UTF8).Contains(needle, StringComparison.Ordinal);
        }
        catch (Exception ex)
        {
            result["read_error"] = ex.Message;
        }
        return result;
    }

    private static JsonObject BuildBinaryStringNeedleCheck(string path, string needle)
    {
        var result = new JsonObject
        {
            ["path"] = path,
            ["needle"] = needle,
            ["exists"] = !string.IsNullOrWhiteSpace(path) && File.Exists(path),
            ["present"] = false
        };
        if ((bool?)result["exists"] != true)
        {
            return result;
        }

        try
        {
            var bytes = File.ReadAllBytes(path);
            var asciiNeedle = Encoding.ASCII.GetBytes(needle);
            var unicodeNeedle = Encoding.Unicode.GetBytes(needle);
            var presentAsAscii = ContainsBytes(bytes, asciiNeedle);
            var presentAsUtf16Le = ContainsBytes(bytes, unicodeNeedle);
            result["present"] = presentAsAscii || presentAsUtf16Le;
            result["present_as_ascii"] = presentAsAscii;
            result["present_as_utf16le"] = presentAsUtf16Le;
        }
        catch (Exception ex)
        {
            result["read_error"] = ex.Message;
        }
        return result;
    }

    private static JsonObject BuildValkyrieLocalPythonBinaryEvidence(string commonEditorDll)
    {
        var result = new JsonObject
        {
            ["common_editor_dll"] = commonEditorDll,
            ["exists"] = !string.IsNullOrWhiteSpace(commonEditorDll) && File.Exists(commonEditorDll)
        };
        if ((bool?)result["exists"] != true)
        {
            return result;
        }

        try
        {
            var bytes = File.ReadAllBytes(commonEditorDll);
            result["enable_python_locally_per_project"] = BuildBinaryStringNeedleCheck(bytes, "EnablePythonLocallyPerProject");
            result["enable_python_locally_menu_label"] = BuildBinaryStringNeedleCheck(bytes, "Enable Python");
            result["project_python_notification"] = BuildBinaryStringNeedleCheck(bytes, "Python Editor Scripting is enabled for the project, enable it locally?");
            result["restrictive_mode_python_cvar"] = BuildBinaryStringNeedleCheck(bytes, "Engine.Python.IsPythonInRestrictiveMode");
            result["source_path_evidence"] = BuildBinaryStringNeedleCheck(bytes, "ValkyrieExperimentalPythonSetting.cpp");
        }
        catch (Exception ex)
        {
            result["read_error"] = ex.Message;
        }
        return result;
    }

    private static JsonObject BuildUefnPythonRuntimeForceEnableBinaryEvidence(string commonEditorDll)
    {
        var result = new JsonObject
        {
            ["common_editor_dll"] = commonEditorDll,
            ["exists"] = !string.IsNullOrWhiteSpace(commonEditorDll) && File.Exists(commonEditorDll)
        };
        if ((bool?)result["exists"] != true)
        {
            return result;
        }

        try
        {
            var bytes = File.ReadAllBytes(commonEditorDll);
            result["force_enable_python_runtime_api"] = BuildBinaryStringNeedleCheck(bytes, "ForceEnablePythonAtRuntime");
            result["force_enable_log"] = BuildBinaryStringNeedleCheck(bytes, "Python enabled via IPythonScriptPlugin::ForceEnablePythonAtRuntime");
            result["enable_python_menu_label"] = BuildBinaryStringNeedleCheck(bytes, "Enable Python");
            result["output_log_cmd_exec_menu"] = BuildBinaryStringNeedleCheck(bytes, "OutputLog.ConsoleInputBox.CmdExecMenu");
            result["python_initialized_api"] = BuildBinaryStringNeedleCheck(bytes, "IsPythonInitialized");
            result["assessment"] = "Packaged UEFN binary strings can show runtime-force-enable symbols or menu labels, but only live log/report evidence of interpreter initialization can make package-load verification pass.";
        }
        catch (Exception ex)
        {
            result["read_error"] = ex.Message;
        }
        return result;
    }

    private static JsonObject BuildBinaryStringNeedleCheck(ReadOnlySpan<byte> bytes, string needle)
    {
        var asciiNeedle = Encoding.ASCII.GetBytes(needle);
        var unicodeNeedle = Encoding.Unicode.GetBytes(needle);
        var presentAsAscii = ContainsBytes(bytes, asciiNeedle);
        var presentAsUtf16Le = ContainsBytes(bytes, unicodeNeedle);
        return new JsonObject
        {
            ["needle"] = needle,
            ["present"] = presentAsAscii || presentAsUtf16Le,
            ["present_as_ascii"] = presentAsAscii,
            ["present_as_utf16le"] = presentAsUtf16Le
        };
    }

    private static bool ContainsBytes(ReadOnlySpan<byte> haystack, ReadOnlySpan<byte> needle)
    {
        if (needle.Length == 0)
        {
            return true;
        }
        if (haystack.Length < needle.Length)
        {
            return false;
        }

        for (var index = 0; index <= haystack.Length - needle.Length; index++)
        {
            if (haystack.Slice(index, needle.Length).SequenceEqual(needle))
            {
                return true;
            }
        }
        return false;
    }

    private static JsonArray BuildLatestUefnActivationUiArtifacts()
    {
        var result = new JsonArray();
        var logsDir = Path.Combine(StateRoot(), "logs");
        if (!Directory.Exists(logsDir))
        {
            return result;
        }

        var patterns = new[]
        {
            "UefnToolsMenu-*.png",
            "UefnToolsMenuLive-*.png",
            "UefnToolsMenuPythonSearch*.png",
            "UefnToolsMenuSearchPython*.png",
            "UefnFileMenu-*.png",
            "UefnConsoleAttempt-*.png",
            "UefnConsoleHttpBridgeAttempt-*.png",
            "UefnOutputLogOpenAttempt-*.png",
            "UefnOutputLogAfterClick-*.png",
            "UefnOutputLogSecondClick-*.png",
            "UefnCtrlBacktickAttempt-*.png",
            "uefn-tools-menu-*.png",
            "uefn-window-*.png",
            "uefn-output-log-*.png",
            "uefn-output-log-backtick-*.png",
            "uefn-compact-console-open-*.png",
            "uefn-scan-console-open-*.png",
            "uefn-after-console-cycle-paste-*.png",
            "uefn-manual-bridge-activation-*.json",
            "uefn-outputlog-console-cycle-activation-*.json"
        };
        var files = new Dictionary<string, FileInfo>(StringComparer.OrdinalIgnoreCase);
        foreach (var pattern in patterns)
        {
            foreach (var file in Directory.EnumerateFiles(logsDir, pattern, SearchOption.TopDirectoryOnly))
            {
                files[file] = new FileInfo(file);
            }
        }

        foreach (var info in files.Values.OrderByDescending(file => file.LastWriteTimeUtc).Take(12))
        {
            var artifact = new JsonObject
            {
                ["path"] = info.FullName,
                ["file_name"] = info.Name,
                ["last_write_utc"] = info.LastWriteTimeUtc.ToString("O"),
                ["size_bytes"] = info.Length
            };

            if (string.Equals(info.Extension, ".json", StringComparison.OrdinalIgnoreCase))
            {
                artifact["probe_summary"] = BuildUefnActivationUiArtifactProbeSummary(info.FullName);
            }

            result.Add(artifact);
        }

        return result;
    }

    private static JsonObject BuildUefnActivationUiProbeEvidence(JsonArray artifacts)
    {
        var summaries = new JsonArray();
        JsonObject? latestSummary = null;
        var jsonProbeCount = 0;
        var commandSentCount = 0;
        var noBridgeStatusWhileRespondingCount = 0;
        var parseFailureCount = 0;
        var bridgeStatusObserved = false;
        var httpStatusObserved = false;
        var newCrashObserved = false;

        foreach (var artifact in artifacts.OfType<JsonObject>())
        {
            if (artifact["probe_summary"] is not JsonObject summary)
            {
                continue;
            }

            jsonProbeCount++;
            if (latestSummary is null)
            {
                latestSummary = (JsonObject)summary.DeepClone();
            }

            summaries.Add(summary.DeepClone());
            if (!string.IsNullOrWhiteSpace((string?)summary["command_sent"]))
            {
                commandSentCount++;
            }
            if ((bool?)summary["bridge_status_exists"] == true)
            {
                bridgeStatusObserved = true;
            }
            if ((bool?)summary["http_status_exists"] == true)
            {
                httpStatusObserved = true;
            }
            if ((bool?)summary["new_crash_observed"] == true)
            {
                newCrashObserved = true;
            }
            if (string.Equals((string?)summary["outcome"], "command_sent_no_bridge_status_editor_responding", StringComparison.OrdinalIgnoreCase))
            {
                noBridgeStatusWhileRespondingCount++;
            }
            if (string.Equals((string?)summary["status"], "parse_failed", StringComparison.OrdinalIgnoreCase))
            {
                parseFailureCount++;
            }
        }

        var status = jsonProbeCount == 0
            ? "no_json_probe_artifacts"
            : bridgeStatusObserved || httpStatusObserved
                ? "bridge_status_observed"
                : newCrashObserved
                    ? "new_crash_after_probe"
                    : noBridgeStatusWhileRespondingCount > 0
                        ? "command_sent_no_bridge_status_editor_responding"
                        : parseFailureCount == jsonProbeCount
                            ? "probe_artifacts_unreadable"
                            : "probe_artifacts_not_conclusive";

        return new JsonObject
        {
            ["status"] = status,
            ["artifact_count"] = artifacts.Count,
            ["json_probe_count"] = jsonProbeCount,
            ["command_sent_probe_count"] = commandSentCount,
            ["no_bridge_status_while_editor_responding_count"] = noBridgeStatusWhileRespondingCount,
            ["bridge_status_observed"] = bridgeStatusObserved,
            ["http_status_observed"] = httpStatusObserved,
            ["new_crash_observed"] = newCrashObserved,
            ["parse_failure_count"] = parseFailureCount,
            ["latest_json_probe"] = latestSummary,
            ["json_probe_summaries"] = summaries
        };
    }

    private static JsonObject BuildUefnActivationUiArtifactProbeSummary(string path)
    {
        var result = new JsonObject
        {
            ["path"] = path,
            ["file_name"] = Path.GetFileName(path),
            ["status"] = "not_read"
        };

        try
        {
            if (JsonNode.Parse(File.ReadAllText(path, Encoding.UTF8)) is not JsonObject parsed)
            {
                result["status"] = "parse_failed";
                result["error"] = "Root JSON node is not an object.";
                return result;
            }

            var bridgeStatusExists = ReadJsonBool(parsed, "bridgeStatusExists");
            var httpStatusExists = ReadJsonBool(parsed, "httpStatusExists");
            var newCrashObserved = ReadJsonBool(parsed, "newCrashObserved");
            var foregroundMatchedBefore = ReadJsonBool(parsed, "foregroundMatchedBefore", "foregroundMatchedUefnBeforeHotkey");
            var foregroundMatchedAfter = ReadJsonBool(parsed, "foregroundMatchedAfter", "foregroundMatchedUefnAfter");
            var polls = parsed["polls"] as JsonArray;
            JsonObject? finalPoll = null;
            if (polls is not null)
            {
                foreach (var poll in polls.OfType<JsonObject>())
                {
                    finalPoll = poll;
                }
            }

            var finalProcessAlive = finalPoll is null ? null : ReadJsonBool(finalPoll, "processAlive");
            var finalResponding = finalPoll is null ? null : ReadJsonBool(finalPoll, "responding");
            var finalBridgeStatusExists = finalPoll is null ? null : ReadJsonBool(finalPoll, "bridgeStatusExists");
            var finalHttpStatusExists = finalPoll is null ? null : ReadJsonBool(finalPoll, "httpStatusExists");
            var commandSent = ReadJsonString(parsed, "commandSent") ?? "";
            var outcome = BuildUefnActivationUiProbeOutcome(
                commandSent,
                bridgeStatusExists,
                httpStatusExists,
                newCrashObserved,
                finalProcessAlive,
                finalResponding,
                finalBridgeStatusExists,
                finalHttpStatusExists);

            result["status"] = "parsed";
            result["generated_utc"] = ReadJsonString(parsed, "generatedUtc") ?? "";
            result["method"] = ReadJsonString(parsed, "method") ?? InferUefnActivationUiProbeMethod(path);
            result["command_sent"] = commandSent;
            result["process_id"] = ReadJsonInt(parsed, "processId");
            result["foreground_matched_before"] = foregroundMatchedBefore;
            result["foreground_matched_after"] = foregroundMatchedAfter;
            result["bridge_status_exists"] = bridgeStatusExists;
            result["http_status_exists"] = httpStatusExists;
            result["newest_crash_before_utc"] = ReadJsonString(parsed, "newestCrashBeforeUtc") ?? "";
            result["newest_crash_after_utc"] = ReadJsonString(parsed, "newestCrashAfterUtc") ?? "";
            result["new_crash_observed"] = newCrashObserved;
            result["poll_count"] = polls?.Count ?? 0;
            result["final_poll"] = finalPoll is null
                ? null
                : new JsonObject
                {
                    ["second"] = ReadJsonInt(finalPoll, "second"),
                    ["process_alive"] = finalProcessAlive,
                    ["responding"] = finalResponding,
                    ["bridge_status_exists"] = finalBridgeStatusExists,
                    ["http_status_exists"] = finalHttpStatusExists
                };
            result["outcome"] = outcome;
            return result;
        }
        catch (Exception ex)
        {
            result["status"] = "parse_failed";
            result["error"] = $"{ex.GetType().Name}: {ex.Message}";
            return result;
        }
    }

    private static string BuildUefnActivationUiProbeOutcome(
        string commandSent,
        bool? bridgeStatusExists,
        bool? httpStatusExists,
        bool? newCrashObserved,
        bool? finalProcessAlive,
        bool? finalResponding,
        bool? finalBridgeStatusExists,
        bool? finalHttpStatusExists)
    {
        if (bridgeStatusExists == true || httpStatusExists == true || finalBridgeStatusExists == true || finalHttpStatusExists == true)
        {
            return "bridge_status_observed";
        }
        if (newCrashObserved == true)
        {
            return "new_crash_after_probe";
        }
        if (!string.IsNullOrWhiteSpace(commandSent) && finalProcessAlive == true && finalResponding == true)
        {
            return "command_sent_no_bridge_status_editor_responding";
        }
        if (!string.IsNullOrWhiteSpace(commandSent))
        {
            return "command_sent_no_bridge_status";
        }
        return "not_conclusive";
    }

    private static string InferUefnActivationUiProbeMethod(string path)
    {
        var name = Path.GetFileNameWithoutExtension(path);
        if (name.StartsWith("uefn-outputlog-console-cycle-activation-", StringComparison.OrdinalIgnoreCase))
        {
            return "output_log_backtick_focus_cycle_then_paste_enter";
        }
        if (name.StartsWith("uefn-manual-bridge-activation-", StringComparison.OrdinalIgnoreCase))
        {
            return "focused_window_hotkey_then_paste_enter";
        }
        return "";
    }

    private static bool? ReadJsonBool(JsonObject obj, params string[] propertyNames)
    {
        foreach (var propertyName in propertyNames)
        {
            if (obj.TryGetPropertyValue(propertyName, out var node)
                && node is JsonValue value
                && value.TryGetValue<bool>(out var result))
            {
                return result;
            }
        }
        return null;
    }

    private static int? ReadJsonInt(JsonObject obj, params string[] propertyNames)
    {
        foreach (var propertyName in propertyNames)
        {
            if (obj.TryGetPropertyValue(propertyName, out var node)
                && node is JsonValue value)
            {
                if (value.TryGetValue<int>(out var intValue))
                {
                    return intValue;
                }
                if (value.TryGetValue<long>(out var longValue) && longValue is >= int.MinValue and <= int.MaxValue)
                {
                    return (int)longValue;
                }
            }
        }
        return null;
    }

    private static string? ReadJsonString(JsonObject obj, params string[] propertyNames)
    {
        foreach (var propertyName in propertyNames)
        {
            if (obj.TryGetPropertyValue(propertyName, out var node)
                && node is JsonValue value
                && value.TryGetValue<string>(out var result))
            {
                return result;
            }
        }
        return null;
    }

    private static string UefnVerificationBridgeMode(string runtime)
        => runtime switch
        {
            "commandlet" => "python_script_commandlet",
            "http-bridge" => "live_editor_http_tick_bridge",
            "reflection" => "uefn_generated_verse_asset_reflection",
            "asset-registry" => "uefn_generated_asset_registry_cache",
            "remote" => "existing_editor_remote_execution",
            "editor-script" => "editor_execute_python_script",
            "startup" => "project_startup_init_unreal_ue_pythonpath",
            "pending" => "project_startup_pending_json_init_unreal",
            "pending-status" => "project_startup_pending_status",
            _ => runtime
        };

    private static JsonArray CloneJsonArray(JsonArray source)
        => new(source.Select(value => value?.DeepClone()).ToArray());

    private static JsonObject BuildUefnHttpBridgeRuntimeState(JsonObject config, string uefnExe, JsonObject? probe = null, JsonObject? hostRuntimeDiagnostics = null)
    {
        var effectiveProbe = probe ?? ProbeUefnHttpVerificationBridge(TimeSpan.FromMilliseconds(500));
        var effectiveDiagnostics = hostRuntimeDiagnostics ?? BuildUefnVerificationHostRuntimeDiagnostics(config, uefnExe);
        var statusPath = BuildUefnHttpBridgeStatusPath(config);
        var statusSnapshot = BuildJsonFileSnapshot(statusPath);
        var statusJson = statusSnapshot["json"] as JsonObject;
        var runningProcessIds = GetRunningProcessIdsByExecutableName(uefnExe);
        var runningProcessCount = (int?)effectiveDiagnostics["running_uefn_process_count"] ?? runningProcessIds.Count;
        var bridgeRunning = string.Equals((string?)effectiveProbe["status"], "running", StringComparison.OrdinalIgnoreCase);
        var statusExists = (bool?)statusSnapshot["exists"] == true;
        var state = bridgeRunning
            ? "running"
            : runningProcessCount == 0
                ? "no_live_uefn_editor"
                : statusExists
                    ? "stale_status_no_listener"
                    : "not_running";

        var result = new JsonObject
        {
            ["state"] = state,
            ["http_bridge_running"] = bridgeRunning,
            ["running_uefn_process_count"] = runningProcessCount,
            ["running_process_ids"] = runningProcessIds,
            ["status_file"] = statusSnapshot,
            ["probe"] = effectiveProbe.DeepClone(),
            ["host_runtime_diagnostics"] = effectiveDiagnostics.DeepClone()
        };

        if (statusJson is not null)
        {
            var statusUpdatedUtc = TryParseDateTimeOffset((string?)statusJson["updated_utc"]);
            if (statusUpdatedUtc.HasValue)
            {
                result["status_updated_utc"] = statusUpdatedUtc.Value.ToString("O");
                result["status_age_seconds"] = Math.Max(0, (long)Math.Round((DateTimeOffset.UtcNow - statusUpdatedUtc.Value).TotalSeconds));
            }

            var statusPid = (int?)statusJson["pid"];
            if (statusPid.HasValue)
            {
                result["status_pid"] = statusPid.Value;
                try
                {
                    using var process = Process.GetProcessById(statusPid.Value);
                    result["status_pid_running"] = !process.HasExited;
                    result["status_pid_process_name"] = process.ProcessName;
                }
                catch
                {
                    result["status_pid_running"] = false;
                }
            }
        }

        result["stale_reason"] = state switch
        {
            "no_live_uefn_editor" => "No UEFN editor process for the configured executable is currently running.",
            "stale_status_no_listener" => "The HTTP bridge status file exists, but no bridge listener responded on the configured localhost port range.",
            "not_running" => "No live HTTP bridge listener responded and no status file exists yet.",
            _ => ""
        };

        return result;
    }

    private static JsonObject ProbeUefnHttpVerificationBridge(TimeSpan timeout)
    {
        var attempts = new JsonArray();
        for (var port = UefnHttpVerificationBridgeDefaultPort; port <= UefnHttpVerificationBridgeMaxPort; port++)
        {
            var url = $"http://127.0.0.1:{port}/";
            var attempt = new JsonObject
            {
                ["url"] = url,
                ["port"] = port
            };
            try
            {
                using var client = new HttpClient { Timeout = timeout };
                using var response = client.GetAsync(url).GetAwaiter().GetResult();
                var body = response.Content.ReadAsStringAsync().GetAwaiter().GetResult();
                attempt["http_status"] = (int)response.StatusCode;
                attempt["body"] = body.Length > 2048 ? body[..2048] : body;
                if (response.IsSuccessStatusCode)
                {
                    var parsed = JsonNode.Parse(body)?.AsObject();
                    var app = (string?)parsed?["app"] ?? "";
                    if (app.Contains("CodexUefnTools Verification Bridge", StringComparison.OrdinalIgnoreCase))
                    {
                        attempts.Add(attempt);
                        return new JsonObject
                        {
                            ["status"] = "running",
                            ["url"] = url.TrimEnd('/'),
                            ["port"] = port,
                            ["response"] = parsed?.DeepClone(),
                            ["attempts"] = attempts
                        };
                    }
                    attempt["app"] = app;
                }
            }
            catch (Exception ex) when (ex is HttpRequestException or TaskCanceledException or InvalidOperationException or JsonException)
            {
                attempt["error"] = ex.GetType().Name;
                attempt["message"] = ex.Message;
            }
            attempts.Add(attempt);
        }

        return new JsonObject
        {
            ["status"] = "not_running",
            ["port_range"] = $"{UefnHttpVerificationBridgeDefaultPort}-{UefnHttpVerificationBridgeMaxPort}",
            ["attempts"] = attempts
        };
    }

    private static JsonObject PostJsonToUefnHttpVerificationBridge(string url, JsonObject payload, TimeSpan timeout)
    {
        using var client = new HttpClient { Timeout = timeout };
        using var content = new StringContent(payload.ToJsonString(JsonOptions), Encoding.UTF8, "application/json");
        using var response = client.PostAsync(url, content).GetAwaiter().GetResult();
        var body = response.Content.ReadAsStringAsync().GetAwaiter().GetResult();
        var parsed = string.IsNullOrWhiteSpace(body)
            ? new JsonObject()
            : JsonNode.Parse(body)?.AsObject() ?? new JsonObject();
        parsed["http_status"] = (int)response.StatusCode;
        parsed["http_success"] = response.IsSuccessStatusCode;
        parsed["url"] = url;
        if (!response.IsSuccessStatusCode && parsed["error"] is null)
        {
            parsed["error"] = body;
        }
        return parsed;
    }

    private static int RunUefnHttpBridgeVerification(JsonObject config, string requestPath, string verifierScriptPath, string reportPath, int timeoutSeconds)
    {
        var uefnExe = ResolveUefnEditorExe(config);
        var id = Path.GetFileNameWithoutExtension(verifierScriptPath).Replace("VerifyUefn-", "", StringComparison.OrdinalIgnoreCase);
        var effectiveTimeoutSeconds = timeoutSeconds > 0 ? timeoutSeconds : 1200;
        var revisionControlIgnore = EnsureUefnBridgeRevisionControlIgnore(config);
        var contentPath = (string?)config["uefnContentPath"] ?? "";
        var pythonDir = Path.Combine(contentPath, "Python");
        var httpBridgeScriptPath = Path.Combine(pythonDir, "codex_uefn_verify_http_bridge.py");
        var httpBridgeStatusPath = Path.Combine(pythonDir, "codex_uefn_verify_http_bridge_status.json");
        if (!UefnBridgeRevisionControlIgnorePassed(revisionControlIgnore))
        {
            WriteUefnBridgeFailureReport(
                reportPath,
                "uefn.http_bridge_revision_control_ignore_failed",
                "The live UEFN HTTP bridge writes verification-only files under Content/Python, but the configured UEFN project .urcignore could not be verified or updated to exclude that path.",
                new JsonObject
                {
                    ["request_path"] = requestPath,
                    ["verifier_script"] = verifierScriptPath,
                    ["http_bridge_script_path"] = httpBridgeScriptPath,
                    ["http_bridge_status_path"] = httpBridgeStatusPath,
                    ["revision_control_ignore"] = revisionControlIgnore.DeepClone()
                },
                "uefn_editor_python_http_bridge");
            return 1;
        }
        var startupBridgePath = EnsureUefnStartupVerificationBridge(config);
        pythonDir = Path.GetDirectoryName(startupBridgePath) ?? pythonDir;
        httpBridgeScriptPath = Path.Combine(pythonDir, "codex_uefn_verify_http_bridge.py");
        httpBridgeStatusPath = Path.Combine(pythonDir, "codex_uefn_verify_http_bridge_status.json");
        var syntaxCheck = RunUefnPythonSyntaxCheck(config, httpBridgeScriptPath, "http_verification_bridge_script");
        if (!PythonSyntaxCheckPassed(syntaxCheck))
        {
            WriteUefnBridgeFailureReport(
                reportPath,
                "uefn.http_bridge_python_syntax_failed",
                "The UEFN HTTP verification bridge failed syntax compilation with the UEFN-bundled Python runtime.",
                new JsonObject
                {
                    ["request_path"] = requestPath,
                    ["verifier_script"] = verifierScriptPath,
                    ["http_bridge_script_path"] = httpBridgeScriptPath,
                    ["http_bridge_status_path"] = httpBridgeStatusPath,
                    ["http_bridge_syntax_check"] = syntaxCheck.DeepClone(),
                    ["revision_control_ignore"] = revisionControlIgnore.DeepClone()
                },
                "uefn_editor_python_http_bridge");
            return 1;
        }

        var probe = ProbeUefnHttpVerificationBridge(TimeSpan.FromSeconds(1));
        if (!string.Equals((string?)probe["status"], "running", StringComparison.OrdinalIgnoreCase))
        {
            var runningUefnProcesses = GetRunningProcessIdsByExecutableName(uefnExe);
            var hostRuntimeDiagnostics = BuildUefnVerificationHostRuntimeDiagnostics(config, uefnExe);
            var httpBridgeRuntimeState = BuildUefnHttpBridgeRuntimeState(config, uefnExe, probe, hostRuntimeDiagnostics);
            var pythonActivationSurface = BuildUefnPythonActivationSurfaceDiagnostics(config, uefnExe, hostRuntimeDiagnostics, probe);
            var bridgeState = (string?)httpBridgeRuntimeState["state"] ?? "";
            var issueCode = bridgeState switch
            {
                "no_live_uefn_editor" => "uefn.http_bridge_no_live_uefn_editor",
                "stale_status_no_listener" => "uefn.http_bridge_status_stale",
                _ => "uefn.http_bridge_not_running"
            };
            var issueMessage = bridgeState switch
            {
                "no_live_uefn_editor" => "No live UEFN editor process is running for the configured executable, so the live Python HTTP verification bridge cannot be reached. Open the configured UEFN project and run http_bridge_python_console_command in the UEFN Python console.",
                "stale_status_no_listener" => "A UEFN HTTP bridge status file exists, but no bridge listener responded on localhost. Restart the bridge in the current UEFN Python console before treating UEFN-side verification as available.",
                _ => "The live UEFN HTTP verification bridge is not running. Open the configured UEFN project and run http_bridge_python_console_command in the UEFN Python console."
            };
            WriteUefnBridgeFailureReport(
                reportPath,
                issueCode,
                issueMessage,
                new JsonObject
                {
                    ["request_path"] = requestPath,
                    ["verifier_script"] = verifierScriptPath,
                    ["http_bridge_script_path"] = httpBridgeScriptPath,
                    ["http_bridge_status_path"] = httpBridgeStatusPath,
                    ["http_bridge_python_console_command"] = BuildUefnHttpBridgePythonConsoleCommand(config),
                    ["http_bridge_unreal_console_command"] = BuildUefnHttpBridgeUnrealConsoleCommand(config),
                    ["manual_bridge_python_console_command"] = BuildUefnManualBridgePythonConsoleCommand(config),
                    ["package_bridge_python_console_command"] = BuildUefnPackageBridgePythonConsoleCommand(config),
                    ["package_bridge_init_path"] = BuildUefnBridgePackageInitPath(config),
                    ["running_process_ids"] = runningUefnProcesses,
                    ["probe"] = probe.DeepClone(),
                    ["http_bridge_runtime_state"] = httpBridgeRuntimeState,
                    ["python_activation_surface"] = pythonActivationSurface,
                    ["host_runtime_diagnostics"] = hostRuntimeDiagnostics.DeepClone(),
                    ["http_bridge_syntax_check"] = syntaxCheck.DeepClone(),
                    ["revision_control_ignore"] = revisionControlIgnore.DeepClone()
                },
                "uefn_editor_python_http_bridge");
            return 1;
        }

        var bridgeUrl = ((string?)probe["url"] ?? "").TrimEnd('/');
        var request = new JsonObject
        {
            ["command"] = "verify_async",
            ["request_id"] = id,
            ["request_path"] = requestPath,
            ["verifier_script"] = verifierScriptPath,
            ["report_path"] = reportPath,
            ["timeout_seconds"] = effectiveTimeoutSeconds
        };

        JsonObject postResponse;
        try
        {
            postResponse = PostJsonToUefnHttpVerificationBridge(bridgeUrl, request, TimeSpan.FromSeconds(10));
        }
        catch (Exception ex) when (ex is HttpRequestException or TaskCanceledException or InvalidOperationException)
        {
            WriteUefnBridgeFailureReport(
                reportPath,
                "uefn.http_bridge_post_failed",
                "The live UEFN HTTP verification bridge did not accept the verification request.",
                new JsonObject
                {
                    ["request_path"] = requestPath,
                    ["verifier_script"] = verifierScriptPath,
                    ["bridge_url"] = bridgeUrl,
                    ["post_error"] = ex.Message,
                    ["probe"] = probe.DeepClone(),
                    ["http_bridge_syntax_check"] = syntaxCheck.DeepClone(),
                    ["revision_control_ignore"] = revisionControlIgnore.DeepClone()
                },
                "uefn_editor_python_http_bridge");
            return 1;
        }

        if ((bool?)postResponse["http_success"] != true)
        {
            WriteUefnBridgeFailureReport(
                reportPath,
                "uefn.http_bridge_rejected_request",
                "The live UEFN HTTP verification bridge rejected the verification request.",
                new JsonObject
                {
                    ["request_path"] = requestPath,
                    ["verifier_script"] = verifierScriptPath,
                    ["bridge_url"] = bridgeUrl,
                    ["post_response"] = postResponse.DeepClone(),
                    ["probe"] = probe.DeepClone(),
                    ["http_bridge_syntax_check"] = syntaxCheck.DeepClone(),
                    ["revision_control_ignore"] = revisionControlIgnore.DeepClone()
                },
                "uefn_editor_python_http_bridge");
            return 1;
        }

        var deadline = DateTimeOffset.UtcNow.AddSeconds(effectiveTimeoutSeconds);
        while (DateTimeOffset.UtcNow < deadline)
        {
            if (File.Exists(reportPath))
            {
                break;
            }
            Thread.Sleep(TimeSpan.FromSeconds(1));
        }

        var finalProbe = ProbeUefnHttpVerificationBridge(TimeSpan.FromSeconds(1));
        var bridgeStatus = TryLoadJsonObject(httpBridgeStatusPath);
        if (!File.Exists(reportPath))
        {
            WriteUefnBridgeFailureReport(
                reportPath,
                "uefn.http_bridge_report_missing",
                "The live UEFN HTTP verification bridge accepted the request but no verification report was written before timeout.",
                new JsonObject
                {
                    ["request_path"] = requestPath,
                    ["verifier_script"] = verifierScriptPath,
                    ["bridge_url"] = bridgeUrl,
                    ["timeout_seconds"] = effectiveTimeoutSeconds,
                    ["post_response"] = postResponse.DeepClone(),
                    ["initial_probe"] = probe.DeepClone(),
                    ["final_probe"] = finalProbe.DeepClone(),
                    ["http_bridge_status_path"] = httpBridgeStatusPath,
                    ["http_bridge_status"] = bridgeStatus?.DeepClone(),
                    ["http_bridge_syntax_check"] = syntaxCheck.DeepClone(),
                    ["revision_control_ignore"] = revisionControlIgnore.DeepClone()
                },
                "uefn_editor_python_http_bridge");
            return 1;
        }

        var report = JsonNode.Parse(File.ReadAllText(reportPath))?.AsObject();
        if (report is not null)
        {
            var bridge = report["bridge"] as JsonObject;
            if (bridge is null)
            {
                bridge = new JsonObject();
                report["bridge"] = bridge;
            }
            bridge["http_bridge"] = new JsonObject
            {
                ["bridge_url"] = bridgeUrl,
                ["request_path"] = requestPath,
                ["verifier_script"] = verifierScriptPath,
                ["http_bridge_script_path"] = httpBridgeScriptPath,
                ["http_bridge_status_path"] = httpBridgeStatusPath,
                ["http_bridge_status"] = bridgeStatus?.DeepClone(),
                ["post_response"] = postResponse.DeepClone(),
                ["initial_probe"] = probe.DeepClone(),
                ["final_probe"] = finalProbe.DeepClone(),
                ["http_bridge_syntax_check"] = syntaxCheck.DeepClone(),
                ["revision_control_ignore"] = revisionControlIgnore.DeepClone()
            };
            SaveJson(reportPath, report);
        }

        return string.Equals((string?)report?["status"], "passed", StringComparison.OrdinalIgnoreCase) ? 0 : 1;
    }

    private static int RunUefnAssetReflectionDigestVerification(JsonObject config, JsonObject request, string requestPath, string reportPath)
    {
        var uefnExe = ResolveUefnEditorExe(config);
        var diagnostics = BuildUefnVerificationHostRuntimeDiagnostics(config, uefnExe);
        var projectPath = (string?)config["uefnProject"] ?? "";
        var projectName = Path.GetFileNameWithoutExtension(projectPath);
        var digestPath = ResolveUefnVerseAssetReflectionDigestPath(projectName);
        var snapshotPath = ResolveUefnVerseAssetReflectionSnapshotPath(projectName);
        var digestExists = File.Exists(digestPath);
        var snapshotExists = File.Exists(snapshotPath);
        var digestText = digestExists ? File.ReadAllText(digestPath, Encoding.UTF8) : "";
        var snapshotText = snapshotExists ? File.ReadAllText(snapshotPath, Encoding.UTF8) : "";
        DateTimeOffset? digestLastWriteUtc = digestExists
            ? new DateTimeOffset(File.GetLastWriteTimeUtc(digestPath), TimeSpan.Zero)
            : null;
        DateTimeOffset? snapshotLastWriteUtc = snapshotExists
            ? new DateTimeOffset(File.GetLastWriteTimeUtc(snapshotPath), TimeSpan.Zero)
            : null;
        var latestProcessStartUtc = LatestRunningUefnProcessStartUtc(diagnostics);
        var digestGeneratedForCurrentSession = digestLastWriteUtc.HasValue
            && latestProcessStartUtc.HasValue
            && digestLastWriteUtc.Value >= latestProcessStartUtc.Value.AddSeconds(-5);
        var snapshotGeneratedForCurrentSession = snapshotLastWriteUtc.HasValue
            && latestProcessStartUtc.HasValue
            && snapshotLastWriteUtc.Value >= latestProcessStartUtc.Value.AddSeconds(-5);
        var reflectionOutputExists = digestExists || snapshotExists;
        var reflectionOutputGeneratedForCurrentSession = digestGeneratedForCurrentSession || snapshotGeneratedForCurrentSession;
        var logEvidence = diagnostics["editor_log_evidence"] as JsonObject;
        var targetProjectLogged = (bool?)logEvidence?["target_project_logged"] == true;
        var pythonEnabled = (bool?)logEvidence?["python_enabled"] == true;
        var runningProcessCount = (int?)diagnostics["running_uefn_process_count"] ?? 0;
        var requestPacketPaths = request["packet_paths"] as JsonArray;
        var requestPacketCount = requestPacketPaths?.Count ?? 0;
        var checks = new JsonArray();
        var issues = new JsonArray();

        void AddIssue(string code, string message, JsonObject? details = null)
        {
            var issue = new JsonObject
            {
                ["severity"] = "error",
                ["code"] = code,
                ["message"] = message
            };
            if (details is not null)
            {
                issue["details"] = details;
            }
            issues.Add(issue);
        }

        void AddReflectionFailureIssue(JsonObject check, string targetKind)
        {
            var package = (string?)check["package"] ?? "";
            var assetClass = (string?)check["asset_class"] ?? "";
            var typeMappingStatus = (string?)check["type_mapping_status"] ?? "";
            var code = typeMappingStatus switch
            {
                "asset_class_missing_fail_closed" => "uefn.reflection_asset_class_missing",
                "unknown_asset_class_fail_closed" => "uefn.reflection_asset_class_unknown",
                "known_class_not_reflected_by_current_digest_fail_closed" => "uefn.reflection_asset_class_not_exposed",
                _ => "uefn.reflection_asset_missing"
            };
            var message = typeMappingStatus switch
            {
                "asset_class_missing_fail_closed" =>
                    $"UEFN reflection verification cannot prove the {targetKind} because no asset class metadata was available and no exact snapshot type safely inferred it: {package}",
                "unknown_asset_class_fail_closed" =>
                    $"UEFN reflection verification cannot prove the {targetKind} because asset class '{assetClass}' has no known safe Verse reflection mapping: {package}",
                "known_class_not_reflected_by_current_digest_fail_closed" =>
                    $"UEFN's generated Verse asset reflection does not expose {assetClass} packages in this UEFN session, so full package-load verification is required for the {targetKind}: {package}",
                _ =>
                    $"UEFN's generated Verse asset reflection outputs did not prove the {targetKind} is reflected: {package}"
            };

            AddIssue(
                code,
                message,
                new JsonObject
                {
                    ["package"] = package,
                    ["asset_class"] = assetClass,
                    ["type_mapping_status"] = typeMappingStatus,
                    ["full_package_load_verification_required"] = (bool?)check["passed"] != true
                });
        }

        if (runningProcessCount == 0)
        {
            AddIssue(
                "uefn.reflection_requires_running_editor",
                "UEFN asset reflection verification requires the configured UEFN project to be open so generated Verse reflection outputs can be tied to a live editor session.");
        }
        if (!targetProjectLogged)
        {
            AddIssue(
                "uefn.reflection_project_identity_unverified",
                "The live UEFN log did not prove that the configured target project is loaded.");
        }
        if (!reflectionOutputExists)
        {
            AddIssue(
                "uefn.reflection_outputs_missing",
                "UEFN has not generated a Verse asset reflection digest or snapshot for this project.");
        }
        else if (!reflectionOutputGeneratedForCurrentSession)
        {
            AddIssue(
                "uefn.reflection_outputs_stale_or_unverified",
                "The UEFN Verse asset reflection outputs do not have a last-write timestamp tied to the current running UEFN session.");
        }

        var packageFiles = request["package_files"] as JsonArray;
        if (packageFiles is { Count: > 0 })
        {
            foreach (var packageFile in packageFiles.OfType<JsonObject>())
            {
                var check = BuildUefnVerseAssetReflectionCheck(packageFile, digestText, snapshotText, projectName);
                checks.Add(check);
                if ((bool?)check["passed"] != true)
                {
                    AddReflectionFailureIssue(check, "migrated package");
                }
            }
        }
        else
        {
            foreach (var asset in ((request["assets"] as JsonArray) ?? []).OfType<JsonValue>())
            {
                var packageFile = new JsonObject
                {
                    ["package"] = asset.GetValue<string>(),
                    ["asset_class"] = ""
                };
                var check = BuildUefnVerseAssetReflectionCheck(packageFile, digestText, snapshotText, projectName);
                checks.Add(check);
                if ((bool?)check["passed"] != true)
                {
                    AddReflectionFailureIssue(check, "requested asset");
                }
            }
        }

        var typeMappingSummary = BuildUefnReflectionTypeMappingSummary(checks);

        var report = new JsonObject
        {
            ["schemaVersion"] = "1.0.0",
            ["tool"] = "CodexUefnTools.Cli",
            ["runtime"] = "uefn_generated_verse_asset_reflection",
            ["request_path"] = requestPath,
            ["packet_path"] = (string?)request["packet_path"],
            ["packet_paths"] = requestPacketPaths is null ? new JsonArray() : CloneJsonArray(requestPacketPaths),
            ["packet_count"] = requestPacketCount,
            ["packet_selection"] = request["packet_selection"]?.DeepClone(),
            ["uefn_project"] = projectPath,
            ["status"] = issues.Count == 0 ? "passed" : "failed",
            ["unknown_is_pass"] = false,
            ["project_context"] = new JsonObject
            {
                ["identity_verified"] = targetProjectLogged,
                ["python_enabled"] = pythonEnabled,
                ["running_uefn_process_count"] = runningProcessCount,
                ["latest_running_process_start_utc"] = latestProcessStartUtc?.ToString("O") ?? "",
                ["digest_generated_for_current_session"] = digestGeneratedForCurrentSession,
                ["snapshot_generated_for_current_session"] = snapshotGeneratedForCurrentSession,
                ["reflection_output_generated_for_current_session"] = reflectionOutputGeneratedForCurrentSession
            },
            ["bridge"] = new JsonObject
            {
                ["mode"] = "uefn_generated_verse_asset_reflection",
                ["selection"] = (string?)request["verification_bridge"]?["selection"] ?? "",
                ["host_runtime_diagnostics"] = diagnostics.DeepClone()
            },
            ["uefn_asset_reflection"] = new JsonObject
            {
                ["status"] = issues.Count == 0 ? "passed" : "failed",
                ["scope"] = "UEFN-generated Verse asset reflection digest and snapshot; proves reflected project assets only, not full Python load_asset coverage.",
                ["project_name"] = projectName,
                ["digest_path"] = digestPath,
                ["snapshot_path"] = snapshotPath,
                ["digest_exists"] = digestExists,
                ["snapshot_exists"] = snapshotExists,
                ["digest_last_write_utc"] = digestLastWriteUtc?.ToString("O") ?? "",
                ["snapshot_last_write_utc"] = snapshotLastWriteUtc?.ToString("O") ?? "",
                ["digest_generated_for_current_session"] = digestGeneratedForCurrentSession,
                ["snapshot_generated_for_current_session"] = snapshotGeneratedForCurrentSession,
                ["reflection_output_generated_for_current_session"] = reflectionOutputGeneratedForCurrentSession,
                ["packet_count"] = requestPacketCount,
                ["checked_package_count"] = checks.Count,
                ["passed_package_count"] = checks.OfType<JsonObject>().Count(check => (bool?)check["passed"] == true),
                ["failed_package_count"] = checks.OfType<JsonObject>().Count(check => (bool?)check["passed"] != true),
                ["type_mapping_summary"] = typeMappingSummary
            },
            ["reflection_checks"] = checks,
            ["asset_checks"] = new JsonArray(),
            ["package_asset_checks"] = new JsonArray(),
            ["file_checks"] = new JsonArray(),
            ["issues"] = issues
        };
        SaveJson(reportPath, report);
        return issues.Count == 0 ? 0 : 1;
    }

    private static int RunUefnAssetRegistryCacheVerification(JsonObject config, JsonObject request, string requestPath, string reportPath)
    {
        var uefnExe = ResolveUefnEditorExe(config);
        var diagnostics = BuildUefnVerificationHostRuntimeDiagnostics(config, uefnExe);
        var projectPath = (string?)config["uefnProject"] ?? "";
        var projectName = Path.GetFileNameWithoutExtension(projectPath);
        var cacheFiles = ResolveUefnAssetRegistryCacheFiles();
        var selectedCache = cacheFiles.FirstOrDefault();
        var cacheExists = selectedCache is not null && selectedCache.Exists;
        var cacheBytes = cacheExists ? File.ReadAllBytes(selectedCache!.FullName) : [];
        DateTimeOffset? cacheLastWriteUtc = cacheExists
            ? new DateTimeOffset(selectedCache!.LastWriteTimeUtc, TimeSpan.Zero)
            : null;
        var latestProcessStartUtc = LatestRunningUefnProcessStartUtc(diagnostics);
        var cacheGeneratedForCurrentSession = cacheLastWriteUtc.HasValue
            && latestProcessStartUtc.HasValue
            && cacheLastWriteUtc.Value >= latestProcessStartUtc.Value.AddSeconds(-5);
        var registryLogEvidence = BuildUefnAssetRegistryCacheLogEvidence(latestProcessStartUtc?.UtcDateTime);
        var projectSessionLogEvidence = BuildUefnProjectSessionLogEvidence(config, latestProcessStartUtc?.UtcDateTime);
        var logEvidence = diagnostics["editor_log_evidence"] as JsonObject;
        var targetProjectLogged = (bool?)logEvidence?["target_project_logged"] == true;
        var projectMountLogged = (bool?)projectSessionLogEvidence["project_mount_logged"] == true;
        var projectOpenSuccessLogged = (bool?)projectSessionLogEvidence["project_open_success_logged"] == true;
        var runningProcessCount = (int?)diagnostics["running_uefn_process_count"] ?? 0;
        var requestPacketPaths = request["packet_paths"] as JsonArray;
        var requestPacketCount = requestPacketPaths?.Count ?? 0;
        var checks = new JsonArray();
        var issues = new JsonArray();

        void AddIssue(string code, string message, JsonObject? details = null)
        {
            var issue = new JsonObject
            {
                ["severity"] = "error",
                ["code"] = code,
                ["message"] = message
            };
            if (details is not null)
            {
                issue["details"] = details;
            }
            issues.Add(issue);
        }

        void AddRegistryFailureIssue(JsonObject check, string targetKind)
        {
            var package = (string?)check["package"] ?? "";
            var assetClass = (string?)check["asset_class"] ?? "";
            var status = (string?)check["asset_registry_status"] ?? "";
            var code = status switch
            {
                "asset_class_missing_fail_closed" => "uefn.asset_registry_asset_class_missing",
                "unknown_asset_class_fail_closed" => "uefn.asset_registry_asset_class_unknown",
                "package_path_not_indexed" => "uefn.asset_registry_package_missing",
                "class_metadata_not_indexed_near_package" => "uefn.asset_registry_class_metadata_missing",
                _ => "uefn.asset_registry_package_not_proven"
            };
            var message = status switch
            {
                "asset_class_missing_fail_closed" =>
                    $"UEFN Asset Registry cache verification cannot prove the {targetKind} because no asset class metadata was available: {package}",
                "unknown_asset_class_fail_closed" =>
                    $"UEFN Asset Registry cache verification cannot prove the {targetKind} because asset class '{assetClass}' has no known safe class mapping: {package}",
                "package_path_not_indexed" =>
                    $"UEFN's current-session Asset Registry cache does not contain the expected project package path for the {targetKind}: {package}",
                "class_metadata_not_indexed_near_package" =>
                    $"UEFN's current-session Asset Registry cache contains the package path but not the expected class metadata near that package entry: {package}",
                _ =>
                    $"UEFN's current-session Asset Registry cache did not prove the {targetKind}: {package}"
            };

            AddIssue(
                code,
                message,
                new JsonObject
                {
                    ["package"] = package,
                    ["asset_class"] = assetClass,
                    ["asset_registry_status"] = status,
                    ["scope"] = "asset_registry_index_visibility_not_full_package_load"
                });
        }

        if (runningProcessCount == 0)
        {
            AddIssue(
                "uefn.asset_registry_requires_running_editor",
                "UEFN Asset Registry cache verification requires the configured UEFN project to be open so cache output can be tied to a live editor session.");
        }
        if (!targetProjectLogged)
        {
            AddIssue(
                "uefn.asset_registry_project_identity_unverified",
                "The live UEFN log did not prove that the configured target project is loaded.");
        }
        if (!projectMountLogged)
        {
            AddIssue(
                "uefn.asset_registry_project_mount_not_logged",
                "The current UEFN log did not show the configured project Content directory mounted into the loaded UEFN session.");
        }
        if (!projectOpenSuccessLogged)
        {
            AddIssue(
                "uefn.asset_registry_project_open_not_logged",
                "The current UEFN log did not show a successful open of the configured .uefnproject.");
        }
        if (!cacheExists)
        {
            AddIssue(
                "uefn.asset_registry_cache_missing",
                "UEFN has not written a CachedAssetRegistry_*.bin file for this install.");
        }
        else if (!cacheGeneratedForCurrentSession)
        {
            AddIssue(
                "uefn.asset_registry_cache_stale_or_unverified",
                "The newest UEFN CachedAssetRegistry_*.bin file does not have a last-write timestamp tied to the current running UEFN session.");
        }
        if ((bool?)registryLogEvidence["asset_registry_cache_written"] != true)
        {
            AddIssue(
                "uefn.asset_registry_cache_write_not_logged",
                "The current UEFN log did not show an Asset Registry cache write for the running editor session.");
        }

        var packageFiles = request["package_files"] as JsonArray;
        if (packageFiles is { Count: > 0 })
        {
            foreach (var packageFile in packageFiles.OfType<JsonObject>())
            {
                var check = BuildUefnAssetRegistryCacheCheck(packageFile, cacheBytes, projectName);
                checks.Add(check);
                if ((bool?)check["passed"] != true)
                {
                    AddRegistryFailureIssue(check, "migrated package");
                }
            }
        }
        else
        {
            foreach (var asset in ((request["assets"] as JsonArray) ?? []).OfType<JsonValue>())
            {
                var packageFile = new JsonObject
                {
                    ["package"] = asset.GetValue<string>(),
                    ["asset_class"] = ""
                };
                var check = BuildUefnAssetRegistryCacheCheck(packageFile, cacheBytes, projectName);
                checks.Add(check);
                if ((bool?)check["passed"] != true)
                {
                    AddRegistryFailureIssue(check, "requested asset");
                }
            }
        }

        var report = new JsonObject
        {
            ["schemaVersion"] = "1.0.0",
            ["tool"] = "CodexUefnTools.Cli",
            ["runtime"] = "uefn_generated_asset_registry_cache",
            ["request_path"] = requestPath,
            ["packet_path"] = (string?)request["packet_path"],
            ["packet_paths"] = requestPacketPaths is null ? new JsonArray() : CloneJsonArray(requestPacketPaths),
            ["packet_count"] = requestPacketCount,
            ["packet_selection"] = request["packet_selection"]?.DeepClone(),
            ["uefn_project"] = projectPath,
            ["status"] = issues.Count == 0 ? "passed" : "failed",
            ["unknown_is_pass"] = false,
            ["project_context"] = new JsonObject
            {
                ["identity_verified"] = targetProjectLogged,
                ["project_mount_logged"] = projectMountLogged,
                ["project_open_success_logged"] = projectOpenSuccessLogged,
                ["verse_asset_reflection_logged"] = (bool?)projectSessionLogEvidence["verse_asset_reflection_logged"] == true,
                ["verse_assets_generated_types_logged"] = (bool?)projectSessionLogEvidence["verse_assets_generated_types_logged"] == true,
                ["native_fort_validator_load_registered"] = (bool?)projectSessionLogEvidence["native_fort_validator_load_registered"] == true,
                ["running_uefn_process_count"] = runningProcessCount,
                ["latest_running_process_start_utc"] = latestProcessStartUtc?.ToString("O") ?? "",
                ["asset_registry_cache_generated_for_current_session"] = cacheGeneratedForCurrentSession
            },
            ["bridge"] = new JsonObject
            {
                ["mode"] = "uefn_generated_asset_registry_cache",
                ["selection"] = (string?)request["verification_bridge"]?["selection"] ?? "",
                ["host_runtime_diagnostics"] = diagnostics.DeepClone()
            },
            ["uefn_asset_registry_cache"] = new JsonObject
            {
                ["status"] = issues.Count == 0 ? "passed" : "failed",
                ["scope"] = "UEFN-generated current-session Asset Registry cache visibility, with current-session project mount/open evidence. It proves UEFN opened the configured project, mounted the Content root, wrote a current Asset Registry cache, and scanned/indexed package paths for the configured project. Class evidence comes from nearby cache metadata when available, or from the hash-backed target UEFN Content .uasset only after the cache proves the package path. Verse reflection/type-generation and native validator registration are recorded as supporting session evidence. This is not full Python load_asset behavior or UEFN publish validation.",
                ["project_name"] = projectName,
                ["selected_cache_path"] = selectedCache?.FullName ?? "",
                ["selected_cache_exists"] = cacheExists,
                ["selected_cache_size_bytes"] = selectedCache?.Length ?? 0,
                ["selected_cache_last_write_utc"] = cacheLastWriteUtc?.ToString("O") ?? "",
                ["cache_generated_for_current_session"] = cacheGeneratedForCurrentSession,
                ["candidate_cache_files"] = new JsonArray(cacheFiles.Select(file => new JsonObject
                {
                    ["path"] = file.FullName,
                    ["last_write_utc"] = file.LastWriteTimeUtc.ToString("O"),
                    ["size_bytes"] = file.Length
                }).ToArray()),
                ["editor_log_evidence"] = registryLogEvidence,
                ["project_session_log_evidence"] = projectSessionLogEvidence,
                ["packet_count"] = requestPacketCount,
                ["checked_package_count"] = checks.Count,
                ["passed_package_count"] = checks.OfType<JsonObject>().Count(check => (bool?)check["passed"] == true),
                ["failed_package_count"] = checks.OfType<JsonObject>().Count(check => (bool?)check["passed"] != true)
            },
            ["asset_registry_cache_checks"] = checks,
            ["reflection_checks"] = new JsonArray(),
            ["asset_checks"] = new JsonArray(),
            ["package_asset_checks"] = checks.DeepClone(),
            ["file_checks"] = new JsonArray(),
            ["issues"] = issues
        };
        SaveJson(reportPath, report);
        return issues.Count == 0 ? 0 : 1;
    }

    private static List<FileInfo> ResolveUefnAssetRegistryCacheFiles()
    {
        var intermediate = Path.Combine(
            Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),
            "UnrealEditorFortnite",
            "Intermediate");
        if (!Directory.Exists(intermediate))
        {
            return [];
        }

        return Directory.EnumerateFiles(intermediate, "CachedAssetRegistry_*.bin")
            .Select(path => new FileInfo(path))
            .Where(file => file.Exists)
            .OrderByDescending(file => file.LastWriteTimeUtc)
            .ThenBy(file => file.FullName, StringComparer.OrdinalIgnoreCase)
            .ToList();
    }

    private static JsonObject BuildUefnAssetRegistryCacheLogEvidence(DateTime? sessionStartUtc)
    {
        var logPath = ResolveUefnEditorLogPath();
        var result = new JsonObject
        {
            ["log_path"] = logPath,
            ["exists"] = !string.IsNullOrWhiteSpace(logPath) && File.Exists(logPath),
            ["session_start_utc"] = sessionStartUtc?.ToString("O"),
            ["session_filter"] = sessionStartUtc.HasValue
                ? "lines at or after latest running UEFN process start minus 60 seconds"
                : "all available log lines",
            ["line_count_scanned"] = 0,
            ["line_count_in_scope"] = 0,
            ["asset_registry_cache_written"] = false,
            ["asset_registry_gather_logged"] = false,
            ["asset_registry_on_files_loaded_logged"] = false,
            ["uncontrolled_asset_discovery_logged"] = false,
            ["matches"] = new JsonArray()
        };
        if (string.IsNullOrWhiteSpace(logPath) || !File.Exists(logPath))
        {
            return result;
        }

        var matches = (JsonArray)result["matches"]!;
        var cutoffUtc = sessionStartUtc?.AddSeconds(-60);
        var scanned = 0;
        var inScope = 0;

        void SetFlag(string name)
        {
            result[name] = true;
        }

        void AddMatch(string label, int lineNumber, string line)
        {
            if (matches.Count >= 30)
            {
                return;
            }
            matches.Add(new JsonObject
            {
                ["label"] = label,
                ["line_number"] = lineNumber,
                ["text"] = Truncate(line.Trim(), 700)
            });
        }

        try
        {
            using var stream = new FileStream(logPath, FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete);
            using var reader = new StreamReader(stream, Encoding.UTF8, detectEncodingFromByteOrderMarks: true);
            string? line;
            while ((line = reader.ReadLine()) is not null)
            {
                scanned++;
                var timestampUtc = TryParseUnrealLogTimestampUtc(line);
                if (cutoffUtc.HasValue && timestampUtc.HasValue && timestampUtc.Value < cutoffUtc.Value)
                {
                    continue;
                }

                inScope++;
                var text = NormalizeEvidenceText(line);
                if (text.Contains("logassetregistry:", StringComparison.Ordinal)
                    && text.Contains("asset registry cache written", StringComparison.Ordinal))
                {
                    SetFlag("asset_registry_cache_written");
                    AddMatch("asset_registry_cache_written", scanned, line);
                }
                if (text.Contains("assetregistrygather", StringComparison.Ordinal))
                {
                    SetFlag("asset_registry_gather_logged");
                    AddMatch("asset_registry_gather_logged", scanned, line);
                }
                if (text.Contains("starting onfilesloaded.broadcast", StringComparison.Ordinal))
                {
                    SetFlag("asset_registry_on_files_loaded_logged");
                    AddMatch("asset_registry_on_files_loaded_logged", scanned, line);
                }
                if (text.Contains("uncontrolled asset discovery", StringComparison.Ordinal))
                {
                    SetFlag("uncontrolled_asset_discovery_logged");
                    AddMatch("uncontrolled_asset_discovery_logged", scanned, line);
                }
            }
        }
        catch (Exception ex)
        {
            result["read_error"] = ex.Message;
        }

        result["line_count_scanned"] = scanned;
        result["line_count_in_scope"] = inScope;
        return result;
    }

    private static JsonObject BuildUefnProjectSessionLogEvidence(JsonObject config, DateTime? sessionStartUtc)
    {
        var logPath = ResolveUefnEditorLogPath();
        var projectPath = (string?)config["uefnProject"] ?? "";
        var contentPath = (string?)config["uefnContentPath"] ?? "";
        var projectName = Path.GetFileNameWithoutExtension(projectPath);
        var normalizedProjectPath = NormalizeEvidenceText(projectPath);
        var normalizedContentPath = NormalizeEvidenceText(contentPath);
        var normalizedProjectName = NormalizeEvidenceText(projectName);
        var normalizedProjectMount = string.IsNullOrWhiteSpace(normalizedProjectName)
            ? ""
            : $"mounted to '/{normalizedProjectName}/'";
        var nativeValidatorNames = new JsonArray();
        var nativeValidatorNameSet = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        var result = new JsonObject
        {
            ["log_path"] = logPath,
            ["exists"] = !string.IsNullOrWhiteSpace(logPath) && File.Exists(logPath),
            ["purpose"] = "current-session UEFN project-open, project-mount, Verse reflection/type-generation, and native-validator registration evidence without claiming full package load",
            ["session_start_utc"] = sessionStartUtc?.ToString("O"),
            ["session_filter"] = sessionStartUtc.HasValue
                ? "lines at or after latest running UEFN process start minus 60 seconds"
                : "all available log lines",
            ["project_name"] = projectName,
            ["project_mount_logged"] = false,
            ["project_open_success_logged"] = false,
            ["verse_asset_reflection_logged"] = false,
            ["verse_assets_type_generation_logged"] = false,
            ["verse_assets_generated_types_logged"] = false,
            ["valkyrie_validation_prepare_logged"] = false,
            ["valkyrie_validation_cancelled_no_entitlements_logged"] = false,
            ["native_validator_registration_logged"] = false,
            ["native_fort_validator_load_registered"] = false,
            ["native_fort_validator_static_meshes_registered"] = false,
            ["native_fort_validator_skeletal_meshes_registered"] = false,
            ["native_fort_validator_niagara_registered"] = false,
            ["native_fort_validator_sounds_registered"] = false,
            ["native_fort_validator_widget_blueprints_registered"] = false,
            ["native_validator_registration_count"] = 0,
            ["native_validator_names"] = nativeValidatorNames,
            ["line_count_scanned"] = 0,
            ["line_count_in_scope"] = 0,
            ["matches"] = new JsonArray()
        };
        if (string.IsNullOrWhiteSpace(logPath) || !File.Exists(logPath))
        {
            return result;
        }

        var matches = (JsonArray)result["matches"]!;
        var cutoffUtc = sessionStartUtc?.AddSeconds(-60);
        var scanned = 0;
        var inScope = 0;
        var nativeValidatorNeedles = new (string Field, string Name)[]
        {
            ("native_fort_validator_load_registered", "FortValidator_Load"),
            ("native_fort_validator_static_meshes_registered", "FortValidator_StaticMeshes"),
            ("native_fort_validator_skeletal_meshes_registered", "FortValidator_SkeletalMeshes"),
            ("native_fort_validator_niagara_registered", "FortValidator_Niagara"),
            ("native_fort_validator_sounds_registered", "FortValidator_Sounds"),
            ("native_fort_validator_widget_blueprints_registered", "FortValidator_WidgetBlueprints")
        };

        void SetFlag(string name)
        {
            result[name] = true;
        }

        void AddMatch(string label, int lineNumber, string line)
        {
            if (matches.Count >= 60)
            {
                return;
            }

            matches.Add(new JsonObject
            {
                ["label"] = label,
                ["line_number"] = lineNumber,
                ["text"] = Truncate(line.Trim(), 700)
            });
        }

        bool MentionsConfiguredProject(string text)
            => (!string.IsNullOrWhiteSpace(normalizedProjectPath) && text.Contains(normalizedProjectPath, StringComparison.Ordinal))
               || (!string.IsNullOrWhiteSpace(normalizedContentPath) && text.Contains(normalizedContentPath, StringComparison.Ordinal))
               || (!string.IsNullOrWhiteSpace(normalizedProjectName) && text.Contains(normalizedProjectName, StringComparison.Ordinal));

        void AddNativeValidator(string name)
        {
            if (nativeValidatorNameSet.Add(name))
            {
                nativeValidatorNames.Add(name);
                result["native_validator_registration_count"] = nativeValidatorNameSet.Count;
            }
        }

        try
        {
            using var stream = new FileStream(logPath, FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete);
            using var reader = new StreamReader(stream, Encoding.UTF8, detectEncodingFromByteOrderMarks: true);
            string? line;
            while ((line = reader.ReadLine()) is not null)
            {
                scanned++;
                var timestampUtc = TryParseUnrealLogTimestampUtc(line);
                if (cutoffUtc.HasValue && timestampUtc.HasValue && timestampUtc.Value < cutoffUtc.Value)
                {
                    continue;
                }

                inScope++;
                var text = NormalizeEvidenceText(line);
                if (text.Contains("mount point added", StringComparison.Ordinal)
                    && !string.IsNullOrWhiteSpace(normalizedProjectMount)
                    && text.Contains(normalizedProjectMount, StringComparison.Ordinal))
                {
                    SetFlag("project_mount_logged");
                    AddMatch("project_mount_logged", scanned, line);
                }
                if (text.Contains("successfully opened project", StringComparison.Ordinal)
                    && MentionsConfiguredProject(text))
                {
                    SetFlag("project_open_success_logged");
                    AddMatch("project_open_success_logged", scanned, line);
                }
                if (text.Contains("asset reflection is loading", StringComparison.Ordinal)
                    && !string.IsNullOrWhiteSpace(normalizedProjectName)
                    && text.Contains($"package: {normalizedProjectName}", StringComparison.Ordinal))
                {
                    SetFlag("verse_asset_reflection_logged");
                    AddMatch("verse_asset_reflection_logged", scanned, line);
                }
                if (text.Contains("generating ue types for verse package", StringComparison.Ordinal)
                    && !string.IsNullOrWhiteSpace(normalizedProjectName)
                    && text.Contains($"{normalizedProjectName}/assets", StringComparison.Ordinal))
                {
                    SetFlag("verse_assets_type_generation_logged");
                    AddMatch("verse_assets_type_generation_logged", scanned, line);
                }
                if (text.Contains("setgeneratedtypes(", StringComparison.Ordinal)
                    && !string.IsNullOrWhiteSpace(normalizedProjectName)
                    && text.Contains($"{normalizedProjectName}/assets", StringComparison.Ordinal))
                {
                    SetFlag("verse_assets_generated_types_logged");
                    AddMatch("verse_assets_generated_types_logged", scanned, line);
                }
                if (text.Contains("fvalidationrequest::prepare()", StringComparison.Ordinal))
                {
                    SetFlag("valkyrie_validation_prepare_logged");
                    AddMatch("valkyrie_validation_prepare_logged", scanned, line);
                }
                if (text.Contains("no entitlements to validate", StringComparison.Ordinal))
                {
                    SetFlag("valkyrie_validation_cancelled_no_entitlements_logged");
                    AddMatch("valkyrie_validation_cancelled_no_entitlements_logged", scanned, line);
                }
                if (text.Contains("adding native validator", StringComparison.Ordinal))
                {
                    SetFlag("native_validator_registration_logged");
                    foreach (var (field, name) in nativeValidatorNeedles)
                    {
                        if (text.Contains(name.ToLowerInvariant(), StringComparison.Ordinal))
                        {
                            SetFlag(field);
                            AddNativeValidator(name);
                            AddMatch(field, scanned, line);
                        }
                    }
                }
            }
        }
        catch (Exception ex)
        {
            result["read_error"] = ex.Message;
        }

        result["line_count_scanned"] = scanned;
        result["line_count_in_scope"] = inScope;
        result["project_open_mount_evidence_passed"] =
            (bool?)result["project_mount_logged"] == true
            && (bool?)result["project_open_success_logged"] == true;
        result["supporting_session_evidence_present"] =
            (bool?)result["verse_asset_reflection_logged"] == true
            || (bool?)result["verse_assets_generated_types_logged"] == true
            || (bool?)result["native_fort_validator_load_registered"] == true;
        result["scope"] = "Project open/mount evidence is required by the Asset Registry verifier. Verse reflection/type-generation and native validator registration are supporting UEFN session signals only; they are not package-load or publish proof.";
        return result;
    }

    private static JsonObject BuildUefnAssetRegistryCacheCheck(JsonObject packageFile, byte[] cacheBytes, string projectName)
    {
        var package = (string?)packageFile["package"] ?? "";
        var assetClass = (string?)packageFile["asset_class"] ?? "";
        var assetName = PackageLeaf(package);
        var packagePathCandidates = BuildUefnAssetRegistryPackagePathCandidates(package, projectName, packageFile);
        var classNeedles = UefnAssetRegistryClassNeedles(assetClass);
        const int classSearchWindowBytes = 16384;
        var match = FindUefnAssetRegistryCacheMatch(cacheBytes, packagePathCandidates, classNeedles, classSearchWindowBytes);
        var targetPackageClassEvidence = BuildUefnTargetPackageFileClassEvidence(packageFile, classNeedles);
        var targetPackageClassMatched = match.PackagePathMatched
            && !match.ClassNearPackageMatched
            && (bool?)targetPackageClassEvidence["passed"] == true;

        var status = string.IsNullOrWhiteSpace(assetClass)
            ? "asset_class_missing_fail_closed"
            : classNeedles.Count == 0
                ? "unknown_asset_class_fail_closed"
                : !match.PackagePathMatched
                    ? "package_path_not_indexed"
                    : match.ClassNearPackageMatched
                        ? "indexed_package_path_and_class_metadata"
                    : targetPackageClassMatched
                        ? "indexed_package_path_and_target_file_class_metadata"
                    : !match.ClassNearPackageMatched
                        ? "class_metadata_not_indexed_near_package"
                    : "indexed_package_path_and_class_metadata";
        var passed = string.Equals(status, "indexed_package_path_and_class_metadata", StringComparison.Ordinal)
            || string.Equals(status, "indexed_package_path_and_target_file_class_metadata", StringComparison.Ordinal);

        return new JsonObject
        {
            ["checked_by"] = "uefn_generated_asset_registry_cache",
            ["package"] = package,
            ["asset_name"] = assetName,
            ["asset_class"] = assetClass,
            ["asset_class_source"] = (string?)packageFile["asset_class_source"] ?? "",
            ["asset_registry_status"] = status,
            ["package_path_candidates"] = new JsonArray(packagePathCandidates.Select(value => JsonValue.Create(value)).ToArray()),
            ["expected_class_needles"] = new JsonArray(classNeedles.Select(value => JsonValue.Create(value)).ToArray()),
            ["package_path_indexed"] = match.PackagePathMatched,
            ["matched_package_candidate"] = match.MatchedPackageCandidate,
            ["matched_package_offset"] = match.MatchedPackageIndex,
            ["package_path_occurrence_count"] = match.PackagePathOccurrenceCount,
            ["class_metadata_indexed_near_package"] = match.ClassNearPackageMatched,
            ["matched_class_needle"] = match.MatchedClassNeedle,
            ["matched_class_offset"] = match.MatchedClassIndex,
            ["matched_class_distance_bytes"] = match.MatchedClassDistanceBytes,
            ["class_metadata_source"] = match.ClassNearPackageMatched
                ? "uefn_asset_registry_cache_near_package"
                : targetPackageClassMatched
                    ? "hash_backed_uefn_content_package_file"
                    : "",
            ["target_package_class_evidence"] = targetPackageClassEvidence,
            ["class_search_window_bytes"] = classSearchWindowBytes,
            ["asset_class_available"] = !string.IsNullOrWhiteSpace(assetClass),
            ["asset_class_mapping_known"] = classNeedles.Count > 0,
            ["full_package_load_verification_required"] = true,
            ["scope"] = "asset_registry_index_visibility_not_full_package_load",
            ["passed"] = passed
        };
    }

    private readonly record struct UefnAssetRegistryCacheMatch(
        bool PackagePathMatched,
        string MatchedPackageCandidate,
        int MatchedPackageIndex,
        int PackagePathOccurrenceCount,
        bool ClassNearPackageMatched,
        string MatchedClassNeedle,
        int MatchedClassIndex,
        int MatchedClassDistanceBytes);

    private static UefnAssetRegistryCacheMatch FindUefnAssetRegistryCacheMatch(
        byte[] cacheBytes,
        IReadOnlyList<string> packagePathCandidates,
        IReadOnlyList<string> classNeedles,
        int classSearchWindowBytes)
    {
        var firstMatchedCandidate = "";
        var firstMatchedPackageIndex = -1;
        var occurrenceCount = 0;
        var bestClassDistance = int.MaxValue;
        var bestMatchedCandidate = "";
        var bestMatchedPackageIndex = -1;
        var bestMatchedClassNeedle = "";
        var bestMatchedClassIndex = -1;

        foreach (var candidate in packagePathCandidates)
        {
            foreach (var packageIndex in FindUtf8NeedleIndexes(cacheBytes, candidate, 128))
            {
                occurrenceCount++;
                if (firstMatchedPackageIndex < 0)
                {
                    firstMatchedCandidate = candidate;
                    firstMatchedPackageIndex = packageIndex;
                }

                if (classNeedles.Count == 0)
                {
                    continue;
                }

                if (!TryFindUtf8NeedleNearIndex(
                    cacheBytes,
                    classNeedles,
                    packageIndex,
                    classSearchWindowBytes,
                    out var matchedClassNeedle,
                    out var matchedClassIndex))
                {
                    continue;
                }

                var distance = Math.Abs(matchedClassIndex - packageIndex);
                if (distance >= bestClassDistance)
                {
                    continue;
                }

                bestClassDistance = distance;
                bestMatchedCandidate = candidate;
                bestMatchedPackageIndex = packageIndex;
                bestMatchedClassNeedle = matchedClassNeedle;
                bestMatchedClassIndex = matchedClassIndex;
            }
        }

        if (bestMatchedPackageIndex >= 0)
        {
            return new UefnAssetRegistryCacheMatch(
                true,
                bestMatchedCandidate,
                bestMatchedPackageIndex,
                occurrenceCount,
                true,
                bestMatchedClassNeedle,
                bestMatchedClassIndex,
                bestClassDistance);
        }

        return new UefnAssetRegistryCacheMatch(
            firstMatchedPackageIndex >= 0,
            firstMatchedCandidate,
            firstMatchedPackageIndex,
            occurrenceCount,
            false,
            "",
            -1,
            -1);
    }

    private static JsonObject BuildUefnTargetPackageFileClassEvidence(JsonObject packageFile, IReadOnlyList<string> classNeedles)
    {
        var destinationFile = (string?)packageFile["destination_file"] ?? "";
        var expectedHash = ((string?)packageFile["expected_destination_sha256"] ?? "").Trim();
        var destinationInsideUefnContent = (bool?)packageFile["destination_inside_uefn_content"] == true;
        var exists = !string.IsNullOrWhiteSpace(destinationFile) && File.Exists(destinationFile);
        var actualHash = exists ? Sha256File(destinationFile) : "";
        var hashMatches = !string.IsNullOrWhiteSpace(expectedHash)
            && !string.IsNullOrWhiteSpace(actualHash)
            && string.Equals(expectedHash, actualHash, StringComparison.OrdinalIgnoreCase);
        var classMatched = false;
        var matchedNeedle = "";
        var matchedOffset = -1;
        var readError = "";

        if (exists && classNeedles.Count > 0)
        {
            try
            {
                var bytes = File.ReadAllBytes(destinationFile);
                classMatched = TryFindUtf8Needle(bytes, classNeedles, out matchedNeedle, out matchedOffset);
            }
            catch (Exception ex)
            {
                readError = ex.Message;
            }
        }

        var status = string.IsNullOrWhiteSpace(destinationFile)
            ? "destination_file_missing_from_request"
            : !destinationInsideUefnContent
                ? "destination_not_inside_uefn_content"
                : !exists
                    ? "destination_file_missing"
                    : string.IsNullOrWhiteSpace(expectedHash)
                        ? "expected_hash_missing_fail_closed"
                        : !hashMatches
                            ? "destination_hash_mismatch"
                            : classNeedles.Count == 0
                                ? "class_needles_missing_fail_closed"
                                : !classMatched
                                    ? "class_metadata_not_found_in_destination_package"
                                    : "hash_backed_destination_package_class_metadata";

        return new JsonObject
        {
            ["checked_by"] = "hash_backed_uefn_content_package_file",
            ["status"] = status,
            ["passed"] = string.Equals(status, "hash_backed_destination_package_class_metadata", StringComparison.Ordinal),
            ["scope"] = "Confirms the approved exported package file exists under the configured UEFN Content directory, still matches the expected post-export hash, and contains expected class metadata strings. This is not UEFN load_asset or publish validation.",
            ["destination_file"] = destinationFile,
            ["destination_inside_uefn_content"] = destinationInsideUefnContent,
            ["destination_exists"] = exists,
            ["expected_destination_sha256"] = expectedHash,
            ["destination_sha256"] = actualHash,
            ["destination_hash_matches_expected"] = hashMatches,
            ["expected_class_needles"] = new JsonArray(classNeedles.Select(value => JsonValue.Create(value)).ToArray()),
            ["class_metadata_found_in_package_file"] = classMatched,
            ["matched_class_needle"] = matchedNeedle,
            ["matched_class_offset"] = matchedOffset,
            ["read_error"] = readError
        };
    }

    private static List<string> BuildUefnAssetRegistryPackagePathCandidates(string package, string projectName, JsonObject packageFile)
    {
        var candidates = new List<string>();
        void AddCandidate(string? value)
        {
            var candidate = (value ?? "").Replace('\\', '/').Trim().Trim('"');
            if (string.IsNullOrWhiteSpace(candidate))
            {
                return;
            }
            if (!candidates.Contains(candidate, StringComparer.Ordinal))
            {
                candidates.Add(candidate);
            }
        }

        var projectPackage = NormalizePackageForUefnProjectMount(package, projectName);
        var assetName = PackageLeaf(package);
        AddCandidate(projectPackage);
        AddCandidate(projectPackage.TrimStart('/'));
        if (!string.IsNullOrWhiteSpace(projectPackage) && !string.IsNullOrWhiteSpace(assetName))
        {
            AddCandidate($"{projectPackage}.{assetName}");
            AddCandidate($"{projectPackage.TrimStart('/')}.{assetName}");
        }
        AddCandidate(package);
        AddCandidate(package.TrimStart('/'));
        AddCandidate((string?)packageFile["asset_object_path"]);

        return candidates
            .Where(candidate => !string.IsNullOrWhiteSpace(candidate))
            .Distinct(StringComparer.Ordinal)
            .OrderByDescending(candidate => candidate.Length)
            .ToList();
    }

    private static List<string> UefnAssetRegistryClassNeedles(string assetClass)
    {
        if (string.IsNullOrWhiteSpace(assetClass))
        {
            return [];
        }

        return assetClass.Trim().ToLowerInvariant() switch
        {
            "staticmesh" => ["/Script/Engine.StaticMesh", "StaticMesh"],
            "skeletalmesh" => ["/Script/Engine.SkeletalMesh", "SkeletalMesh"],
            "skeleton" => ["/Script/Engine.Skeleton", "Skeleton"],
            "physicsasset" => ["/Script/Engine.PhysicsAsset", "PhysicsAsset"],
            "animsequence" or "animationsequence" => ["/Script/Engine.AnimSequence", "AnimSequence"],
            "material" => ["/Script/Engine.Material", "Material"],
            "materialinstance" or "materialinstanceconstant" => ["/Script/Engine.MaterialInstanceConstant", "/Script/Engine.MaterialInstance", "MaterialInstanceConstant", "MaterialInstance"],
            "materialfunction" or "materialfunctioninterface" or "materialfunctionmateriallayer" or "materialfunctionmateriallayerblend" => ["/Script/Engine.MaterialFunction", "MaterialFunction"],
            "texture2d" => ["/Script/Engine.Texture2D", "Texture2D"],
            "soundwave" => ["/Script/Engine.SoundWave", "SoundWave"],
            "soundattenuation" => ["/Script/Engine.SoundAttenuation", "SoundAttenuation"],
            "soundconcurrency" => ["/Script/Engine.SoundConcurrency", "SoundConcurrency"],
            "niagarasystem" => ["/Script/Niagara.NiagaraSystem", "NiagaraSystem"],
            "widgetblueprint" or "widgetblueprintgeneratedclass" => ["/Script/UMGEditor.WidgetBlueprint", "WidgetBlueprintGeneratedClass", "WidgetBlueprint"],
            "controlrig" or "controlrigblueprint" or "controlrigblueprintgeneratedclass" or "controlrigblueprintskelclass" => ["/Script/ControlRigDeveloper.ControlRigBlueprint", "ControlRigBlueprintGeneratedClass", "ControlRigBlueprint"],
            _ => []
        };
    }

    private static bool TryFindUtf8Needle(byte[] haystack, IReadOnlyList<string> needles, out string matchedNeedle, out int matchedIndex)
    {
        matchedNeedle = "";
        matchedIndex = -1;
        foreach (var needle in needles)
        {
            var index = FindUtf8NeedleIndex(haystack, needle);
            if (index < 0)
            {
                continue;
            }

            matchedNeedle = needle;
            matchedIndex = index;
            return true;
        }
        return false;
    }

    private static bool TryFindUtf8NeedleNearIndex(byte[] haystack, IReadOnlyList<string> needles, int anchorIndex, int windowBytes, out string matchedNeedle)
    {
        var found = TryFindUtf8NeedleNearIndex(haystack, needles, anchorIndex, windowBytes, out matchedNeedle, out _);
        return found;
    }

    private static bool TryFindUtf8NeedleNearIndex(byte[] haystack, IReadOnlyList<string> needles, int anchorIndex, int windowBytes, out string matchedNeedle, out int matchedIndex)
    {
        matchedNeedle = "";
        matchedIndex = -1;
        if (anchorIndex < 0 || haystack.Length == 0)
        {
            return false;
        }

        var start = Math.Max(0, anchorIndex - windowBytes);
        var end = Math.Min(haystack.Length, anchorIndex + windowBytes);
        var window = haystack.AsSpan(start, end - start);
        foreach (var needle in needles)
        {
            if (string.IsNullOrWhiteSpace(needle))
            {
                continue;
            }

            var bytes = Encoding.UTF8.GetBytes(needle);
            var relativeIndex = window.IndexOf(bytes);
            if (relativeIndex < 0)
            {
                continue;
            }

            matchedNeedle = needle;
            matchedIndex = start + relativeIndex;
            return true;
        }
        return false;
    }

    private static List<int> FindUtf8NeedleIndexes(byte[] haystack, string needle, int maxOccurrences)
    {
        if (haystack.Length == 0 || string.IsNullOrWhiteSpace(needle) || maxOccurrences <= 0)
        {
            return [];
        }

        var result = new List<int>();
        var bytes = Encoding.UTF8.GetBytes(needle);
        var searchStart = 0;
        while (searchStart < haystack.Length && result.Count < maxOccurrences)
        {
            var relativeIndex = haystack.AsSpan(searchStart).IndexOf(bytes);
            if (relativeIndex < 0)
            {
                break;
            }

            var index = searchStart + relativeIndex;
            result.Add(index);
            searchStart = index + 1;
        }
        return result;
    }

    private static int FindUtf8NeedleIndex(byte[] haystack, string needle)
    {
        if (haystack.Length == 0 || string.IsNullOrWhiteSpace(needle))
        {
            return -1;
        }

        var bytes = Encoding.UTF8.GetBytes(needle);
        return haystack.AsSpan().IndexOf(bytes);
    }

    private static string ResolveUefnVerseAssetReflectionDigestPath(string projectName)
    {
        return Path.Combine(
            Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),
            "UnrealEditorFortnite",
            "Saved",
            "VerseProject",
            projectName,
            $"{projectName}-Assets",
            "Assets.digest.verse");
    }

    private static string ResolveUefnVerseAssetReflectionSnapshotPath(string projectName)
    {
        return Path.Combine(
            Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),
            "UnrealEditorFortnite",
            "Saved",
            "VerseSnapshot",
            projectName,
            $"{projectName}-Assets",
            $"{projectName}.assets.verse");
    }

    private static DateTimeOffset? LatestRunningUefnProcessStartUtc(JsonObject diagnostics)
    {
        DateTimeOffset? latest = null;
        foreach (var process in ((diagnostics["running_uefn_processes"] as JsonArray) ?? []).OfType<JsonObject>())
        {
            var parsed = TryParseDateTimeOffset((string?)process["start_time_utc"]);
            if (parsed.HasValue && (!latest.HasValue || parsed.Value > latest.Value))
            {
                latest = parsed.Value;
            }
        }
        return latest;
    }

    private static JsonObject BuildUefnVerseAssetReflectionCheck(JsonObject packageFile, string digestText, string snapshotText, string projectName)
    {
        var package = (string?)packageFile["package"] ?? "";
        var assetClass = (string?)packageFile["asset_class"] ?? "";
        var assetClassSource = (string?)packageFile["asset_class_source"] ?? "";
        var assetClassOriginallyProvided = !string.IsNullOrWhiteSpace(assetClass);
        var assetName = PackageLeaf(package);
        var modulePath = BuildUefnVerseReflectionModulePath(package, projectName);
        var moduleIndex = string.IsNullOrWhiteSpace(modulePath)
            ? -1
            : digestText.IndexOf(modulePath, StringComparison.Ordinal);
        var moduleMatched = moduleIndex >= 0;
        var searchText = moduleMatched
            ? digestText.Substring(moduleIndex, Math.Min(5000, digestText.Length - moduleIndex))
            : digestText;
        var symbolCandidates = new[]
        {
            $"{assetName}_asset<public>",
            $"{assetName}<public>",
            $"{assetName}_asset<",
            $"{assetName}<"
        };
        var digestSnippets = FindUefnVerseReflectionSnippets(searchText, symbolCandidates);
        var nameMatched = digestSnippets.Count > 0;

        var snapshotObjectPathCandidates = BuildUefnVerseSnapshotObjectPathCandidates(package, projectName, assetClass);
        var snapshotSnippets = FindUefnVerseReflectionSnippets(snapshotText, snapshotObjectPathCandidates);
        var snapshotPathMatched = snapshotSnippets.Count > 0;

        if (string.IsNullOrWhiteSpace(assetClass))
        {
            var inferredClass = InferUefnVerseReflectedAssetClass(snapshotSnippets);
            if (!string.IsNullOrWhiteSpace(inferredClass))
            {
                assetClass = inferredClass;
                assetClassSource = "uefn_reflection_snapshot_type";
            }
        }

        var typeSupport = UefnVerseReflectionTypeSupport(assetClass);
        var expectedTypeNeedles = typeSupport.ExpectedTypeNeedles;
        var snapshotTypeNeedles = UefnVerseReflectionSnapshotTypeNeedles(assetClass);
        var digestTypeMatched = typeSupport.CanProveReflection
            && expectedTypeNeedles.Count > 0
            && digestSnippets.OfType<JsonObject>().Any(snippet =>
            {
                var text = (string?)snippet["text"] ?? "";
                return expectedTypeNeedles.Any(needle => text.Contains(needle, StringComparison.Ordinal));
            });
        var digestPassed = moduleMatched && nameMatched && typeSupport.MappingKnown && typeSupport.CanProveReflection && digestTypeMatched;
        var snapshotTypeMatched = typeSupport.CanProveReflection
            && snapshotTypeNeedles.Count > 0
            && snapshotSnippets.OfType<JsonObject>().Any(snippet =>
            {
                var text = (string?)snippet["text"] ?? "";
                return snapshotTypeNeedles.Any(needle => text.Contains(needle, StringComparison.Ordinal));
            });
        var snapshotPassed = snapshotPathMatched && typeSupport.MappingKnown && typeSupport.CanProveReflection && snapshotTypeMatched;
        var evidenceSnippets = new JsonArray();
        foreach (var snippet in digestSnippets.OfType<JsonObject>())
        {
            evidenceSnippets.Add(snippet.DeepClone());
        }
        foreach (var snippet in snapshotSnippets.OfType<JsonObject>())
        {
            evidenceSnippets.Add(snippet.DeepClone());
        }

        return new JsonObject
        {
            ["checked_by"] = "uefn_generated_verse_asset_reflection",
            ["package"] = package,
            ["asset_name"] = assetName,
            ["asset_class"] = assetClass,
            ["asset_class_source"] = assetClassSource,
            ["module_path"] = modulePath,
            ["module_path_found"] = moduleMatched || snapshotPathMatched,
            ["digest_module_path_found"] = moduleMatched,
            ["symbol_candidates"] = new JsonArray(symbolCandidates.Select(value => JsonValue.Create(value)).ToArray()),
            ["expected_verse_type_needles"] = new JsonArray(expectedTypeNeedles.Select(value => JsonValue.Create(value)).ToArray()),
            ["snapshot_object_path_candidates"] = new JsonArray(snapshotObjectPathCandidates.Select(value => JsonValue.Create(value)).ToArray()),
            ["snapshot_expected_type_needles"] = new JsonArray(snapshotTypeNeedles.Select(value => JsonValue.Create(value)).ToArray()),
            ["asset_class_provided"] = assetClassOriginallyProvided,
            ["asset_class_available"] = !string.IsNullOrWhiteSpace(assetClass),
            ["asset_class_inferred_from_uefn_reflection"] = string.Equals(assetClassSource, "uefn_reflection_snapshot_type", StringComparison.Ordinal),
            ["type_mapping_known"] = typeSupport.MappingKnown,
            ["type_mapping_can_prove_reflection"] = typeSupport.CanProveReflection,
            ["type_mapping_status"] = typeSupport.Status,
            ["reflection_limit"] = UefnReflectionLimit(typeSupport.Status, digestPassed || snapshotPassed, moduleMatched, snapshotPathMatched, digestTypeMatched || snapshotTypeMatched),
            ["full_package_load_verification_required"] = !(digestPassed || snapshotPassed),
            ["name_reflected"] = nameMatched || snapshotPathMatched,
            ["digest_name_reflected"] = nameMatched,
            ["snapshot_object_path_reflected"] = snapshotPathMatched,
            ["type_reflected"] = digestTypeMatched || snapshotTypeMatched,
            ["digest_type_reflected"] = digestTypeMatched,
            ["snapshot_type_reflected"] = snapshotTypeMatched,
            ["digest_passed"] = digestPassed,
            ["snapshot_passed"] = snapshotPassed,
            ["evidence_source"] = digestPassed ? "digest" : snapshotPassed ? "snapshot" : "none",
            ["passed"] = digestPassed || snapshotPassed,
            ["digest_evidence_snippets"] = digestSnippets,
            ["snapshot_evidence_snippets"] = snapshotSnippets,
            ["evidence_snippets"] = evidenceSnippets
        };
    }

    private static JsonObject BuildUefnReflectionTypeMappingSummary(JsonArray checks)
    {
        var statusCounts = new JsonObject();
        var failedTypeMappingDetails = new JsonArray();
        var knownReflectedTypeCount = 0;
        var knownUnreflectedTypeCount = 0;
        var unknownOrMissingTypeCount = 0;
        var fullPackageLoadRequiredCount = 0;

        foreach (var check in checks.OfType<JsonObject>())
        {
            var status = (string?)check["type_mapping_status"] ?? "";
            if (string.IsNullOrWhiteSpace(status))
            {
                status = "unknown_asset_class_fail_closed";
            }

            statusCounts[status] = ((int?)statusCounts[status] ?? 0) + 1;

            if ((bool?)check["type_mapping_can_prove_reflection"] == true)
            {
                knownReflectedTypeCount++;
            }
            else if (string.Equals(status, "known_class_not_reflected_by_current_digest_fail_closed", StringComparison.Ordinal))
            {
                knownUnreflectedTypeCount++;
            }
            else
            {
                unknownOrMissingTypeCount++;
            }

            if ((bool?)check["passed"] != true)
            {
                fullPackageLoadRequiredCount++;
                failedTypeMappingDetails.Add(new JsonObject
                {
                    ["package"] = ((string?)check["package"]) ?? "",
                    ["asset_class"] = ((string?)check["asset_class"]) ?? "",
                    ["type_mapping_status"] = status,
                    ["reflection_limit"] = ((string?)check["reflection_limit"]) ?? ""
                });
            }
        }

        return new JsonObject
        {
            ["known_reflected_type_count"] = knownReflectedTypeCount,
            ["known_unreflected_type_count"] = knownUnreflectedTypeCount,
            ["unknown_or_missing_type_count"] = unknownOrMissingTypeCount,
            ["full_package_load_required_count"] = fullPackageLoadRequiredCount,
            ["status_counts"] = statusCounts,
            ["failed_type_mapping_details"] = failedTypeMappingDetails
        };
    }

    private static string UefnReflectionLimit(string typeMappingStatus, bool passed, bool moduleMatched, bool snapshotPathMatched, bool typeMatched)
    {
        if (passed)
        {
            return "uefn_generated_reflection_proved_current_session_asset_visibility";
        }

        return typeMappingStatus switch
        {
            "asset_class_missing_fail_closed" => "asset_class_metadata_missing_no_safe_snapshot_inference",
            "unknown_asset_class_fail_closed" => "asset_class_unknown_to_reflection_verifier",
            "known_class_not_reflected_by_current_digest_fail_closed" => "asset_class_not_exposed_by_current_uefn_verse_reflection_outputs",
            _ when !moduleMatched && !snapshotPathMatched => "package_name_not_found_in_current_session_reflection_outputs",
            _ when !typeMatched => "package_name_found_but_expected_reflection_type_not_proven",
            _ => "reflection_evidence_incomplete_fail_closed"
        };
    }

    private static string PackageLeaf(string package)
    {
        var normalized = package.Replace('\\', '/').Trim();
        var slash = normalized.LastIndexOf('/');
        return slash >= 0 ? normalized[(slash + 1)..] : normalized;
    }

    private static string BuildUefnVerseReflectionModulePath(string package, string projectName)
    {
        var normalized = package.Replace('\\', '/').Trim();
        if (normalized.StartsWith("/Game/", StringComparison.OrdinalIgnoreCase))
        {
            normalized = normalized["/Game/".Length..];
        }
        else if (normalized.StartsWith("Game/", StringComparison.OrdinalIgnoreCase))
        {
            normalized = normalized["Game/".Length..];
        }
        normalized = normalized.Trim('/');
        var slash = normalized.LastIndexOf('/');
        var parent = slash > 0 ? normalized[..slash] : "";
        return string.IsNullOrWhiteSpace(parent)
            ? $"/invaliddomain/{projectName}"
            : $"/invaliddomain/{projectName}/{parent}";
    }

    private static List<string> BuildUefnVerseSnapshotObjectPathCandidates(string package, string projectName, string assetClass)
    {
        var normalized = NormalizePackageForUefnProjectMount(package, projectName);
        if (string.IsNullOrWhiteSpace(normalized))
        {
            return [];
        }

        var objectPath = normalized;
        var dot = objectPath.LastIndexOf('.');
        var packagePath = dot >= 0 ? objectPath[..dot] : objectPath;
        var objectName = dot >= 0 ? objectPath[(dot + 1)..] : PackageLeaf(packagePath);
        if (string.IsNullOrWhiteSpace(objectName))
        {
            return [];
        }

        var candidates = new List<string>
        {
            dot >= 0 ? objectPath : $"{packagePath}.{objectName}"
        };
        var normalizedClass = assetClass.Trim().ToLowerInvariant();
        if (string.IsNullOrWhiteSpace(normalizedClass) || normalizedClass is "widgetblueprint" or "widgetblueprintgeneratedclass")
        {
            var generatedClassPath = candidates[0].EndsWith("_C", StringComparison.Ordinal)
                ? candidates[0]
                : $"{candidates[0]}_C";
            candidates.Add(generatedClassPath);
        }

        return candidates
            .Where(candidate => !string.IsNullOrWhiteSpace(candidate))
            .Distinct(StringComparer.Ordinal)
            .ToList();
    }

    private static string NormalizePackageForUefnProjectMount(string package, string projectName)
    {
        var normalized = package.Replace('\\', '/').Trim().Trim('"');
        if (string.IsNullOrWhiteSpace(normalized))
        {
            return "";
        }

        if (normalized.StartsWith("/Game/", StringComparison.OrdinalIgnoreCase))
        {
            return $"/{projectName}/{normalized["/Game/".Length..].Trim('/')}";
        }
        if (normalized.StartsWith("Game/", StringComparison.OrdinalIgnoreCase))
        {
            return $"/{projectName}/{normalized["Game/".Length..].Trim('/')}";
        }
        if (normalized.StartsWith($"/{projectName}/", StringComparison.OrdinalIgnoreCase))
        {
            return normalized;
        }
        if (normalized.StartsWith($"{projectName}/", StringComparison.OrdinalIgnoreCase))
        {
            return $"/{normalized}";
        }
        if (normalized.StartsWith("/", StringComparison.Ordinal))
        {
            return normalized;
        }
        return $"/{projectName}/{normalized.Trim('/')}";
    }

    private static List<string> UefnVerseReflectionSnapshotTypeNeedles(string assetClass)
    {
        if (string.IsNullOrWhiteSpace(assetClass))
        {
            return [];
        }

        return assetClass.Trim().ToLowerInvariant() switch
        {
            "staticmesh" => ["MakeAsset((/Verse.org/Assets:)mesh", "MakeAsset(mesh,", ":(/Verse.org/Assets:)mesh"],
            "skeletalmesh" => ["MakeAsset((/Verse.org/Assets:)skeletal_mesh", "MakeAsset(skeletal_mesh,", ":(/Verse.org/Assets:)mesh"],
            "soundwave" => ["MakeAsset(sound_wave,", ":sound_wave"],
            "animsequence" or "animationsequence" => ["MakeAsset((/Verse.org/Assets:)animation_sequence", "MakeAsset(animation_sequence,", ":animation_sequence"],
            "material" or "materialinstanceconstant" or "materialinstance" => ["MaterialPath<override>:string", "MakeAsset((/Verse.org/Assets:)material", ":(/Verse.org/Assets:)material", "(material)"],
            "texture2d" => ["MakeAsset((/Verse.org/Assets:)texture", "MakeAsset(texture,", ":texture"],
            "niagarasystem" => ["MakeAsset(particle_system,", ":particle_system", "particle_system_component"],
            "widgetblueprint" or "widgetblueprintgeneratedclass" => ["MakeAsset((/UnrealEngine.com/Temporary/UI:)umg_widget_class_asset", "umg_widget_class_asset", "umg_widget"],
            _ => []
        };
    }

    private static string InferUefnVerseReflectedAssetClass(JsonArray snippets)
    {
        foreach (var snippet in snippets.OfType<JsonObject>())
        {
            var text = (string?)snippet["text"] ?? "";
            if (text.Contains("umg_widget_class_asset", StringComparison.Ordinal)
                || text.Contains("umg_widget", StringComparison.Ordinal))
            {
                return "WidgetBlueprint";
            }
            if (text.Contains("particle_system", StringComparison.Ordinal))
            {
                return "NiagaraSystem";
            }
            if (text.Contains("sound_wave", StringComparison.Ordinal))
            {
                return "SoundWave";
            }
            if (text.Contains("animation_sequence", StringComparison.Ordinal))
            {
                return "AnimSequence";
            }
            if (text.Contains("skeletal_mesh", StringComparison.Ordinal))
            {
                return "SkeletalMesh";
            }
            if (text.Contains("MaterialPath<override>:string", StringComparison.Ordinal)
                || text.Contains("(/Verse.org/Assets:)material", StringComparison.Ordinal)
                || text.Contains("(material)", StringComparison.Ordinal))
            {
                return "Material";
            }
            if (text.Contains("(/Verse.org/Assets:)texture", StringComparison.Ordinal)
                || text.Contains(":texture", StringComparison.Ordinal)
                || text.Contains("MakeAsset(texture,", StringComparison.Ordinal))
            {
                return "Texture2D";
            }
            if (text.Contains("MakeAsset((/Verse.org/Assets:)mesh", StringComparison.Ordinal))
            {
                return "StaticMesh";
            }
        }

        return "";
    }

    private sealed record UefnVerseTypeSupport(bool MappingKnown, bool CanProveReflection, string Status, List<string> ExpectedTypeNeedles);

    private static UefnVerseTypeSupport UefnVerseReflectionTypeSupport(string assetClass)
    {
        if (string.IsNullOrWhiteSpace(assetClass))
        {
            return new UefnVerseTypeSupport(
                MappingKnown: false,
                CanProveReflection: false,
                Status: "asset_class_missing_fail_closed",
                ExpectedTypeNeedles: []);
        }

        return assetClass.Trim().ToLowerInvariant() switch
        {
            "staticmesh" or "skeletalmesh" => KnownReflected([":mesh"]),
            "soundwave" => KnownReflected([":sound_wave"]),
            "animsequence" or "animationsequence" => KnownReflected([":animation_sequence"]),
            "material" or "materialinstanceconstant" or "materialinstance" => KnownReflected(["(material)", ":material"]),
            "texture2d" => KnownReflected([":texture"]),
            "niagarasystem" => KnownReflected([":particle_system", "particle_system_component"]),
            "widgetblueprint" or "widgetblueprintgeneratedclass" => KnownReflected(["widget"]),
            "controlrig" or "controlrigblueprint" or "controlrigblueprintgeneratedclass" or "controlrigblueprintskelclass"
                => KnownClassNotReflected(),
            "skeleton" or "physicsasset" or "soundattenuation" or "soundconcurrency"
                => KnownClassNotReflected(),
            "materialfunction" or "materialfunctioninterface" or "materialfunctionmateriallayer" or "materialfunctionmateriallayerblend"
                => KnownClassNotReflected(),
            _ => new UefnVerseTypeSupport(
                MappingKnown: false,
                CanProveReflection: false,
                Status: "unknown_asset_class_fail_closed",
                ExpectedTypeNeedles: [])
        };
    }

    private static UefnVerseTypeSupport KnownReflected(List<string> expectedTypeNeedles)
    {
        return new UefnVerseTypeSupport(
            MappingKnown: true,
            CanProveReflection: true,
            Status: "known_reflected_type",
            ExpectedTypeNeedles: expectedTypeNeedles);
    }

    private static UefnVerseTypeSupport KnownClassNotReflected()
    {
        return new UefnVerseTypeSupport(
            MappingKnown: true,
            CanProveReflection: false,
            Status: "known_class_not_reflected_by_current_digest_fail_closed",
            ExpectedTypeNeedles: []);
    }

    private static JsonArray FindUefnVerseReflectionSnippets(string text, IEnumerable<string> needles)
    {
        var result = new JsonArray();
        if (string.IsNullOrWhiteSpace(text))
        {
            return result;
        }
        var lines = text.Replace("\r\n", "\n").Replace('\r', '\n').Split('\n');
        for (var index = 0; index < lines.Length; index++)
        {
            var line = lines[index];
            if (needles.Any(needle => !string.IsNullOrWhiteSpace(needle) && line.Contains(needle, StringComparison.Ordinal)))
            {
                result.Add(new JsonObject
                {
                    ["relative_line"] = index + 1,
                    ["text"] = line.Trim()
                });
            }
        }
        return result;
    }

    private static int RunUefnRemoteExistingPythonVerification(JsonObject config, string verifierScriptPath, string reportPath, IReadOnlyList<string> projectMounts, int timeoutSeconds)
    {
        var uefnProject = (string?)config["uefnProject"] ?? throw new InvalidOperationException("config.uefnProject is missing");
        var uefnPython = ResolveUefnPythonExe(config);
        var remoteExecutionPath = ResolveUefnRemoteExecutionPath(config);
        var id = Path.GetFileNameWithoutExtension(verifierScriptPath).Replace("VerifyUefn-", "", StringComparison.OrdinalIgnoreCase);
        var bridgeScriptPath = Path.Combine(StateRoot(), "scripts", $"VerifyUefnRemoteExisting-{id}.py");
        var bridgeLogPath = Path.Combine(StateRoot(), "logs", $"VerifyUefnRemoteExisting-{id}.json");
        var markers = projectMounts
            .Concat([Path.GetFileNameWithoutExtension(uefnProject), uefnProject])
            .Where(x => !string.IsNullOrWhiteSpace(x))
            .Distinct(StringComparer.OrdinalIgnoreCase)
            .ToList();

        File.WriteAllText(
            bridgeScriptPath,
            BuildUefnRemoteExistingVerificationBridgePython(
                remoteExecutionPath,
                verifierScriptPath,
                reportPath,
                bridgeLogPath,
                markers,
                timeoutSeconds),
            Encoding.UTF8);

        Console.WriteLine($"UEFN remote bridge log: {bridgeLogPath}");
        var processTimeout = timeoutSeconds > 0 ? timeoutSeconds + 30 : 0;
        return RunProcess(uefnPython, [bridgeScriptPath], WorkspaceRoot(), processTimeout);
    }

    private static int RunUefnPythonCommandletVerification(JsonObject config, string verifierScriptPath, string reportPath, int timeoutSeconds)
    {
        var uefnProject = (string?)config["uefnProject"] ?? throw new InvalidOperationException("config.uefnProject is missing");
        var uefnExe = ResolveUefnEditorExe(config);
        var id = Path.GetFileNameWithoutExtension(verifierScriptPath).Replace("VerifyUefn-", "", StringComparison.OrdinalIgnoreCase);
        var uefnProcessLogPath = Path.Combine(StateRoot(), "logs", $"VerifyUefnCommandlet-UefnProcess-{id}.log");
        var effectiveTimeoutSeconds = timeoutSeconds > 0 ? timeoutSeconds : 1200;
        var runningUefnProcesses = GetRunningProcessIdsByExecutableName(uefnExe);
        if (runningUefnProcesses.Count > 0)
        {
            Console.Error.WriteLine("UEFN is already running. Close the existing UEFN editor before running verify-uefn.");
            WriteUefnBridgeFailureReport(
                reportPath,
                "uefn.editor_instance_running",
                "UEFN commandlet verification requires no existing UnrealEditorFortnite process because concurrent UEFN instances can lock shared editor state and prevent the target project from mounting.",
                new JsonObject
                {
                    ["uefn_process_log"] = uefnProcessLogPath,
                    ["verifier_script"] = verifierScriptPath,
                    ["running_process_ids"] = runningUefnProcesses
                },
                "uefn_python_script_commandlet");
            return 1;
        }

        Console.WriteLine($"UEFN verification process log: {uefnProcessLogPath}");

        var psi = new ProcessStartInfo(uefnExe)
        {
            WorkingDirectory = Path.GetDirectoryName(uefnProject) ?? WorkspaceRoot(),
            UseShellExecute = false,
            RedirectStandardOutput = true,
            RedirectStandardError = true,
            CreateNoWindow = true
        };
        psi.ArgumentList.Add(uefnProject);
        psi.ArgumentList.Add("-run=PythonScript");
        psi.ArgumentList.Add($"-Script={verifierScriptPath}");
        psi.ArgumentList.Add("-unattended");
        psi.ArgumentList.Add("-nop4");
        psi.ArgumentList.Add("-NullRHI");
        psi.ArgumentList.Add("-NoSplash");
        psi.ArgumentList.Add("-NoSound");
        psi.ArgumentList.Add("-stdout");
        psi.ArgumentList.Add("-FullStdOutLogOutput");
        psi.ArgumentList.Add("-LogCmds=LogPython Display,LogPythonScriptCommandlet Display,LogPackageName Display,LogValkyrie Display");
        psi.Environment["CODEX_UEFN_VERIFY_RUNTIME"] = "uefn_python_script_commandlet";
        psi.Environment["CODEX_UEFN_VERIFY_BRIDGE"] = "python_script_commandlet";
        psi.Environment["CODEX_UEFN_VERIFY_ID"] = id;
        psi.Environment["CODEX_UEFN_VERIFY_PROCESS_LOG"] = uefnProcessLogPath;

        using var process = Process.Start(psi) ?? throw new InvalidOperationException($"Failed to start {uefnExe}");
        var output = new StringBuilder();
        output.AppendLine($"Started UEFN PythonScriptCommandlet PID {process.Id}");
        output.AppendLine($"Project: {uefnProject}");
        output.AppendLine($"Verifier: {verifierScriptPath}");
        output.AppendLine("Arguments:");
        foreach (var arg in psi.ArgumentList)
        {
            output.AppendLine($"  {arg}");
        }
        process.OutputDataReceived += (_, e) => { if (e.Data is not null) output.AppendLine(e.Data); };
        process.ErrorDataReceived += (_, e) => { if (e.Data is not null) output.AppendLine(e.Data); };
        process.BeginOutputReadLine();
        process.BeginErrorReadLine();

        if (!process.WaitForExit(TimeSpan.FromSeconds(effectiveTimeoutSeconds)))
        {
            TryKillProcessTree(process);
            try
            {
                process.WaitForExit();
            }
            catch
            {
                // Process may already be gone after best-effort cleanup.
            }
            output.AppendLine($"UEFN PythonScriptCommandlet timed out before writing report: {reportPath}");
            File.WriteAllText(uefnProcessLogPath, output.ToString());
            WriteUefnBridgeFailureReport(
                reportPath,
                "uefn.python_commandlet_timeout",
                "UEFN PythonScriptCommandlet timed out before completing verification",
                new JsonObject
                {
                    ["uefn_process_log"] = uefnProcessLogPath,
                    ["verifier_script"] = verifierScriptPath,
                    ["timeout_seconds"] = effectiveTimeoutSeconds
                },
                "uefn_python_script_commandlet");
            return 1;
        }
        process.WaitForExit();
        File.WriteAllText(uefnProcessLogPath, output.ToString());

        if (!File.Exists(reportPath))
        {
            WriteUefnBridgeFailureReport(
                reportPath,
                "uefn.python_commandlet_report_missing",
                "UEFN PythonScriptCommandlet exited before writing a verification report",
                new JsonObject
                {
                    ["uefn_process_log"] = uefnProcessLogPath,
                    ["verifier_script"] = verifierScriptPath,
                    ["process_exit_code"] = process.ExitCode
                },
                "uefn_python_script_commandlet");
            return 1;
        }

        var report = JsonNode.Parse(File.ReadAllText(reportPath))?.AsObject();
        if (process.ExitCode != 0)
        {
            Console.Error.WriteLine($"UEFN PythonScriptCommandlet exited with code {process.ExitCode}; see {uefnProcessLogPath}");
            return 1;
        }
        return string.Equals((string?)report?["status"], "passed", StringComparison.OrdinalIgnoreCase) ? 0 : 1;
    }

    private static int RunUefnEditorExecutePythonScriptVerification(JsonObject config, string verifierScriptPath, string reportPath, int timeoutSeconds)
    {
        var uefnProject = (string?)config["uefnProject"] ?? throw new InvalidOperationException("config.uefnProject is missing");
        var uefnExe = ResolveUefnEditorExe(config);
        var id = Path.GetFileNameWithoutExtension(verifierScriptPath).Replace("VerifyUefn-", "", StringComparison.OrdinalIgnoreCase);
        var wrapperScriptPath = Path.Combine(StateRoot(), "scripts", $"VerifyUefnEditorScript-{id}.py");
        var wrapperStatusPath = Path.Combine(StateRoot(), "reports", $"VerifyUefnEditorScriptStatus-{id}.json");
        var uefnProcessLogPath = Path.Combine(StateRoot(), "logs", $"VerifyUefnEditorScript-UefnProcess-{id}.log");
        var effectiveTimeoutSeconds = timeoutSeconds > 0 ? timeoutSeconds : 1200;
        var runningUefnProcesses = GetRunningProcessIdsByExecutableName(uefnExe);
        if (runningUefnProcesses.Count > 0)
        {
            Console.Error.WriteLine("UEFN is already running. Close the existing UEFN editor before running verify-uefn --runtime editor-script.");
            WriteUefnBridgeFailureReport(
                reportPath,
                "uefn.editor_instance_running",
                "UEFN editor-script verification launches a fresh editor process and cannot run while another UEFN editor instance is already open.",
                new JsonObject
                {
                    ["uefn_process_log"] = uefnProcessLogPath,
                    ["verifier_script"] = verifierScriptPath,
                    ["wrapper_script"] = wrapperScriptPath,
                    ["wrapper_status_path"] = wrapperStatusPath,
                    ["running_process_ids"] = runningUefnProcesses
                },
                "uefn_editor_execute_python_script");
            return 1;
        }

        EnsureUefnProjectPythonEnabled(config);
        File.WriteAllText(
            wrapperScriptPath,
            BuildUefnEditorExecutePythonScriptWrapperPython(verifierScriptPath, reportPath, wrapperStatusPath),
            Encoding.UTF8);
        var crashBaseline = SnapshotUnrealCrashDumpDirectories(config);
        var executePythonArgument = $"-ExecutePythonScript={wrapperScriptPath.Replace('\\', '/')}";

        Console.WriteLine($"UEFN editor-script process log: {uefnProcessLogPath}");

        var psi = new ProcessStartInfo(uefnExe)
        {
            WorkingDirectory = Path.GetDirectoryName(uefnProject) ?? WorkspaceRoot(),
            UseShellExecute = false,
            RedirectStandardOutput = true,
            RedirectStandardError = true,
            CreateNoWindow = false
        };
        psi.ArgumentList.Add(uefnProject);
        psi.ArgumentList.Add("-EnablePython");
        psi.ArgumentList.Add("-NoSplash");
        psi.ArgumentList.Add("-NoSound");
        psi.ArgumentList.Add("-stdout");
        psi.ArgumentList.Add("-FullStdOutLogOutput");
        psi.ArgumentList.Add("-LogCmds=LogPython Log,LogPythonRemoteExecution VeryVerbose,LogEditorPythonExecuter VeryVerbose");
        psi.ArgumentList.Add(executePythonArgument);
        psi.Environment["CODEX_UEFN_VERIFY_RUNTIME"] = "uefn_editor_execute_python_script";
        psi.Environment["CODEX_UEFN_VERIFY_BRIDGE"] = "editor_execute_python_script";
        psi.Environment["CODEX_UEFN_VERIFY_ID"] = id;
        psi.Environment["CODEX_UEFN_VERIFY_PROCESS_LOG"] = uefnProcessLogPath;

        using var process = Process.Start(psi) ?? throw new InvalidOperationException($"Failed to start {uefnExe}");
        var output = new StringBuilder();
        output.AppendLine($"Started UEFN editor-script PID {process.Id}");
        output.AppendLine($"Project: {uefnProject}");
        output.AppendLine($"Verifier: {verifierScriptPath}");
        output.AppendLine($"Wrapper: {wrapperScriptPath}");
        output.AppendLine($"Wrapper status: {wrapperStatusPath}");
        output.AppendLine("Arguments:");
        foreach (var arg in psi.ArgumentList)
        {
            output.AppendLine($"  {arg}");
        }
        process.OutputDataReceived += (_, e) => { if (e.Data is not null) output.AppendLine(e.Data); };
        process.ErrorDataReceived += (_, e) => { if (e.Data is not null) output.AppendLine(e.Data); };
        process.BeginOutputReadLine();
        process.BeginErrorReadLine();

        var deadline = DateTimeOffset.UtcNow.AddSeconds(effectiveTimeoutSeconds);
        while (DateTimeOffset.UtcNow < deadline)
        {
            if (File.Exists(reportPath) || process.HasExited)
            {
                break;
            }
            Thread.Sleep(TimeSpan.FromSeconds(1));
        }

        if (!File.Exists(reportPath))
        {
            if (!process.HasExited)
            {
                TryKillProcessTree(process);
            }
            try
            {
                process.WaitForExit();
            }
            catch
            {
                // Process may already be gone after best-effort cleanup.
            }

            var crashDelta = BuildUnrealCrashDumpDelta(config, crashBaseline);
            var wrapperStatus = TryLoadJsonObject(wrapperStatusPath);
            output.AppendLine($"UEFN editor-script verification timed out or exited before writing report: {reportPath}");
            output.AppendLine($"Crash delta: {crashDelta["new_or_changed_crash_dump_count"]}");
            output.AppendLine($"Wrapper status exists: {wrapperStatus is not null}");
            File.WriteAllText(uefnProcessLogPath, output.ToString());
            WriteUefnBridgeFailureReport(
                reportPath,
                "uefn.editor_execute_python_script_report_missing",
                "UEFN full-editor -ExecutePythonScript verification did not write a verification report",
                new JsonObject
                {
                    ["uefn_process_log"] = uefnProcessLogPath,
                    ["verifier_script"] = verifierScriptPath,
                    ["wrapper_script"] = wrapperScriptPath,
                    ["wrapper_status_path"] = wrapperStatusPath,
                    ["wrapper_status"] = wrapperStatus?.DeepClone(),
                    ["execute_python_argument"] = executePythonArgument,
                    ["process_id"] = process.Id,
                    ["process_exit_code"] = process.HasExited ? process.ExitCode : null,
                    ["timeout_seconds"] = effectiveTimeoutSeconds,
                    ["crash_audit"] = crashDelta
                },
                "uefn_editor_execute_python_script");
            return 1;
        }

        if (!process.HasExited)
        {
            if (!process.WaitForExit(TimeSpan.FromSeconds(60)))
            {
                output.AppendLine("UEFN did not exit after verification report; terminating the verifier-launched process.");
                TryKillProcessTree(process);
            }
        }
        try
        {
            process.WaitForExit();
        }
        catch
        {
            // Process may already be gone after best-effort cleanup.
        }

        var finalCrashDelta = BuildUnrealCrashDumpDelta(config, crashBaseline);
        var finalWrapperStatus = TryLoadJsonObject(wrapperStatusPath);
        output.AppendLine($"Crash delta: {finalCrashDelta["new_or_changed_crash_dump_count"]}");
        output.AppendLine($"Wrapper status exists: {finalWrapperStatus is not null}");
        File.WriteAllText(uefnProcessLogPath, output.ToString());

        var report = JsonNode.Parse(File.ReadAllText(reportPath))?.AsObject();
        if (report is not null)
        {
            var bridge = report["bridge"] as JsonObject;
            if (bridge is null)
            {
                bridge = new JsonObject();
                report["bridge"] = bridge;
            }
            bridge["editor_execute_python_script_process"] = new JsonObject
            {
                ["uefn_process_log"] = uefnProcessLogPath,
                ["verifier_script"] = verifierScriptPath,
                ["wrapper_script"] = wrapperScriptPath,
                ["wrapper_status_path"] = wrapperStatusPath,
                ["wrapper_status"] = finalWrapperStatus?.DeepClone(),
                ["execute_python_argument"] = executePythonArgument,
                ["process_id"] = process.Id,
                ["process_exit_code"] = process.HasExited ? process.ExitCode : null,
                ["timeout_seconds"] = effectiveTimeoutSeconds,
                ["crash_audit"] = finalCrashDelta
            };
            SaveJson(reportPath, report);
        }

        var crashCount = (int?)finalCrashDelta["new_or_changed_crash_dump_count"] ?? 0;
        if (crashCount > 0)
        {
            Console.Error.WriteLine($"UEFN editor-script verification produced {crashCount} new or changed crash dump(s); see {uefnProcessLogPath}");
            return 1;
        }

        return string.Equals((string?)report?["status"], "passed", StringComparison.OrdinalIgnoreCase) ? 0 : 1;
    }

    private static string BuildUefnEditorExecutePythonScriptWrapperPython(string verifierScriptPath, string reportPath, string wrapperStatusPath)
    {
        return """
import json
import os
import runpy
import time
import traceback

VERIFIER_SCRIPT = __VERIFIER_SCRIPT__
REPORT_PATH = __REPORT_PATH__
WRAPPER_STATUS_PATH = __WRAPPER_STATUS_PATH__


def write_status(status, **fields):
    payload = {
        "status": status,
        "time": time.time(),
        "verifier_script": VERIFIER_SCRIPT,
        "report_path": REPORT_PATH,
        "report_exists": os.path.exists(REPORT_PATH),
    }
    payload.update(fields)
    os.makedirs(os.path.dirname(WRAPPER_STATUS_PATH), exist_ok=True)
    with open(WRAPPER_STATUS_PATH, "w", encoding="utf-8") as handle:
        json.dump(payload, handle, indent=2, sort_keys=True)


write_status("started")
try:
    runpy.run_path(VERIFIER_SCRIPT, run_name="__main__")
    write_status("completed")
except BaseException as exc:
    write_status(
        "failed",
        exception_type=type(exc).__name__,
        exception=str(exc),
        traceback=traceback.format_exc(),
    )
    raise
""".Replace("__VERIFIER_SCRIPT__", JsonSerializer.Serialize(verifierScriptPath))
            .Replace("__REPORT_PATH__", JsonSerializer.Serialize(reportPath))
            .Replace("__WRAPPER_STATUS_PATH__", JsonSerializer.Serialize(wrapperStatusPath));
    }

    private static int RunUefnStartupPythonVerification(JsonObject config, string requestPath, string verifierScriptPath, string reportPath, int timeoutSeconds)
    {
        var uefnProject = (string?)config["uefnProject"] ?? throw new InvalidOperationException("config.uefnProject is missing");
        var uefnExe = ResolveUefnEditorExe(config);
        var id = Path.GetFileNameWithoutExtension(verifierScriptPath).Replace("VerifyUefn-", "", StringComparison.OrdinalIgnoreCase);
        var uefnProcessLogPath = Path.Combine(StateRoot(), "logs", $"VerifyUefnStartup-UefnProcess-{id}.log");
        var runningUefnProcesses = GetRunningProcessIdsByExecutableName(uefnExe);
        if (runningUefnProcesses.Count > 0)
        {
            Console.Error.WriteLine("UEFN is already running. Use verify-uefn --runtime remote for an existing editor, or close UEFN before using --runtime startup.");
            WriteUefnBridgeFailureReport(
                reportPath,
                "uefn.editor_instance_running",
                "UEFN startup bridge verification launches a fresh editor process and cannot run while another UEFN editor instance is already open.",
                new JsonObject
                {
                    ["uefn_process_log"] = uefnProcessLogPath,
                    ["verifier_script"] = verifierScriptPath,
                    ["running_process_ids"] = runningUefnProcesses
                },
                "uefn_editor_python_startup_bridge");
            return 1;
        }
        EnsureUefnProjectPythonEnabled(config);
        EnsureUefnPythonRemoteExecutionConfig(config);
        var bridgeModulePath = EnsureUefnStartupVerificationBridge(config);
        var effectiveTimeoutSeconds = timeoutSeconds > 0 ? timeoutSeconds : 1200;
        var minWaitSeconds = ComputeUefnBridgeMinWaitSeconds(effectiveTimeoutSeconds);

        Console.WriteLine($"UEFN bridge process log: {uefnProcessLogPath}");
        Console.WriteLine($"UEFN startup bridge: {bridgeModulePath}");

        var psi = new ProcessStartInfo(uefnExe)
        {
            WorkingDirectory = Path.GetDirectoryName(uefnProject) ?? WorkspaceRoot(),
            UseShellExecute = false,
            RedirectStandardOutput = true,
            RedirectStandardError = true,
            CreateNoWindow = true
        };
        psi.ArgumentList.Add(uefnProject);
        psi.ArgumentList.Add("-EnablePython");
        psi.ArgumentList.Add("-NoSplash");
        psi.ArgumentList.Add("-NoSound");
        psi.ArgumentList.Add("-stdout");
        psi.ArgumentList.Add("-FullStdOutLogOutput");
        psi.ArgumentList.Add("-LogCmds=LogPython Log,LogPythonRemoteExecution VeryVerbose");
        var bridgePythonDir = Path.GetDirectoryName(bridgeModulePath) ?? "";
        var existingUePythonPath = psi.Environment.TryGetValue("UE_PYTHONPATH", out var uePythonPath)
            ? uePythonPath
            : Environment.GetEnvironmentVariable("UE_PYTHONPATH");
        psi.Environment["UE_PYTHONPATH"] = string.IsNullOrWhiteSpace(existingUePythonPath)
            ? bridgePythonDir
            : bridgePythonDir + Path.PathSeparator + existingUePythonPath;
        psi.Environment["CODEX_UEFN_VERIFY_ID"] = id;
        psi.Environment["CODEX_UEFN_VERIFY_REQUEST"] = requestPath;
        psi.Environment["CODEX_UEFN_VERIFY_SCRIPT"] = verifierScriptPath;
        psi.Environment["CODEX_UEFN_VERIFY_REPORT"] = reportPath;
        psi.Environment["CODEX_UEFN_VERIFY_RUNTIME"] = "uefn_editor_python_startup_bridge";
        psi.Environment["CODEX_UEFN_VERIFY_TIMEOUT_SECONDS"] = effectiveTimeoutSeconds.ToString(CultureInfo.InvariantCulture);
        psi.Environment["CODEX_UEFN_VERIFY_MIN_WAIT_SECONDS"] = minWaitSeconds.ToString(CultureInfo.InvariantCulture);
        psi.Environment["CODEX_UEFN_VERIFY_BRIDGE"] = "project_startup_init_unreal_ue_pythonpath";
        psi.Environment["CODEX_UEFN_VERIFY_BRIDGE_ACTIVATION_SOURCE"] = "process_environment";

        using var process = Process.Start(psi) ?? throw new InvalidOperationException($"Failed to start {uefnExe}");
        var output = new StringBuilder();
        output.AppendLine($"Started UEFN PID {process.Id}");
        output.AppendLine($"Project: {uefnProject}");
        output.AppendLine($"Verifier: {verifierScriptPath}");
        process.OutputDataReceived += (_, e) => { if (e.Data is not null) output.AppendLine(e.Data); };
        process.ErrorDataReceived += (_, e) => { if (e.Data is not null) output.AppendLine(e.Data); };
        process.BeginOutputReadLine();
        process.BeginErrorReadLine();

        var deadline = DateTimeOffset.UtcNow.AddSeconds(effectiveTimeoutSeconds);
        while (DateTimeOffset.UtcNow < deadline)
        {
            if (File.Exists(reportPath))
            {
                break;
            }
            if (process.HasExited)
            {
                break;
            }
            Thread.Sleep(TimeSpan.FromSeconds(1));
        }

        if (!File.Exists(reportPath))
        {
            if (!process.HasExited)
            {
                TryKillProcessTree(process);
            }
            output.AppendLine($"UEFN verification timed out or exited before writing report: {reportPath}");
            File.WriteAllText(uefnProcessLogPath, output.ToString());
            WriteUefnBridgeFailureReport(
                reportPath,
                "uefn.startup_bridge_report_missing",
                "UEFN startup Python bridge did not write a verification report",
                new JsonObject
                {
                    ["uefn_process_log"] = uefnProcessLogPath,
                    ["process_exit_code"] = process.HasExited ? process.ExitCode : null,
                    ["bridge_module"] = bridgeModulePath
                });
            return 1;
        }

        if (!process.HasExited)
        {
            if (!process.WaitForExit(TimeSpan.FromSeconds(60)))
            {
                output.AppendLine("UEFN did not exit after verification report; terminating the verifier-launched process.");
                TryKillProcessTree(process);
            }
        }
        try
        {
            process.WaitForExit();
        }
        catch
        {
            // Process may already be gone after best-effort cleanup.
        }

        File.WriteAllText(uefnProcessLogPath, output.ToString());
        var report = JsonNode.Parse(File.ReadAllText(reportPath))?.AsObject();
        return string.Equals((string?)report?["status"], "passed", StringComparison.OrdinalIgnoreCase) ? 0 : 1;
    }

    private static int RunUefnPendingStartupVerification(JsonObject config, string requestPath, string verifierScriptPath, string reportPath, int timeoutSeconds, string reason)
    {
        var pendingPath = QueueUefnStartupPendingVerification(config, requestPath, verifierScriptPath, reportPath, timeoutSeconds, reason);
        JsonObject? pending = null;
        try
        {
            pending = JsonNode.Parse(File.ReadAllText(pendingPath))?.AsObject();
        }
        catch
        {
            // The failure report below still records the pending path.
        }
        var uefnExe = ResolveUefnEditorExe(config);
        var hostRuntimeDiagnostics = BuildUefnVerificationHostRuntimeDiagnostics(config, uefnExe);
        var pythonActivationSurface = BuildUefnPythonActivationSurfaceDiagnostics(config, uefnExe, hostRuntimeDiagnostics);
        var revisionControlIgnore = pending?["revision_control_ignore"] as JsonObject ?? BuildUefnBridgeRevisionControlIgnoreStatus(config);
        var pythonActivationStatus = ((string?)pythonActivationSurface["status"] ?? "").Trim();
        var manualBridgeActivation = BuildUefnManualBridgeActivation(hostRuntimeDiagnostics);
        var localProjectPythonReloadRequired = (bool?)hostRuntimeDiagnostics["local_project_python_user_setting_reload_required"] == true;
        var manualBridgeCanRun = UefnManualBridgeCanRunInCurrentEditor(hostRuntimeDiagnostics);
        var pendingIssueCode = "uefn.pending_startup_verification_queued";
        var pendingIssueMessage = "UEFN verification was queued for the verification-only bridge. Open the configured UEFN project and run the manual bridge command in the UEFN Python console if remote execution is unavailable.";
        if (localProjectPythonReloadRequired && !manualBridgeCanRun)
        {
            pendingIssueCode = "uefn.pending_local_project_python_permission_reload_required";
            pendingIssueMessage = "UEFN verification was queued for the verification-only bridge, but the local Valkyrie per-project Python permission was enabled after the current UEFN process started. Reopen the configured UEFN project before expecting Python interpreter initialization, startup scripts, Python remote execution, or the manual bridge.";
        }
        else if (string.Equals(pythonActivationStatus, "python_enabled_interpreter_not_initialized", StringComparison.OrdinalIgnoreCase))
        {
            pendingIssueCode = "uefn.pending_python_interpreter_not_initialized";
            pendingIssueMessage = "UEFN verification was queued for the verification-only bridge, but the live UEFN log only proves the Python setting is enabled. It does not show Python interpreter initialization, the startup-script runner, a Codex bridge marker/listener, or Python remote execution.";
        }
        WriteUefnBridgeFailureReport(
            reportPath,
            pendingIssueCode,
            pendingIssueMessage,
            new JsonObject
            {
                ["mode"] = "project_startup_pending_json_init_unreal",
                ["runtime"] = "uefn_editor_python_startup_pending_bridge",
                ["request_id"] = (string?)pending?["request_id"] ?? Path.GetFileNameWithoutExtension(verifierScriptPath).Replace("VerifyUefn-", "", StringComparison.OrdinalIgnoreCase),
                ["pending_file"] = pendingPath,
                ["pending_request_path"] = pendingPath,
                ["request_path"] = requestPath,
                ["verifier_script"] = verifierScriptPath,
                ["report_path"] = reportPath,
                ["manual_bridge_start_command"] = BuildUefnManualBridgeStartCommand(config),
                ["manual_bridge_python_console_command"] = BuildUefnManualBridgePythonConsoleCommand(config),
                ["manual_bridge_unreal_console_command"] = BuildUefnManualBridgeUnrealConsoleCommand(config),
                ["manual_bridge_script_path"] = BuildUefnManualBridgeScriptPath(config),
                ["package_bridge_python_console_command"] = BuildUefnPackageBridgePythonConsoleCommand(config),
                ["package_bridge_init_path"] = BuildUefnBridgePackageInitPath(config),
                ["python_activation_probe_python_console_command"] = BuildUefnPythonActivationProbePythonConsoleCommand(config),
                ["python_activation_probe_unreal_console_command"] = BuildUefnPythonActivationProbeUnrealConsoleCommand(config),
                ["python_activation_probe_script_path"] = BuildUefnPythonActivationProbeScriptPath(config),
                ["python_activation_probe_status_path"] = BuildUefnPythonActivationProbeStatusPath(config),
                ["python_activation_probe_status"] = BuildJsonFileSnapshot(BuildUefnPythonActivationProbeStatusPath(config)),
                ["bridge_callback_policy"] = BuildUefnBridgeCallbackPolicy(uefnExe),
                ["host_runtime_diagnostics"] = hostRuntimeDiagnostics.DeepClone(),
                ["python_activation_surface"] = pythonActivationSurface,
                ["python_activation_status"] = pythonActivationStatus,
                ["manual_bridge_activation"] = manualBridgeActivation,
                ["revision_control_ignore"] = revisionControlIgnore.DeepClone(),
                ["reason"] = reason,
                ["pending_python_syntax_status"] = (string?)pending?["python_syntax_status"],
                ["pending_python_syntax_checks"] = pending?["python_syntax_checks"]?.DeepClone(),
                ["requires_uefn_open_or_manual_bridge"] = true,
                ["requires_uefn_reopen_before_bridge_activation"] = localProjectPythonReloadRequired && !manualBridgeCanRun
            },
            "uefn_editor_python_startup_pending_bridge");
        return 1;
    }

    private static void TryQueuePendingStartupVerificationAfterRemoteFailure(JsonObject config, string requestPath, string verifierScriptPath, string reportPath, int timeoutSeconds)
    {
        JsonObject? report;
        try
        {
            report = JsonNode.Parse(File.ReadAllText(reportPath))?.AsObject();
        }
        catch
        {
            return;
        }

        if (report is null
            || string.Equals((string?)report["status"], "passed", StringComparison.OrdinalIgnoreCase)
            || !ReportHasIssue(report, "uefn.remote_node_not_found"))
        {
            return;
        }

        try
        {
            var pendingPath = QueueUefnStartupPendingVerification(
                config,
                requestPath,
                verifierScriptPath,
                reportPath,
                timeoutSeconds,
                "remote_node_not_found");
            var pending = TryLoadJsonObject(pendingPath);
            var revisionControlIgnore = pending?["revision_control_ignore"] as JsonObject ?? BuildUefnBridgeRevisionControlIgnoreStatus(config);
            if (report["bridge"] is not JsonObject bridge)
            {
                bridge = new JsonObject();
                report["bridge"] = bridge;
            }

            bridge["pending_startup_verification"] = new JsonObject
            {
                ["status"] = "queued",
                ["pending_request_path"] = pendingPath,
                ["request_path"] = requestPath,
                ["verifier_script"] = verifierScriptPath,
                ["report_path"] = reportPath,
                ["runtime"] = "uefn_editor_python_startup_pending_bridge",
                ["mode"] = "project_startup_pending_json_init_unreal",
                ["manual_bridge_start_command"] = BuildUefnManualBridgeStartCommand(config),
                ["manual_bridge_python_console_command"] = BuildUefnManualBridgePythonConsoleCommand(config),
                ["manual_bridge_unreal_console_command"] = BuildUefnManualBridgeUnrealConsoleCommand(config),
                ["manual_bridge_script_path"] = BuildUefnManualBridgeScriptPath(config),
                ["package_bridge_python_console_command"] = BuildUefnPackageBridgePythonConsoleCommand(config),
                ["package_bridge_init_path"] = BuildUefnBridgePackageInitPath(config),
                ["python_activation_probe_python_console_command"] = BuildUefnPythonActivationProbePythonConsoleCommand(config),
                ["python_activation_probe_unreal_console_command"] = BuildUefnPythonActivationProbeUnrealConsoleCommand(config),
                ["python_activation_probe_script_path"] = BuildUefnPythonActivationProbeScriptPath(config),
                ["python_activation_probe_status_path"] = BuildUefnPythonActivationProbeStatusPath(config),
                ["bridge_callback_policy"] = BuildUefnBridgeCallbackPolicy(ResolveUefnEditorExe(config)),
                ["revision_control_ignore"] = revisionControlIgnore.DeepClone(),
                ["note"] = "The failed remote report remains non-passing. A manually started UEFN Python bridge, or a future project startup bridge if UEFN executes startup Python, can overwrite this report with the in-UEFN verification result."
            };
            AppendReportIssueIfMissing(
                report,
                "error",
                "uefn.pending_startup_verification_queued",
                "Live UEFN remote verification was unavailable, so the same verifier was queued for the verification-only bridge. Open the configured UEFN project and run the manual bridge command in the UEFN Python console if remote execution is unavailable.");
            SaveJson(reportPath, report);
        }
        catch (Exception ex)
        {
            try
            {
                AppendReportIssueIfMissing(
                    report,
                    "error",
                    "uefn.pending_startup_verification_queue_failed",
                    $"Unable to queue startup bridge verification: {ex.Message}");
                SaveJson(reportPath, report);
            }
            catch
            {
                // The original remote failure report remains authoritative.
            }
        }
    }

    private static int ComputeUefnBridgeMinWaitSeconds(int effectiveTimeoutSeconds)
    {
        if (effectiveTimeoutSeconds <= 5)
        {
            return 0;
        }

        var timeoutBound = Math.Max(1, effectiveTimeoutSeconds - 5);
        var timeoutScaled = Math.Max(1, effectiveTimeoutSeconds / 4);
        return Math.Min(30, Math.Min(timeoutBound, timeoutScaled));
    }

    private static string DescribeUefnBridgeMinWaitSeconds(int effectiveTimeoutSeconds, int minWaitSeconds)
    {
        if (minWaitSeconds == 30)
        {
            return "default_startup_settle_wait";
        }

        return $"clamped_to_{minWaitSeconds}_seconds_for_{effectiveTimeoutSeconds}_second_timeout";
    }

    private static string QueueUefnStartupPendingVerification(JsonObject config, string requestPath, string verifierScriptPath, string reportPath, int timeoutSeconds, string reason)
    {
        EnsureUefnProjectPythonEnabled(config);
        EnsureUefnPythonRemoteExecutionConfig(config);
        var revisionControlIgnore = EnsureUefnBridgeRevisionControlIgnore(config);
        var bridgeModulePath = EnsureUefnStartupVerificationBridge(config);
        var pythonDir = Path.GetDirectoryName(bridgeModulePath)
            ?? throw new InvalidOperationException("Unable to resolve UEFN startup bridge directory.");
        var pendingPath = Path.Combine(pythonDir, "codex_uefn_verify_pending.json");
        var initPath = Path.Combine(pythonDir, "init_unreal.py");
        var startupScriptPath = Path.Combine(pythonDir, "codex_uefn_verify_startup.py");
        var packageInitPath = BuildUefnBridgePackageInitPath(config);
        var activationProbeScriptPath = BuildUefnPythonActivationProbeScriptPath(config);
        var manualBridgeScriptPath = Path.Combine(pythonDir, "codex_uefn_verify_manual.py");
        var httpBridgeScriptPath = Path.Combine(pythonDir, "codex_uefn_verify_http_bridge.py");
        var syntaxChecks = BuildUefnPythonSyntaxChecks(
            config,
            [
                ("startup_bridge_module", bridgeModulePath),
                ("startup_script", startupScriptPath),
                ("startup_init_unreal", initPath),
                ("package_bridge_init", packageInitPath),
                ("python_activation_probe_script", activationProbeScriptPath),
                ("manual_bridge_script", manualBridgeScriptPath),
                ("http_verification_bridge_script", httpBridgeScriptPath),
                ("generated_uefn_verifier", verifierScriptPath)
            ]);
        var id = Path.GetFileNameWithoutExtension(verifierScriptPath).Replace("VerifyUefn-", "", StringComparison.OrdinalIgnoreCase);
        var effectiveTimeoutSeconds = timeoutSeconds > 0 ? timeoutSeconds : 1200;
        var minWaitSeconds = ComputeUefnBridgeMinWaitSeconds(effectiveTimeoutSeconds);
        var pending = new JsonObject
        {
            ["schemaVersion"] = "1.0.0",
            ["tool"] = "CodexUefnTools.Cli",
            ["status"] = "queued",
            ["createdUtc"] = DateTimeOffset.UtcNow.ToString("O"),
            ["reason"] = reason,
            ["request_id"] = id,
            ["request_path"] = requestPath,
            ["verifier_script"] = verifierScriptPath,
            ["report_path"] = reportPath,
            ["runtime"] = "uefn_editor_python_startup_pending_bridge",
            ["bridge_mode"] = "project_startup_pending_json_init_unreal",
            ["manual_bridge_start_command"] = BuildUefnManualBridgeStartCommand(config),
            ["manual_bridge_python_console_command"] = BuildUefnManualBridgePythonConsoleCommand(config),
            ["manual_bridge_unreal_console_command"] = BuildUefnManualBridgeUnrealConsoleCommand(config),
            ["manual_bridge_script_path"] = BuildUefnManualBridgeScriptPath(config),
            ["package_bridge_python_console_command"] = BuildUefnPackageBridgePythonConsoleCommand(config),
            ["package_bridge_init_path"] = packageInitPath,
            ["python_activation_probe_python_console_command"] = BuildUefnPythonActivationProbePythonConsoleCommand(config),
            ["python_activation_probe_unreal_console_command"] = BuildUefnPythonActivationProbeUnrealConsoleCommand(config),
            ["python_activation_probe_script_path"] = activationProbeScriptPath,
            ["python_activation_probe_status_path"] = BuildUefnPythonActivationProbeStatusPath(config),
            ["http_bridge_python_console_command"] = BuildUefnHttpBridgePythonConsoleCommand(config),
            ["http_bridge_unreal_console_command"] = BuildUefnHttpBridgeUnrealConsoleCommand(config),
            ["http_bridge_script_path"] = BuildUefnHttpBridgeScriptPath(config),
            ["http_bridge_status_path"] = BuildUefnHttpBridgeStatusPath(config),
            ["http_bridge_probe"] = ProbeUefnHttpVerificationBridge(TimeSpan.FromMilliseconds(500)),
            ["bridge_callback_policy"] = BuildUefnBridgeCallbackPolicy(ResolveUefnEditorExe(config)),
            ["revision_control_ignore"] = revisionControlIgnore,
            ["timeout_seconds"] = effectiveTimeoutSeconds,
            ["min_wait_seconds"] = minWaitSeconds,
            ["min_wait_seconds_policy"] = DescribeUefnBridgeMinWaitSeconds(effectiveTimeoutSeconds, minWaitSeconds),
            ["activation_source_expected"] = "manual_console_or_project_startup",
            ["quit_editor_after_verify"] = false,
            ["python_syntax_status"] = PythonSyntaxChecksPassed(syntaxChecks) ? "passed" : "failed",
            ["python_syntax_checks"] = syntaxChecks
        };
        SaveJson(pendingPath, pending);
        return pendingPath;
    }

    private static string EnsureUefnStartupVerificationBridge(JsonObject config)
    {
        var contentPath = (string?)config["uefnContentPath"] ?? throw new InvalidOperationException("config.uefnContentPath is missing");
        var pythonDir = Path.Combine(contentPath, "Python");
        Directory.CreateDirectory(pythonDir);

        var packageDir = Path.Combine(pythonDir, "codex_uefn_verify");
        Directory.CreateDirectory(packageDir);
        var packageInitPath = Path.Combine(packageDir, "__init__.py");
        WriteTextIfChanged(packageInitPath, BuildUefnBridgePackageInitPython());

        var bridgeModulePath = Path.Combine(pythonDir, "codex_uefn_verify_bridge.py");
        WriteTextIfChanged(bridgeModulePath, BuildUefnStartupBridgeModulePython());

        var activationProbePath = Path.Combine(pythonDir, "codex_uefn_python_probe.py");
        WriteTextIfChanged(activationProbePath, BuildUefnPythonActivationProbeScriptPython());

        var startupScriptPath = Path.Combine(pythonDir, "codex_uefn_verify_startup.py");
        WriteTextIfChanged(startupScriptPath, BuildUefnStartupScriptPython());

        var manualScriptPath = Path.Combine(pythonDir, "codex_uefn_verify_manual.py");
        WriteTextIfChanged(manualScriptPath, BuildUefnManualBridgeScriptPython());

        var httpBridgeScriptPath = Path.Combine(pythonDir, "codex_uefn_verify_http_bridge.py");
        WriteTextIfChanged(httpBridgeScriptPath, BuildUefnHttpBridgePython());

        var initPath = Path.Combine(pythonDir, "init_unreal.py");
        var block = BuildUefnStartupInitBlock();
        if (!File.Exists(initPath))
        {
            WriteTextIfChanged(initPath, block);
            WriteUefnBridgeConfigStamp(config);
            return bridgeModulePath;
        }

        var existing = File.ReadAllText(initPath, Encoding.UTF8);
        const string beginMarker = "# <codex-uefn-verify-bridge>";
        const string endMarker = "# </codex-uefn-verify-bridge>";
        var begin = existing.IndexOf(beginMarker, StringComparison.Ordinal);
        var end = begin >= 0 ? existing.IndexOf(endMarker, begin, StringComparison.Ordinal) : -1;
        string updated;
        if (begin >= 0 && end >= begin)
        {
            updated = existing[..begin] + block + existing[(end + endMarker.Length)..];
        }
        else
        {
            updated = existing.TrimEnd() + Environment.NewLine + Environment.NewLine + block;
        }
        if (!string.Equals(existing, updated, StringComparison.Ordinal))
        {
            WriteTextIfChanged(initPath, updated);
        }
        WriteUefnBridgeConfigStamp(config);
        return bridgeModulePath;
    }

    private static void WriteTextIfChanged(string path, string text)
    {
        if (File.Exists(path) && string.Equals(File.ReadAllText(path, Encoding.UTF8), text, StringComparison.Ordinal))
        {
            return;
        }
        File.WriteAllText(path, text, Encoding.UTF8);
    }

    private static string BuildUefnPythonActivationProbeScriptPython()
    {
        return """
import json
import os
import platform
import sys
import time
import traceback


def _utc_now():
    return time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime())


def _script_dir():
    try:
        return os.path.dirname(os.path.abspath(__file__))
    except Exception:
        return os.getcwd()


def _status_path():
    return os.path.join(_script_dir(), "codex_uefn_python_probe_status.json")


def _json_default(value):
    try:
        return str(value)
    except Exception:
        return "<unserializable>"


def _write_status(event, status="observed", details=None):
    payload = {
        "schemaVersion": "1.0.0",
        "tool": "CodexUefnTools.Cli",
        "status": status,
        "event": event,
        "updated_utc": _utc_now(),
        "script": os.path.abspath(__file__),
        "script_dir": _script_dir(),
        "pid": os.getpid(),
        "cwd": os.getcwd(),
        "python_version": sys.version,
        "python_executable": sys.executable,
        "platform": platform.platform(),
        "sys_path_head": list(sys.path[:8]),
        "is_full_package_load_verification": False,
    }
    if details is not None:
        payload["details"] = details
    with open(_status_path(), "w", encoding="utf-8") as handle:
        json.dump(payload, handle, indent=2, sort_keys=True, default=_json_default)
    return payload


def _safe_unreal_path_call(unreal_module, name):
    try:
        paths = getattr(unreal_module, "Paths", None)
        if paths is None:
            return {"status": "missing_paths_type"}
        func = getattr(paths, name, None)
        if not callable(func):
            return {"status": "missing_function"}
        return {"status": "passed", "value": func()}
    except Exception as exc:
        return {"status": "failed", "error": "%s: %s" % (type(exc).__name__, exc)}


_write_status("probe_script_entered")
try:
    details = {
        "activation_surface": "minimal_python_probe",
        "unreal_import_status": "not_attempted",
        "unreal_paths": {},
    }
    try:
        import unreal
        details["unreal_import_status"] = "available"
        details["unreal_module_file"] = getattr(unreal, "__file__", "")
        try:
            unreal.log("[CodexUefnTools] codex_uefn_python_probe.py entered")
        except Exception as log_exc:
            details["unreal_log_status"] = "failed: %s" % log_exc
        for path_name in ("project_dir", "project_content_dir", "project_saved_dir"):
            details["unreal_paths"][path_name] = _safe_unreal_path_call(unreal, path_name)
    except Exception as import_exc:
        details["unreal_import_status"] = "failed"
        details["unreal_import_error"] = "%s: %s" % (type(import_exc).__name__, import_exc)
        details["unreal_import_traceback"] = traceback.format_exc()
    final_status = "passed" if details.get("unreal_import_status") == "available" else "partial"
    _write_status("probe_completed", final_status, details)
except Exception as exc:
    try:
        _write_status("probe_exception", "failed", {
            "error": "%s: %s" % (type(exc).__name__, exc),
            "traceback": traceback.format_exc(),
        })
    except Exception:
        pass
    raise
""";
    }

    private static string BuildUefnStartupInitBlock()
    {
        return """
# <codex-uefn-verify-bridge>
import importlib as _codex_importlib
import json as _codex_json
import os as _codex_os
import runpy as _codex_runpy
import sys as _codex_sys
import time as _codex_time
import traceback as _codex_traceback


def _codex_status_path():
    try:
        return _codex_os.path.join(_codex_os.path.dirname(_codex_os.path.abspath(__file__)), "codex_uefn_verify_bridge_status.json")
    except Exception:
        return "codex_uefn_verify_bridge_status.json"


def _codex_write_status(event, extra=None):
    try:
        payload = {
            "schemaVersion": "1.0.0",
            "tool": "CodexUefnTools.Cli",
            "status": "observed",
            "event": event,
            "updated_utc": _codex_time.strftime("%Y-%m-%dT%H:%M:%SZ", _codex_time.gmtime()),
            "script": "init_unreal.py",
        }
        if extra:
            payload["extra"] = extra
        with open(_codex_status_path(), "w", encoding="utf-8") as handle:
            _codex_json.dump(payload, handle, indent=2, sort_keys=True)
    except Exception:
        pass


def _codex_load_registered_packages(python_dir, skipped_names=None, unreal_module=None):
    skipped_names = set(skipped_names or [])
    loaded = []
    skipped = []
    failed = []
    try:
        entries = sorted(_codex_os.listdir(python_dir))
    except Exception as _codex_list_exc:
        return {
            "loaded": loaded,
            "skipped": skipped,
            "failed": [{"package": "<listdir>", "message": str(_codex_list_exc)}],
        }
    for _codex_name in entries:
        if _codex_name.startswith(".") or _codex_name.startswith("__"):
            continue
        _codex_pkg_path = _codex_os.path.join(python_dir, _codex_name)
        if not _codex_os.path.isdir(_codex_pkg_path):
            continue
        if not _codex_os.path.exists(_codex_os.path.join(_codex_pkg_path, "__init__.py")):
            continue
        if _codex_name in skipped_names:
            skipped.append({"package": _codex_name, "reason": "reserved_for_explicit_codex_bootstrap"})
            continue
        try:
            _codex_mod = _codex_importlib.import_module(_codex_name)
            _codex_register = getattr(_codex_mod, "register", None)
            if callable(_codex_register):
                _codex_register()
                loaded.append(_codex_name)
            else:
                skipped.append({"package": _codex_name, "reason": "no_register_function"})
        except Exception as _codex_pkg_exc:
            failed.append({
                "package": _codex_name,
                "message": str(_codex_pkg_exc),
                "traceback": _codex_traceback.format_exc(),
            })
            if unreal_module:
                try:
                    unreal_module.log_error("[CodexUefnTools] Content/Python package loader failed for %s: %s" % (_codex_name, _codex_pkg_exc))
                except Exception:
                    pass
    return {"loaded": loaded, "skipped": skipped, "failed": failed}


def _codex_run_activation_probe():
    try:
        _codex_probe_path = _codex_os.path.join(_codex_os.path.dirname(_codex_os.path.abspath(__file__)), "codex_uefn_python_probe.py")
        if _codex_os.path.exists(_codex_probe_path):
            _codex_runpy.run_path(_codex_probe_path, run_name="__codex_uefn_python_probe__")
        else:
            _codex_write_status("activation_probe_missing", {"path": _codex_probe_path})
    except Exception as _codex_probe_exc:
        _codex_write_status("activation_probe_exception", {"message": str(_codex_probe_exc), "traceback": _codex_traceback.format_exc()})


_codex_write_status("init_unreal_entered")
try:
    _codex_run_activation_probe()
    _codex_dir = _codex_os.path.dirname(_codex_os.path.abspath(__file__))
    if _codex_dir and _codex_dir not in _codex_sys.path:
        _codex_sys.path.insert(0, _codex_dir)
    _codex_unreal = None
    try:
        import unreal as _codex_unreal_module
        _codex_unreal = _codex_unreal_module
        _codex_unreal_module.log("[CodexUefnTools] init_unreal.py entered")
    except Exception:
        pass
    _codex_os.environ["CODEX_UEFN_VERIFY_BRIDGE_ACTIVATION_SOURCE"] = "init_unreal"
    _codex_loader_status = _codex_load_registered_packages(_codex_dir, {"codex_uefn_verify"}, _codex_unreal)
    _codex_write_status("package_loader_completed", _codex_loader_status)
    try:
        import codex_uefn_verify_http_bridge as _codex_http_bridge
        _codex_http_bridge.start()
        _codex_write_status("http_bridge_started", _codex_http_bridge.status())
    except Exception as _codex_http_exc:
        _codex_write_status("http_bridge_exception", {"message": str(_codex_http_exc), "traceback": _codex_traceback.format_exc()})
    import codex_uefn_verify_bridge
    _codex_write_status("bridge_module_imported")
    codex_uefn_verify_bridge.bootstrap("init_unreal")
except Exception as _codex_exc:
    _codex_write_status("init_unreal_exception", {"message": str(_codex_exc), "traceback": _codex_traceback.format_exc()})
    _codex_traceback.print_exc()
# </codex-uefn-verify-bridge>
""";
    }

    private static string BuildUefnBridgePackageInitPython()
    {
        return """
import json as _codex_json
import os as _codex_os
import runpy as _codex_runpy
import sys as _codex_sys
import time as _codex_time
import traceback as _codex_traceback


def _codex_python_dir():
    return _codex_os.path.dirname(_codex_os.path.dirname(_codex_os.path.abspath(__file__)))


def _codex_status_path():
    try:
        return _codex_os.path.join(_codex_python_dir(), "codex_uefn_verify_bridge_status.json")
    except Exception:
        return "codex_uefn_verify_bridge_status.json"


def _codex_write_status(event, extra=None):
    try:
        payload = {
            "schemaVersion": "1.0.0",
            "tool": "CodexUefnTools.Cli",
            "status": "observed",
            "event": event,
            "updated_utc": _codex_time.strftime("%Y-%m-%dT%H:%M:%SZ", _codex_time.gmtime()),
            "script": "codex_uefn_verify/__init__.py",
        }
        if extra:
            payload["extra"] = extra
        with open(_codex_status_path(), "w", encoding="utf-8") as handle:
            _codex_json.dump(payload, handle, indent=2, sort_keys=True)
    except Exception:
        pass


def _codex_prepare_path():
    python_dir = _codex_python_dir()
    if python_dir and python_dir not in _codex_sys.path:
        _codex_sys.path.insert(0, python_dir)
    return python_dir


def _codex_run_activation_probe():
    try:
        _codex_probe_path = _codex_os.path.join(_codex_python_dir(), "codex_uefn_python_probe.py")
        if _codex_os.path.exists(_codex_probe_path):
            _codex_runpy.run_path(_codex_probe_path, run_name="__codex_uefn_python_probe__")
        else:
            _codex_write_status("activation_probe_missing", {"path": _codex_probe_path})
    except Exception as _codex_probe_exc:
        _codex_write_status("activation_probe_exception", {"message": str(_codex_probe_exc), "traceback": _codex_traceback.format_exc()})


def status():
    _codex_prepare_path()
    try:
        import codex_uefn_verify_http_bridge as _codex_http_bridge
        return _codex_http_bridge.status()
    except Exception as exc:
        return {"status": "failed", "error": str(exc), "traceback": _codex_traceback.format_exc()}


def start(source="package_register"):
    _codex_write_status("package_start_entered", {"source": source})
    try:
        _codex_prepare_path()
        _codex_run_activation_probe()
        _codex_os.environ["CODEX_UEFN_VERIFY_BRIDGE_ACTIVATION_SOURCE"] = str(source or "package_register")
        try:
            import unreal as _codex_unreal
            _codex_unreal.log("[CodexUefnTools] codex_uefn_verify package start entered")
        except Exception:
            pass
        import codex_uefn_verify_http_bridge as _codex_http_bridge
        http_status = _codex_http_bridge.start()
        _codex_write_status("package_http_bridge_started", http_status)
        import codex_uefn_verify_bridge
        _codex_write_status("package_bridge_module_imported")
        bridge_status = codex_uefn_verify_bridge.bootstrap(str(source or "package_register"))
        return {"status": "completed", "http_bridge": http_status, "bridge": bridge_status}
    except Exception as exc:
        details = {"message": str(exc), "traceback": _codex_traceback.format_exc()}
        _codex_write_status("package_start_exception", details)
        return {"status": "failed", "error": str(exc), "traceback": details["traceback"]}


def register():
    return start("package_register")

""";
    }

    private static string BuildUefnStartupScriptPython()
    {
        return """
import json as _codex_json
import os as _codex_os
import runpy as _codex_runpy
import sys as _codex_sys
import time as _codex_time
import traceback as _codex_traceback


def _codex_status_path():
    try:
        return _codex_os.path.join(_codex_os.path.dirname(_codex_os.path.abspath(__file__)), "codex_uefn_verify_bridge_status.json")
    except Exception:
        return "codex_uefn_verify_bridge_status.json"


def _codex_write_status(event, extra=None):
    try:
        payload = {
            "schemaVersion": "1.0.0",
            "tool": "CodexUefnTools.Cli",
            "status": "observed",
            "event": event,
            "updated_utc": _codex_time.strftime("%Y-%m-%dT%H:%M:%SZ", _codex_time.gmtime()),
            "script": "codex_uefn_verify_startup.py",
        }
        if extra:
            payload["extra"] = extra
        with open(_codex_status_path(), "w", encoding="utf-8") as handle:
            _codex_json.dump(payload, handle, indent=2, sort_keys=True)
    except Exception:
        pass


def _codex_run_activation_probe():
    try:
        _codex_probe_path = _codex_os.path.join(_codex_os.path.dirname(_codex_os.path.abspath(__file__)), "codex_uefn_python_probe.py")
        if _codex_os.path.exists(_codex_probe_path):
            _codex_runpy.run_path(_codex_probe_path, run_name="__codex_uefn_python_probe__")
        else:
            _codex_write_status("activation_probe_missing", {"path": _codex_probe_path})
    except Exception as _codex_probe_exc:
        _codex_write_status("activation_probe_exception", {"message": str(_codex_probe_exc), "traceback": _codex_traceback.format_exc()})


_codex_write_status("startup_script_entered")
try:
    _codex_run_activation_probe()
    _codex_dir = _codex_os.path.dirname(_codex_os.path.abspath(__file__))
    if _codex_dir and _codex_dir not in _codex_sys.path:
        _codex_sys.path.insert(0, _codex_dir)
    try:
        import unreal as _codex_unreal
        _codex_unreal.log("[CodexUefnTools] codex_uefn_verify_startup.py entered")
    except Exception:
        pass
    _codex_os.environ["CODEX_UEFN_VERIFY_BRIDGE_ACTIVATION_SOURCE"] = "startup_script"
    try:
        import codex_uefn_verify_http_bridge as _codex_http_bridge
        _codex_http_bridge.start()
        _codex_write_status("http_bridge_started", _codex_http_bridge.status())
    except Exception as _codex_http_exc:
        _codex_write_status("http_bridge_exception", {"message": str(_codex_http_exc), "traceback": _codex_traceback.format_exc()})
    import codex_uefn_verify_bridge
    _codex_write_status("bridge_module_imported")
    codex_uefn_verify_bridge.bootstrap("startup_script")
except Exception as _codex_exc:
    _codex_write_status("startup_script_exception", {"message": str(_codex_exc), "traceback": _codex_traceback.format_exc()})
    _codex_traceback.print_exc()
""";
    }

    private static string BuildUefnManualBridgeScriptPython()
    {
        return """
import json as _codex_json
import os as _codex_os
import runpy as _codex_runpy
import sys as _codex_sys
import time as _codex_time
import traceback as _codex_traceback


def _codex_status_path():
    try:
        return _codex_os.path.join(_codex_os.path.dirname(_codex_os.path.abspath(__file__)), "codex_uefn_verify_bridge_status.json")
    except Exception:
        return "codex_uefn_verify_bridge_status.json"


def _codex_write_status(event, extra=None):
    try:
        payload = {
            "schemaVersion": "1.0.0",
            "tool": "CodexUefnTools.Cli",
            "status": "observed",
            "event": event,
            "updated_utc": _codex_time.strftime("%Y-%m-%dT%H:%M:%SZ", _codex_time.gmtime()),
            "script": "codex_uefn_verify_manual.py",
        }
        if extra:
            payload["extra"] = extra
        with open(_codex_status_path(), "w", encoding="utf-8") as handle:
            _codex_json.dump(payload, handle, indent=2, sort_keys=True)
    except Exception:
        pass


def _codex_run_activation_probe():
    try:
        _codex_probe_path = _codex_os.path.join(_codex_os.path.dirname(_codex_os.path.abspath(__file__)), "codex_uefn_python_probe.py")
        if _codex_os.path.exists(_codex_probe_path):
            _codex_runpy.run_path(_codex_probe_path, run_name="__codex_uefn_python_probe__")
        else:
            _codex_write_status("activation_probe_missing", {"path": _codex_probe_path})
    except Exception as _codex_probe_exc:
        _codex_write_status("activation_probe_exception", {"message": str(_codex_probe_exc), "traceback": _codex_traceback.format_exc()})


_codex_write_status("manual_script_entered")
try:
    _codex_run_activation_probe()
    _codex_dir = _codex_os.path.dirname(_codex_os.path.abspath(__file__))
    if _codex_dir and _codex_dir not in _codex_sys.path:
        _codex_sys.path.insert(0, _codex_dir)
    _codex_os.environ["CODEX_UEFN_VERIFY_BRIDGE_ACTIVATION_SOURCE"] = "manual_console"
    try:
        import unreal as _codex_unreal
        _codex_unreal.log("[CodexUefnTools] codex_uefn_verify_manual.py entered")
    except Exception:
        pass
    try:
        import codex_uefn_verify_http_bridge as _codex_http_bridge
        _codex_http_bridge.start()
        _codex_write_status("http_bridge_started", _codex_http_bridge.status())
    except Exception as _codex_http_exc:
        _codex_write_status("http_bridge_exception", {"message": str(_codex_http_exc), "traceback": _codex_traceback.format_exc()})
    import codex_uefn_verify_bridge
    _codex_write_status("bridge_module_imported")
    codex_uefn_verify_bridge.bootstrap("manual_console")
except Exception as _codex_exc:
    _codex_write_status("manual_script_exception", {"message": str(_codex_exc), "traceback": _codex_traceback.format_exc()})
    _codex_traceback.print_exc()
""";
    }

    private static string BuildUefnHttpBridgePython()
    {
        return """
import json
import os
import runpy
import sys
import threading
import time
import traceback
from collections import deque
from http.server import BaseHTTPRequestHandler, HTTPServer

APP_NAME = "CodexUefnTools Verification Bridge"
DEFAULT_PORT = __DEFAULT_PORT__
MAX_PORT = __MAX_PORT__


def _env_int(name, default, minimum=1, maximum=128):
    try:
        raw = os.environ.get(name, "")
        value = int(str(raw).strip()) if str(raw).strip() else int(default)
    except Exception:
        value = int(default)
    value = max(int(minimum), value)
    if maximum is not None:
        value = min(int(maximum), value)
    return value


TICK_BATCH_LIMIT = _env_int("CODEX_UEFN_HTTP_TICK_BATCH_LIMIT", 1, 1, 16)
MAX_QUEUE_DEPTH = _env_int("CODEX_UEFN_HTTP_MAX_QUEUE_DEPTH", 16, TICK_BATCH_LIMIT, 128)

_STATE = {
    "server": None,
    "server_thread": None,
    "tick_handle": None,
    "tick_api": "",
    "port": 0,
    "started_utc": "",
    "command_count": 0,
    "completed_count": 0,
    "failed_count": 0,
    "last_error": "",
    "last_event": "",
    "current_job": None,
    "last_job": None,
}
_QUEUE = deque()
_LOCK = threading.Lock()


def _utc_now():
    return time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime())


def _script_dir():
    try:
        return os.path.dirname(os.path.abspath(__file__))
    except Exception:
        return os.getcwd()


def _status_path():
    return os.path.join(_script_dir(), "codex_uefn_verify_http_bridge_status.json")


def _json_default(value):
    try:
        return str(value)
    except Exception:
        return "<unserializable>"


def _write_json(path, payload):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8") as handle:
        json.dump(payload, handle, indent=2, sort_keys=True, default=_json_default)


def _log(message, level="log"):
    text = "[CodexUefnTools HTTP Bridge] " + str(message)
    try:
        import unreal
        if level == "error" and hasattr(unreal, "log_error"):
            unreal.log_error(text)
        elif level == "warning" and hasattr(unreal, "log_warning"):
            unreal.log_warning(text)
        else:
            unreal.log(text)
    except Exception:
        print(text, flush=True)


def _status_payload(event=None, extra=None):
    with _LOCK:
        queue_depth = len(_QUEUE)
        current_job = dict(_STATE.get("current_job") or {})
        active_job_count = 1 if current_job else 0
        last_job = dict(_STATE.get("last_job") or {})
        payload = {
            "schemaVersion": "1.0.0",
            "app": APP_NAME,
            "tool": "CodexUefnTools.Cli",
            "status": "running" if _STATE.get("server") is not None else "stopped",
            "event": event or _STATE.get("last_event") or "status",
            "updated_utc": _utc_now(),
            "started_utc": _STATE.get("started_utc", ""),
            "pid": os.getpid(),
            "port": _STATE.get("port", 0),
            "url": ("http://127.0.0.1:%s" % _STATE.get("port")) if _STATE.get("port") else "",
            "script": os.path.abspath(__file__),
            "script_dir": _script_dir(),
            "queue_depth": queue_depth,
            "active_job_count": active_job_count,
            "effective_queue_depth": queue_depth + active_job_count,
            "max_queue_depth": MAX_QUEUE_DEPTH,
            "tick_batch_limit": TICK_BATCH_LIMIT,
            "backpressure_policy": "http_503_when_active_plus_queued_jobs_reaches_max_queue_depth",
            "command_count": _STATE.get("command_count", 0),
            "completed_count": _STATE.get("completed_count", 0),
            "failed_count": _STATE.get("failed_count", 0),
            "tick_api": _STATE.get("tick_api", ""),
            "last_error": _STATE.get("last_error", ""),
            "current_job": current_job,
            "last_job": last_job,
        }
    if extra:
        payload["extra"] = extra
    return payload


def _write_status(event, extra=None):
    with _LOCK:
        _STATE["last_event"] = event
    try:
        _write_json(_status_path(), _status_payload(event, extra))
    except Exception:
        pass


def _write_failure_report(report_path, code, message, bridge=None):
    if not report_path:
        return
    if os.path.exists(report_path):
        return
    report = {
        "schemaVersion": "1.0.0",
        "tool": "CodexUefnTools.Cli",
        "runtime": "uefn_editor_python_http_bridge",
        "status": "failed",
        "asset_checks": [],
        "file_checks": [],
        "issues": [
            {
                "severity": "error",
                "code": code,
                "message": message,
            }
        ],
        "bridge": bridge or {},
    }
    _write_json(report_path, report)


def _read_report_status(report_path):
    try:
        with open(report_path, "r", encoding="utf-8") as handle:
            report = json.load(handle)
        return str(report.get("status", ""))
    except Exception:
        return ""


def _make_job(payload):
    job_id = str(payload.get("request_id") or payload.get("job_id") or ("job-" + str(int(time.time() * 1000))))
    verifier_script = str(payload.get("verifier_script") or "")
    report_path = str(payload.get("report_path") or "")
    request_path = str(payload.get("request_path") or "")
    timeout_seconds = int(payload.get("timeout_seconds") or 1200)
    return {
        "job_id": job_id,
        "status": "queued",
        "queued_utc": _utc_now(),
        "request_path": request_path,
        "verifier_script": verifier_script,
        "report_path": report_path,
        "timeout_seconds": timeout_seconds,
    }


def _publish_job_environment(job):
    values = {
        "CODEX_UEFN_VERIFY_REQUEST": job.get("request_path", ""),
        "CODEX_UEFN_VERIFY_SCRIPT": job.get("verifier_script", ""),
        "CODEX_UEFN_VERIFY_REPORT": job.get("report_path", ""),
        "CODEX_UEFN_VERIFY_RUNTIME": "uefn_editor_python_http_bridge",
        "CODEX_UEFN_VERIFY_BRIDGE": "live_editor_http_tick_bridge",
        "CODEX_UEFN_VERIFY_ID": job.get("job_id", ""),
        "CODEX_UEFN_VERIFY_BRIDGE_ACTIVATION_SOURCE": "http_bridge",
    }
    for name, value in values.items():
        if value:
            os.environ[name] = str(value)


def _finish_job(job, status, error=None):
    job["status"] = status
    job["completed_utc"] = _utc_now()
    if error:
        job["error"] = error
    with _LOCK:
        _STATE["current_job"] = None
        _STATE["last_job"] = dict(job)
        if status == "completed":
            _STATE["completed_count"] = int(_STATE.get("completed_count", 0)) + 1
        else:
            _STATE["failed_count"] = int(_STATE.get("failed_count", 0)) + 1
            _STATE["last_error"] = error or status


def _run_job(job):
    verifier_script = job.get("verifier_script", "")
    report_path = job.get("report_path", "")
    job["status"] = "running"
    job["started_utc"] = _utc_now()
    with _LOCK:
        _STATE["current_job"] = dict(job)
    _write_status("job_started", {"job": job})

    try:
        if not verifier_script or not os.path.exists(verifier_script):
            raise RuntimeError("verification script not found: " + str(verifier_script))
        if not report_path:
            raise RuntimeError("report_path is required")
        _publish_job_environment(job)
        runpy.run_path(verifier_script, run_name="__main__")
        if not os.path.exists(report_path):
            raise RuntimeError("verification script completed without writing report: " + str(report_path))
        report_status = _read_report_status(report_path)
        job["report_status"] = report_status
        _finish_job(job, "completed" if report_status.lower() == "passed" else "failed")
        _write_status("job_completed", {"job": job, "report_status": report_status})
    except Exception as exc:
        message = str(exc)
        trace = traceback.format_exc()
        _write_failure_report(
            report_path,
            "uefn.http_bridge_verification_exception",
            message,
            {
                "job": job,
                "traceback": trace,
                "status_path": _status_path(),
            },
        )
        _finish_job(job, "failed", message)
        _write_status("job_failed", {"job": job, "message": message, "traceback": trace})


def _tick(delta_time):
    processed = 0
    while processed < TICK_BATCH_LIMIT:
        job = None
        with _LOCK:
            if _STATE.get("current_job") is None and _QUEUE:
                job = _QUEUE.popleft()
                _STATE["current_job"] = dict(job)
        if job is None:
            break
        _run_job(job)
        processed += 1
    return True


def _register_tick_callback():
    import unreal
    if hasattr(unreal, "register_slate_pre_tick_callback"):
        _STATE["tick_api"] = "register_slate_pre_tick_callback"
        return unreal.register_slate_pre_tick_callback(_tick)
    if hasattr(unreal, "register_slate_post_tick_callback"):
        _STATE["tick_api"] = "register_slate_post_tick_callback"
        return unreal.register_slate_post_tick_callback(_tick)
    if hasattr(unreal, "register_ticker_callback"):
        _STATE["tick_api"] = "register_ticker_callback"
        return unreal.register_ticker_callback(_tick, 0.1)
    raise RuntimeError("UEFN Python does not expose a Slate or ticker callback API")


def _find_free_port():
    import socket
    for port in range(DEFAULT_PORT, MAX_PORT + 1):
        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        try:
            sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
            sock.bind(("127.0.0.1", port))
            return port
        except OSError:
            continue
        finally:
            try:
                sock.close()
            except Exception:
                pass
    raise RuntimeError("No free port in %s-%s" % (DEFAULT_PORT, MAX_PORT))


def _send(handler, status_code, payload):
    data = json.dumps(payload, sort_keys=True, default=_json_default).encode("utf-8")
    handler.send_response(status_code)
    handler.send_header("Content-Type", "application/json")
    handler.send_header("Content-Length", str(len(data)))
    handler.end_headers()
    handler.wfile.write(data)


class _Handler(BaseHTTPRequestHandler):
    def log_message(self, fmt, *args):
        return

    def do_GET(self):
        _send(self, 200, _status_payload("http_get"))

    def do_POST(self):
        try:
            length = int(self.headers.get("Content-Length", "0") or "0")
            raw = self.rfile.read(length) if length > 0 else b"{}"
            payload = json.loads(raw.decode("utf-8") or "{}")
            command = str(payload.get("command") or payload.get("cmd") or "status").lower()
            if command in ("status", "ping"):
                _send(self, 200, _status_payload("http_status"))
                return
            if command in ("verify", "verify_async", "run_verifier"):
                job = _make_job(payload)
                rejection = None
                with _LOCK:
                    active_job_count = 1 if _STATE.get("current_job") is not None else 0
                    effective_queue_depth = len(_QUEUE) + active_job_count
                    if effective_queue_depth >= MAX_QUEUE_DEPTH:
                        _STATE["last_error"] = "verification queue saturated"
                        rejection = {
                            "status": "failed",
                            "code": "uefn.http_bridge_queue_saturated",
                            "error": "verification queue saturated",
                            "max_queue_depth": MAX_QUEUE_DEPTH,
                            "queue_depth": len(_QUEUE),
                            "active_job_count": active_job_count,
                            "effective_queue_depth": effective_queue_depth,
                            "tick_batch_limit": TICK_BATCH_LIMIT,
                            "job": job,
                        }
                    else:
                        _QUEUE.append(job)
                        _STATE["command_count"] = int(_STATE.get("command_count", 0)) + 1
                if rejection is not None:
                    _write_status("job_rejected_queue_saturated", rejection)
                    _send(self, 503, rejection)
                    return
                _write_status("job_queued", {"job": job})
                _send(self, 202, {"status": "accepted", "job": job, "bridge": _status_payload("job_queued")})
                return
            _send(self, 400, {"status": "failed", "error": "unknown command: " + command})
        except Exception as exc:
            trace = traceback.format_exc()
            with _LOCK:
                _STATE["last_error"] = str(exc)
            _write_status("http_post_exception", {"message": str(exc), "traceback": trace})
            _send(self, 500, {"status": "failed", "error": str(exc), "traceback": trace})


def status():
    payload = _status_payload("status")
    _write_status("status")
    return payload


def start(port=0):
    already_running = False
    with _LOCK:
        already_running = _STATE.get("server") is not None
    if already_running:
        payload = _status_payload("already_running")
        _write_status("already_running")
        return payload

    if _script_dir() not in sys.path:
        sys.path.insert(0, _script_dir())

    chosen_port = int(port or 0)
    if chosen_port <= 0:
        chosen_port = _find_free_port()

    server = HTTPServer(("127.0.0.1", chosen_port), _Handler)
    thread = threading.Thread(target=server.serve_forever, daemon=True)
    tick_handle = _register_tick_callback()
    with _LOCK:
        _STATE["server"] = server
        _STATE["server_thread"] = thread
        _STATE["tick_handle"] = tick_handle
        _STATE["port"] = chosen_port
        _STATE["started_utc"] = _utc_now()
        _STATE["last_error"] = ""
    thread.start()
    _log("listener started on http://127.0.0.1:%s using %s; tick_batch_limit=%s max_queue_depth=%s" % (chosen_port, _STATE.get("tick_api", ""), TICK_BATCH_LIMIT, MAX_QUEUE_DEPTH))
    _write_status("started", {"port": chosen_port, "tick_batch_limit": TICK_BATCH_LIMIT, "max_queue_depth": MAX_QUEUE_DEPTH})
    return _status_payload("started")


def register():
    return start()


if __name__ == "__main__":
    print(json.dumps(start(), sort_keys=True, default=_json_default), flush=True)
""".Replace("__DEFAULT_PORT__", UefnHttpVerificationBridgeDefaultPort.ToString(CultureInfo.InvariantCulture))
            .Replace("__MAX_PORT__", UefnHttpVerificationBridgeMaxPort.ToString(CultureInfo.InvariantCulture));
    }

    private static string BuildUefnStartupBridgeModulePython()
    {
        return """
import json
import os
import runpy
import time
import traceback

_STATE = {
    "handle": None,
    "callback": None,
    "callback_api": "",
    "callback_interval_seconds": 1.0,
    "started": 0.0,
    "ran": False,
    "last_error": "",
    "active": None,
}


def _env(name, default=""):
    return os.environ.get(name, default)


def _int_value(value, default):
    try:
        return int(value)
    except Exception:
        return default


def _int_setting(active, key, env_name, default):
    value = _env(env_name, "")
    if value:
        return _int_value(value, default)
    return _int_value((active or {}).get(key, default), default)


def _bool_value(value, default=False):
    if isinstance(value, bool):
        return value
    if value is None:
        return default
    return str(value).strip().lower() in ("1", "true", "yes", "on")


def _pending_path():
    try:
        return os.path.join(os.path.dirname(os.path.abspath(__file__)), "codex_uefn_verify_pending.json")
    except Exception:
        return "codex_uefn_verify_pending.json"


def _status_path():
    try:
        return os.path.join(os.path.dirname(os.path.abspath(__file__)), "codex_uefn_verify_bridge_status.json")
    except Exception:
        return "codex_uefn_verify_bridge_status.json"


def _utc_now():
    return time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime())


def _active_summary(active):
    active = active or {}
    return {
        "source": active.get("source", ""),
        "activation_source": active.get("activation_source", ""),
        "request_id": active.get("request_id", ""),
        "request_path": active.get("request_path", ""),
        "verifier_script": active.get("verifier_script", ""),
        "report_path": active.get("report_path", ""),
        "runtime": active.get("runtime", ""),
        "bridge_mode": active.get("bridge_mode", ""),
        "timeout_seconds": active.get("timeout_seconds", ""),
        "min_wait_seconds": active.get("min_wait_seconds", ""),
        "pending_path": active.get("_pending_path", ""),
    }


def _write_bridge_status(event, active=None, extra=None):
    try:
        payload = {
            "schemaVersion": "1.0.0",
            "tool": "CodexUefnTools.Cli",
            "status": "observed",
            "event": event,
            "updated_utc": _utc_now(),
            "process_id": os.getpid(),
            "script_dir": os.path.dirname(os.path.abspath(__file__)),
            "pending_path": _pending_path(),
            "last_error": _STATE.get("last_error", ""),
            "ran": bool(_STATE.get("ran", False)),
            "active": _active_summary(active or _STATE.get("active")),
        }
        if extra:
            payload["extra"] = extra
        with open(_status_path(), "w", encoding="utf-8") as handle:
            json.dump(payload, handle, indent=2, sort_keys=True)
    except Exception:
        pass


def _load_pending():
    path = _pending_path()
    if not os.path.exists(path):
        return None
    try:
        with open(path, "r", encoding="utf-8") as handle:
            pending = json.load(handle)
    except Exception as exc:
        _STATE["last_error"] = "pending read failed: " + str(exc)
        _write_bridge_status("pending_read_failed", None, {"message": str(exc)})
        return None
    status = str(pending.get("status", "")).strip().lower()
    if status not in ("queued", "pending", "retry", "running"):
        return None
    if not pending.get("verifier_script") or not pending.get("report_path"):
        _STATE["last_error"] = "pending verifier request is missing verifier_script or report_path"
        _write_bridge_status("pending_invalid", pending, {"message": _STATE["last_error"]})
        return None
    pending["_pending_path"] = path
    pending["source"] = "pending_file"
    return pending


def _active_config():
    script = _env("CODEX_UEFN_VERIFY_SCRIPT", "")
    report = _env("CODEX_UEFN_VERIFY_REPORT", "")
    activation_source = _env("CODEX_UEFN_VERIFY_BRIDGE_ACTIVATION_SOURCE", "")
    if script and report:
        return {
            "source": "environment",
            "activation_source": activation_source or "process_environment",
            "request_path": _env("CODEX_UEFN_VERIFY_REQUEST", ""),
            "verifier_script": script,
            "report_path": report,
            "request_id": _env("CODEX_UEFN_VERIFY_ID", ""),
            "runtime": _env("CODEX_UEFN_VERIFY_RUNTIME", "uefn_editor_python_startup_bridge"),
            "bridge_mode": _env("CODEX_UEFN_VERIFY_BRIDGE", "project_startup_init_unreal_ue_pythonpath"),
            "timeout_seconds": _int_setting({}, "timeout_seconds", "CODEX_UEFN_VERIFY_TIMEOUT_SECONDS", 1200),
            "min_wait_seconds": _int_setting({}, "min_wait_seconds", "CODEX_UEFN_VERIFY_MIN_WAIT_SECONDS", 30),
            "quit_editor_after_verify": True,
        }
    pending = _load_pending() or {}
    if pending:
        pending["activation_source"] = activation_source or pending.get("activation_source") or pending.get("source") or "pending_file"
    return pending


def _mark_pending(active, status, extra=None):
    if not active or active.get("source") != "pending_file":
        return
    path = active.get("_pending_path") or _pending_path()
    try:
        current = {}
        if os.path.exists(path):
            with open(path, "r", encoding="utf-8") as handle:
                current = json.load(handle)
        current["status"] = status
        current["updated_utc"] = time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime())
        if status in ("completed", "failed"):
            current["completed_utc"] = current["updated_utc"]
        if extra:
            current["last_result"] = extra
        with open(path, "w", encoding="utf-8") as handle:
            json.dump(current, handle, indent=2, sort_keys=True)
        _write_bridge_status("pending_marked_" + status, active, {"last_result": extra or {}})
    except Exception as exc:
        _STATE["last_error"] = "pending update failed: " + str(exc)
        _write_bridge_status("pending_update_failed", active, {"message": str(exc)})


def _write_failure_report(code, message, active=None, extra=None):
    active = active or _active_config()
    report_path = active.get("report_path") or _env("CODEX_UEFN_VERIFY_REPORT")
    if not report_path:
        return
    os.makedirs(os.path.dirname(report_path), exist_ok=True)
    previous = None
    if os.path.exists(report_path):
        try:
            with open(report_path, "r", encoding="utf-8") as handle:
                existing = json.load(handle)
            previous = {
                "status": existing.get("status", ""),
                "runtime": existing.get("runtime", ""),
                "issue_count": len(existing.get("issues", []) or []),
            }
        except Exception as exc:
            previous = {
                "read_error": str(exc),
            }
    bridge = extra or {}
    bridge.setdefault("activation_source", active.get("activation_source") or os.environ.get("CODEX_UEFN_VERIFY_BRIDGE_ACTIVATION_SOURCE", ""))
    bridge.setdefault("active_source", active.get("source", ""))
    if previous is not None:
        bridge["previous_report"] = previous
    report = {
        "schemaVersion": "1.0.0",
        "tool": "CodexUefnTools.Cli",
        "runtime": active.get("runtime") or os.environ.get("CODEX_UEFN_VERIFY_RUNTIME", "uefn_editor_python_startup_bridge"),
        "status": "failed",
        "asset_checks": [],
        "file_checks": [],
        "issues": [
            {
                "severity": "error",
                "code": code,
                "message": message,
            }
        ],
        "bridge": bridge,
    }
    with open(report_path, "w", encoding="utf-8") as handle:
        json.dump(report, handle, indent=2, sort_keys=True)
    _write_bridge_status("failure_report_written", active, {"code": code, "message": message, "report_path": report_path})


def _request(active):
    request_path = (active or {}).get("request_path") or _env("CODEX_UEFN_VERIFY_REQUEST")
    if not request_path or not os.path.exists(request_path):
        return None
    with open(request_path, "r", encoding="utf-8") as handle:
        return json.load(handle)


def _normalize_fs_path(value):
    try:
        return os.path.abspath(str(value or "")).replace("\\", "/").rstrip("/")
    except Exception:
        return ""


def _path_is_under(path, root):
    path = _normalize_fs_path(path)
    root = _normalize_fs_path(root)
    if not path or not root:
        return False
    lower_path = path.lower()
    lower_root = root.lower()
    return lower_path == lower_root or lower_path.startswith(lower_root + "/")


def _project_root_visible(unreal, request):
    # Do not probe UEFN project roots with EditorAssetLibrary or AssetRegistry here.
    # Broad UEFN mount/root probes can freeze or crash pak-heavy projects.
    content_path = str((request or {}).get("uefn_content_path") or "")
    script_path = globals().get("__file__", "")
    active = _STATE.get("active") or {}
    pending_path = str(active.get("_pending_path") or os.environ.get("CODEX_UEFN_VERIFY_PENDING_FILE") or "")
    _STATE["project_root_probe_policy"] = "no_broad_mount_unreal_api_probes"
    if content_path and _path_is_under(script_path, content_path):
        _STATE["project_root_visible_reason"] = "startup_bridge_script_under_expected_content"
        return True
    if content_path and _path_is_under(pending_path, content_path):
        _STATE["project_root_visible_reason"] = "pending_file_under_expected_content"
        return True
    if content_path and os.path.isdir(content_path):
        _STATE["project_root_visible_reason"] = "expected_content_directory_exists"
        return True
    return False


def _asset_registry_loading(unreal):
    try:
        registry = unreal.AssetRegistryHelpers.get_asset_registry()
        return bool(registry.is_loading_assets())
    except Exception as exc:
        _STATE["last_error"] = str(exc)
        return False


def _ready_to_verify(unreal, elapsed, active, request):
    min_wait = _int_setting(active, "min_wait_seconds", "CODEX_UEFN_VERIFY_MIN_WAIT_SECONDS", 30)
    timeout_seconds = _int_setting(active, "timeout_seconds", "CODEX_UEFN_VERIFY_TIMEOUT_SECONDS", 1200)
    mount_wait = min(180, max(60, timeout_seconds // 4))
    if timeout_seconds > 0:
        ready_bound = max(0, timeout_seconds - 5)
        min_wait = min(min_wait, ready_bound)
        mount_wait = min(mount_wait, ready_bound)
    registry_wait = max(mount_wait, min_wait + 90)
    if timeout_seconds > 0:
        registry_wait = min(registry_wait, max(0, timeout_seconds - 5))
    if elapsed < min_wait:
        return False
    if request is None:
        return False
    if not _project_root_visible(unreal, request) and elapsed < mount_wait:
        return False
    if _asset_registry_loading(unreal) and elapsed < registry_wait:
        return False
    return True


def _request_editor_quit(unreal, active):
    if not _bool_value((active or {}).get("quit_editor_after_verify"), False):
        return
    try:
        unreal.SystemLibrary.quit_editor()
        return
    except Exception:
        pass
    try:
        unreal.SystemLibrary.execute_console_command(None, "QUIT_EDITOR")
    except Exception:
        pass


def _publish_active_environment(active):
    values = {
        "CODEX_UEFN_VERIFY_REQUEST": active.get("request_path", ""),
        "CODEX_UEFN_VERIFY_SCRIPT": active.get("verifier_script", ""),
        "CODEX_UEFN_VERIFY_REPORT": active.get("report_path", ""),
        "CODEX_UEFN_VERIFY_RUNTIME": active.get("runtime", "uefn_editor_python_startup_pending_bridge"),
        "CODEX_UEFN_VERIFY_BRIDGE": active.get("bridge_mode", "project_startup_pending_json_init_unreal"),
        "CODEX_UEFN_VERIFY_ID": active.get("request_id", ""),
        "CODEX_UEFN_VERIFY_PENDING_FILE": active.get("_pending_path", ""),
        "CODEX_UEFN_VERIFY_BRIDGE_ACTIVATION_SOURCE": active.get("activation_source", active.get("source", "")),
    }
    for name, value in values.items():
        if value:
            os.environ[name] = str(value)


def _report_status(report_path):
    try:
        with open(report_path, "r", encoding="utf-8") as handle:
            report = json.load(handle)
        return str(report.get("status", ""))
    except Exception:
        return ""


def _unregister_callback(unreal):
    handle = _STATE.get("handle")
    callback_api = _STATE.get("callback_api", "")
    if not handle:
        return
    try:
        if callback_api == "slate_pre_tick" and hasattr(unreal, "unregister_slate_pre_tick_callback"):
            unreal.unregister_slate_pre_tick_callback(handle)
        elif callback_api == "slate_post_tick" and hasattr(unreal, "unregister_slate_post_tick_callback"):
            unreal.unregister_slate_post_tick_callback(handle)
        elif callback_api == "ticker" and hasattr(unreal, "unregister_ticker_callback"):
            unreal.unregister_ticker_callback(handle)
    except Exception as exc:
        _STATE["last_error"] = "callback unregister failed: " + str(exc)
    finally:
        _STATE["handle"] = None
        _STATE["callback"] = None
        _STATE["callback_api"] = ""


def _register_callback(unreal, callback):
    if hasattr(unreal, "register_slate_pre_tick_callback"):
        _STATE["callback_api"] = "slate_pre_tick"
        _STATE["callback_interval_seconds"] = 0.0
        return unreal.register_slate_pre_tick_callback(callback)
    if hasattr(unreal, "register_ticker_callback"):
        _STATE["callback_api"] = "ticker"
        _STATE["callback_interval_seconds"] = 1.0
        return unreal.register_ticker_callback(callback, 1.0)
    if hasattr(unreal, "register_slate_post_tick_callback"):
        _STATE["callback_api"] = "slate_post_tick"
        _STATE["callback_interval_seconds"] = 0.0
        return unreal.register_slate_post_tick_callback(callback)
    raise RuntimeError("UEFN Python does not expose a supported tick callback registration API")


def _tick(delta_seconds):
    import unreal

    if _STATE["ran"]:
        _unregister_callback(unreal)
        return False

    active = _STATE.get("active") or _active_config()
    _STATE["active"] = active
    if not active:
        _STATE["ran"] = True
        _write_bridge_status("tick_no_active_request")
        _unregister_callback(unreal)
        return False

    started = _STATE["started"]
    elapsed = time.time() - started
    timeout_seconds = _int_setting(active, "timeout_seconds", "CODEX_UEFN_VERIFY_TIMEOUT_SECONDS", 1200)
    verifier_script = active.get("verifier_script", "")
    report_path = active.get("report_path", "")

    if elapsed > timeout_seconds:
        _STATE["ran"] = True
        _write_failure_report(
            "uefn.startup_bridge_timeout",
            "UEFN startup Python bridge timed out before the project became ready for verification",
            active,
            {
                "elapsed_seconds": elapsed,
                "last_error": _STATE.get("last_error", ""),
                "request_path": active.get("request_path", ""),
                "verifier_script": verifier_script,
            },
        )
        _mark_pending(active, "failed", {"code": "uefn.startup_bridge_timeout", "report_path": report_path})
        _request_editor_quit(unreal, active)
        _unregister_callback(unreal)
        return False

    request = _request(active)
    if not _ready_to_verify(unreal, elapsed, active, request):
        return True

    _STATE["ran"] = True
    try:
        if not verifier_script or not os.path.exists(verifier_script):
            raise RuntimeError("verification script not found: " + str(verifier_script))
        _publish_active_environment(active)
        _write_bridge_status(
            "verifier_starting",
            active,
            {
                "elapsed_seconds": elapsed,
                "request_path": active.get("request_path", ""),
                "verifier_script": verifier_script,
            },
        )
        _mark_pending(active, "running", {"started_utc": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime())})
        runpy.run_path(verifier_script, run_name="__main__")
        if not report_path or not os.path.exists(report_path):
            raise RuntimeError("verification script completed without writing report: " + str(report_path))
        status = _report_status(report_path)
        _mark_pending(active, "completed" if status.lower() == "passed" else "failed", {"report_status": status, "report_path": report_path})
        _write_bridge_status("verifier_completed", active, {"report_status": status, "report_path": report_path})
    except Exception as exc:
        _write_failure_report(
            "uefn.startup_bridge_exception",
            str(exc),
            active,
            {
                "traceback": traceback.format_exc(),
                "request_path": active.get("request_path", ""),
                "verifier_script": verifier_script,
            },
        )
        _mark_pending(active, "failed", {"code": "uefn.startup_bridge_exception", "message": str(exc), "report_path": report_path})
        _write_bridge_status("verifier_exception", active, {"message": str(exc), "report_path": report_path})
    finally:
        _request_editor_quit(unreal, active)
        _unregister_callback(unreal)
    return False


def bootstrap(activation_source=None):
    active = _active_config()
    if active:
        active["activation_source"] = activation_source or active.get("activation_source") or os.environ.get("CODEX_UEFN_VERIFY_BRIDGE_ACTIVATION_SOURCE", "") or active.get("source", "")
    if not active or not active.get("verifier_script") or not active.get("report_path"):
        _write_bridge_status("bootstrap_no_active_request", active)
        return
    try:
        import unreal
        _unregister_callback(unreal)
        _STATE["started"] = time.time()
        _STATE["active"] = active
        _STATE["ran"] = False
        _STATE["last_error"] = ""
        _STATE["callback"] = _tick
        _STATE["handle"] = _register_callback(unreal, _STATE["callback"])
        _write_bridge_status(
            "callback_registered",
            active,
            {
                "callback_api": _STATE.get("callback_api", ""),
                "callback_interval_seconds": _STATE.get("callback_interval_seconds", 0.0),
            },
        )
    except Exception as exc:
        _write_failure_report(
            "uefn.startup_bridge_bootstrap_failed",
            str(exc),
            active,
            {"traceback": traceback.format_exc()},
        )
        _mark_pending(active, "failed", {"code": "uefn.startup_bridge_bootstrap_failed", "message": str(exc)})
        _write_bridge_status("bootstrap_failed", active, {"message": str(exc)})
""";
    }

    private static void WriteUefnBridgeFailureReport(
        string reportPath,
        string code,
        string message,
        JsonObject? bridge = null,
        string runtime = "uefn_editor_python_startup_bridge")
    {
        var report = new JsonObject
        {
            ["schemaVersion"] = "1.0.0",
            ["tool"] = "CodexUefnTools.Cli",
            ["runtime"] = runtime,
            ["status"] = "failed",
            ["asset_checks"] = new JsonArray(),
            ["file_checks"] = new JsonArray(),
            ["issues"] = new JsonArray
            {
                new JsonObject
                {
                    ["severity"] = "error",
                    ["code"] = code,
                    ["message"] = message
                }
            },
            ["bridge"] = bridge ?? new JsonObject()
        };
        SaveJson(reportPath, report);
    }

    private static void TryKillProcessTree(Process process)
    {
        try
        {
            if (!process.HasExited)
            {
                process.Kill(entireProcessTree: true);
            }
        }
        catch
        {
            // Best effort cleanup for a verifier-launched editor process.
        }
    }

    private static JsonArray GetRunningProcessIdsByExecutableName(string executable)
    {
        var processName = Path.GetFileNameWithoutExtension(executable);
        var processIds = new JsonArray();
        if (string.IsNullOrWhiteSpace(processName))
        {
            return processIds;
        }

        try
        {
            foreach (var process in Process.GetProcessesByName(processName))
            {
                using (process)
                {
                    processIds.Add(process.Id);
                }
            }
        }
        catch
        {
            // Best effort preflight. If process enumeration fails, let the verifier launch and report its own result.
        }

        return processIds;
    }

    private static int RunUefnRemotePythonVerification(JsonObject config, string verifierScriptPath, string reportPath, IReadOnlyList<string> projectMounts, int timeoutSeconds)
    {
        var uefnProject = (string?)config["uefnProject"] ?? throw new InvalidOperationException("config.uefnProject is missing");
        var uefnExe = ResolveUefnEditorExe(config);
        var uefnPython = ResolveUefnPythonExe(config);
        var remoteExecutionPath = ResolveUefnRemoteExecutionPath(config);
        var id = Path.GetFileNameWithoutExtension(verifierScriptPath).Replace("VerifyUefn-", "", StringComparison.OrdinalIgnoreCase);
        var bridgeScriptPath = Path.Combine(StateRoot(), "scripts", $"VerifyUefnRemote-{id}.py");
        var uefnProcessLogPath = Path.Combine(StateRoot(), "logs", $"VerifyUefnRemote-UefnProcess-{id}.log");
        var markers = projectMounts
            .Concat([Path.GetFileNameWithoutExtension(uefnProject), uefnProject])
            .Where(x => !string.IsNullOrWhiteSpace(x))
            .Distinct(StringComparer.OrdinalIgnoreCase)
            .ToList();

        File.WriteAllText(
            bridgeScriptPath,
            BuildUefnRemoteVerificationBridgePython(
                uefnExe,
                uefnProject,
                remoteExecutionPath,
                verifierScriptPath,
                reportPath,
                uefnProcessLogPath,
                markers,
                timeoutSeconds),
            Encoding.UTF8);

        Console.WriteLine($"UEFN bridge process log: {uefnProcessLogPath}");
        var processTimeout = timeoutSeconds > 0 ? timeoutSeconds + 90 : 0;
        return RunProcess(uefnPython, [bridgeScriptPath], WorkspaceRoot(), processTimeout);
    }

    private static string ResolveUefnPythonExe(JsonObject config)
    {
        var root = ResolveUefnInstallRoot(config);
        var python = Path.Combine(root, "Engine", "Binaries", "ThirdParty", "Python3", "Win64", "python.exe");
        if (File.Exists(python))
        {
            return python;
        }

        var engineRoot = (string?)config["engineRoot"];
        if (!string.IsNullOrWhiteSpace(engineRoot))
        {
            var fallback = Path.Combine(engineRoot, "Binaries", "ThirdParty", "Python3", "Win64", "python.exe");
            if (File.Exists(fallback))
            {
                return fallback;
            }
        }

        return "python";
    }

    private static string ResolveUefnRemoteExecutionPath(JsonObject config)
    {
        var root = ResolveUefnInstallRoot(config);
        var path = Path.Combine(root, "Engine", "Plugins", "Experimental", "PythonScriptPlugin", "Content", "Python", "remote_execution.py");
        if (File.Exists(path))
        {
            return path;
        }

        throw new InvalidOperationException($"UEFN Python remote_execution.py not found: {path}");
    }

    private static string ResolveUefnInstallRoot(JsonObject config)
    {
        var executable = ResolveUefnEditorExe(config);
        var dir = new DirectoryInfo(Path.GetDirectoryName(executable) ?? ".");
        while (dir is not null)
        {
            if (Directory.Exists(Path.Combine(dir.FullName, "Engine"))
                && Directory.Exists(Path.Combine(dir.FullName, "FortniteGame")))
            {
                return dir.FullName;
            }
            dir = dir.Parent;
        }

        throw new InvalidOperationException($"Unable to resolve UEFN install root from executable: {executable}");
    }

    private static List<string> BuildUefnProjectMounts(JsonObject config)
    {
        var projectPath = (string?)config["uefnProject"];
        var mounts = new List<string>();

        void AddMount(string? value)
        {
            if (string.IsNullOrWhiteSpace(value))
            {
                return;
            }

            var normalized = value.Trim().Trim('/');
            if (string.IsNullOrWhiteSpace(normalized))
            {
                return;
            }

            if (!mounts.Contains(normalized, StringComparer.OrdinalIgnoreCase))
            {
                mounts.Add(normalized);
            }
        }

        if (!string.IsNullOrWhiteSpace(projectPath))
        {
            AddMount(Path.GetFileNameWithoutExtension(projectPath));
        }

        if (!string.IsNullOrWhiteSpace(projectPath) && File.Exists(projectPath))
        {
            var project = JsonNode.Parse(File.ReadAllText(projectPath))?.AsObject();
            AddMount((string?)project?["title"]);
            AddMount((string?)project?["name"]);
            foreach (var plugin in ((project?["plugins"] as JsonArray) ?? []).OfType<JsonObject>())
            {
                if (plugin["bIsRoot"]?.GetValue<bool>() == true)
                {
                    AddMount((string?)plugin["name"]);
                }
            }
        }

        return mounts;
    }

    private static List<string> CompareEvidence(JsonObject before, JsonObject now)
    {
        var diffs = new List<string>();
        var beforeFiles = ((before["files"] as JsonArray) ?? []).OfType<JsonObject>().ToDictionary(x => (string?)x["destinationFile"] ?? Guid.NewGuid().ToString(), StringComparer.OrdinalIgnoreCase);
        foreach (var current in ((now["files"] as JsonArray) ?? []).OfType<JsonObject>())
        {
            var dest = (string?)current["destinationFile"] ?? "";
            if (!beforeFiles.TryGetValue(dest, out var original))
            {
                diffs.Add($"New destination entry: {dest}");
                continue;
            }
            foreach (var key in new[] { "sourceExists", "sourceSha256", "destinationInsideUefnContent", "destinationSha256", "destinationExists", "requiresExternalProvenance", "provenanceRecordPath", "provenanceRecordExists", "provenanceRecordSha256" })
            {
                if (!JsonNode.DeepEquals(original[key], current[key]))
                {
                    diffs.Add($"{key} changed for {dest}");
                }
            }
        }
        return diffs;
    }

    private static string CreateRollbackManifest(JsonObject packet, string uefnContentPath)
    {
        var packetId = (string?)packet["packetId"] ?? Guid.NewGuid().ToString("N");
        var root = Path.Combine(StateRoot(), "rollback", packetId);
        var snapshotRoot = Path.Combine(root, "snapshots");
        Directory.CreateDirectory(snapshotRoot);

        var entries = new JsonArray();
        foreach (var file in ((packet["hostEvidence"]?["files"] as JsonArray) ?? []).OfType<JsonObject>())
        {
            var dest = (string?)file["destinationFile"] ?? "";
            if (!IsUnder(dest, uefnContentPath))
            {
                throw new InvalidOperationException($"Refusing rollback snapshot outside UEFN Content: {dest}");
            }
            var existed = File.Exists(dest);
            string? snapshot = null;
            if (existed)
            {
                snapshot = Path.Combine(snapshotRoot, Sha256Text(dest) + Path.GetExtension(dest));
                File.Copy(dest, snapshot, overwrite: true);
            }

            entries.Add(new JsonObject
            {
                ["destinationFile"] = dest,
                ["existedBefore"] = existed,
                ["snapshotFile"] = snapshot,
                ["sha256Before"] = existed ? Sha256File(dest) : null
            });
        }

        var manifest = new JsonObject
        {
            ["schemaVersion"] = "1.0.0",
            ["packetId"] = packetId,
            ["createdUtc"] = DateTimeOffset.UtcNow.ToString("O"),
            ["uefnContentPath"] = uefnContentPath,
            ["entries"] = entries
        };
        var path = Path.Combine(root, "rollback.json");
        SaveJson(path, manifest);
        return path;
    }

    private static int Rollback(Dictionary<string, List<string>> options)
    {
        var manifestPath = ResolveRollbackPath(Get(options, "manifest") ?? Get(options, "rollback"));
        var manifest = JsonNode.Parse(File.ReadAllText(manifestPath))!.AsObject();
        var uefnContentPath = (string?)manifest["uefnContentPath"] ?? throw new InvalidOperationException("Rollback manifest missing uefnContentPath.");
        var failures = new JsonArray();
        foreach (var entry in ((manifest["entries"] as JsonArray) ?? []).OfType<JsonObject>())
        {
            var dest = (string?)entry["destinationFile"] ?? "";
            if (!IsUnder(dest, uefnContentPath))
            {
                throw new InvalidOperationException($"Refusing rollback outside UEFN Content: {dest}");
            }
            var existedBefore = (bool?)entry["existedBefore"] ?? false;
            var snapshot = (string?)entry["snapshotFile"];
            try
            {
                if (existedBefore)
                {
                    if (snapshot is null || !File.Exists(snapshot))
                    {
                        throw new InvalidOperationException($"Missing rollback snapshot for {dest}");
                    }
                    Directory.CreateDirectory(Path.GetDirectoryName(dest)!);
                    File.Copy(snapshot, dest, overwrite: true);
                }
                else if (File.Exists(dest))
                {
                    File.Delete(dest);
                }
            }
            catch (Exception ex) when (ex is IOException or UnauthorizedAccessException)
            {
                failures.Add(new JsonObject
                {
                    ["destinationFile"] = dest,
                    ["error"] = ex.Message,
                    ["likelyCause"] = "file_locked_or_permission_denied"
                });
            }
        }
        if (failures.Count > 0)
        {
            manifest["pendingRollbackUtc"] = DateTimeOffset.UtcNow.ToString("O");
            manifest["pendingFailures"] = failures;
            SaveJson(manifestPath, manifest);
            var failedDestinations = failures
                .OfType<JsonObject>()
                .Select(failure => (string?)failure["destinationFile"] ?? "(unknown destination)");
            Console.Error.WriteLine($"Rollback is pending for {failures.Count} locked or inaccessible file(s): {string.Join(", ", failedDestinations)}");
            Console.Error.WriteLine($"Updated rollback manifest: {manifestPath}");
            return 2;
        }
        Console.WriteLine($"Rolled back {manifestPath}");
        return 0;
    }

    private static int Quarantine(Dictionary<string, List<string>> options)
    {
        var subcommand = GetMany(options, "_").FirstOrDefault()?.ToLowerInvariant();
        if (subcommand != "add")
        {
            return Fail("Usage: quarantine add --file <path> [--source-url <url>] [--license <text>] [--attribution <text>]");
        }
        var file = Get(options, "file");
        if (file is null || !File.Exists(file))
        {
            return Fail($"Downloaded asset file not found: {file}");
        }
        var hash = Sha256File(file);
        var dir = Path.Combine(StateRoot(), "quarantine", hash);
        Directory.CreateDirectory(dir);
        var dest = Path.Combine(dir, Path.GetFileName(file));
        File.Copy(file, dest, overwrite: true);
        var meta = BuildQuarantineMetadata(file, dest, hash, options);
        CopyQuarantineSidecars(meta, dir);
        SaveJson(Path.Combine(dir, "metadata.json"), meta);
        Console.WriteLine(Path.Combine(dir, "metadata.json"));
        return 0;
    }

    private static JsonObject BuildQuarantineMetadata(string originalFile, string storedFile, string hash, Dictionary<string, List<string>> options)
    {
        var fullOriginal = Path.GetFullPath(originalFile);
        var fullStored = Path.GetFullPath(storedFile);
        var fileInfo = new FileInfo(originalFile);
        var extension = Path.GetExtension(originalFile).ToLowerInvariant();
        var typeInfo = ClassifyQuarantineFile(extension);
        var sourceUrl = Get(options, "source-url");
        var license = Get(options, "license") ?? "unknown";
        var attribution = Get(options, "attribution") ?? Get(options, "creator") ?? Get(options, "owner");
        var sourceKnown = !string.IsNullOrWhiteSpace(sourceUrl);
        var licenseKnown = IsKnownLicenseText(license);
        var signature = InspectFileSignature(originalFile);
        var dependencyInformation = InspectQuarantineDependencies(originalFile, extension);
        var riskFindings = BuildQuarantineRiskFindings(originalFile, extension, signature, typeInfo);
        var metadataIssues = new JsonArray();

        if (!sourceKnown)
        {
            metadataIssues.Add(new JsonObject
            {
                ["severity"] = "error",
                ["code"] = "quarantine.source_missing",
                ["message"] = "source URL or source identifier is required before import"
            });
        }
        if (!licenseKnown)
        {
            metadataIssues.Add(new JsonObject
            {
                ["severity"] = "error",
                ["code"] = "quarantine.license_unknown",
                ["message"] = "license text is required before import"
            });
        }
        if (!typeInfo.SupportedBySandboxImport)
        {
            metadataIssues.Add(new JsonObject
            {
                ["severity"] = "error",
                ["code"] = "quarantine.unsupported_type",
                ["message"] = $"file extension is not in the sandbox import allow-list: {extension}"
            });
        }

        var riskSeverity = riskFindings.OfType<JsonObject>().Any(x => string.Equals((string?)x["severity"], "error", StringComparison.OrdinalIgnoreCase))
            ? "blocked"
            : riskFindings.Count > 0 ? "warning" : "passed";
        var dependencyBlockingCount = (int?)dependencyInformation["blockingIssueCount"] ?? 0;
        var importEligible = sourceKnown
            && licenseKnown
            && typeInfo.SupportedBySandboxImport
            && riskSeverity != "blocked"
            && dependencyBlockingCount == 0;

        if (dependencyBlockingCount > 0)
        {
            metadataIssues.Add(new JsonObject
            {
                ["severity"] = "error",
                ["code"] = "quarantine.dependency_blocked",
                ["message"] = "dependency inspection found path traversal or another blocking sidecar reference"
            });
        }

        return new JsonObject
        {
            ["schemaVersion"] = "1.1.0",
            ["quarantineId"] = hash,
            ["originalFile"] = fullOriginal,
            ["storedFile"] = fullStored,
            ["sha256"] = hash,
            ["sizeBytes"] = fileInfo.Length,
            ["extension"] = extension,
            ["detectedType"] = typeInfo.DetectedType,
            ["fileFamily"] = typeInfo.Family,
            ["supportedBySandboxImport"] = typeInfo.SupportedBySandboxImport,
            ["recommendedImportMethod"] = typeInfo.ImportMethod,
            ["sourceUrl"] = sourceUrl,
            ["sourceKnown"] = sourceKnown,
            ["license"] = license,
            ["licenseKnown"] = licenseKnown,
            ["attribution"] = attribution,
            ["addedUtc"] = DateTimeOffset.UtcNow.ToString("O"),
            ["fileSignature"] = signature,
            ["dependencyInformation"] = dependencyInformation,
            ["riskSeverity"] = riskSeverity,
            ["riskFindings"] = riskFindings,
            ["metadataIssues"] = metadataIssues,
            ["importEligible"] = importEligible,
            ["exportEligible"] = false,
            ["exportEligibilityReason"] = "sandbox import, validation, dependency closure, approval packet, and rollback metadata are required first",
            ["status"] = importEligible ? "quarantined_import_eligible" : "quarantined_blocked"
        };
    }

    private static void CopyQuarantineSidecars(JsonObject metadata, string quarantineDirectory)
    {
        if (metadata["dependencyInformation"] is not JsonObject dependencyInformation
            || dependencyInformation["sidecarFiles"] is not JsonArray sidecars
            || sidecars.Count == 0)
        {
            return;
        }

        var sourceDirectory = (string?)dependencyInformation["sourceDirectory"];
        if (string.IsNullOrWhiteSpace(sourceDirectory))
        {
            dependencyInformation["storedSidecarCopyStatus"] = "failed";
            dependencyInformation["storedSidecarCopyFailureCount"] = sidecars.Count;
            AppendQuarantineMetadataIssue(
                metadata,
                "error",
                "quarantine.sidecar_source_directory_missing",
                "dependency sidecar source directory is missing from quarantine metadata");
            metadata["importEligible"] = false;
            metadata["status"] = "quarantined_blocked";
            return;
        }

        var fullSourceDirectory = Path.GetFullPath(sourceDirectory);
        var fullQuarantineDirectory = Path.GetFullPath(quarantineDirectory);
        var copiedCount = 0;
        var skippedCount = 0;
        var failureCount = 0;

        foreach (var sidecar in sidecars.OfType<JsonObject>())
        {
            sidecar.Remove("storedPath");
            sidecar.Remove("storedRelativePath");
            sidecar.Remove("storedExists");
            sidecar.Remove("storedSha256");
            sidecar.Remove("storedSizeBytes");
            sidecar.Remove("storedCopyStatus");

            if ((bool?)sidecar["exists"] != true)
            {
                ++skippedCount;
                sidecar["storedCopyStatus"] = "skipped_missing_source";
                continue;
            }

            if ((bool?)sidecar["outsideSourceDirectory"] == true)
            {
                ++skippedCount;
                sidecar["storedCopyStatus"] = "skipped_outside_source_directory";
                continue;
            }

            var sourcePath = (string?)sidecar["path"];
            if (string.IsNullOrWhiteSpace(sourcePath))
            {
                ++failureCount;
                sidecar["storedCopyStatus"] = "failed_missing_source_path";
                continue;
            }

            var fullSourcePath = Path.GetFullPath(sourcePath);
            if (!File.Exists(fullSourcePath))
            {
                ++failureCount;
                sidecar["storedCopyStatus"] = "failed_source_not_found";
                continue;
            }

            if (!IsPathWithinDirectory(fullSourcePath, fullSourceDirectory))
            {
                ++failureCount;
                sidecar["storedCopyStatus"] = "failed_source_outside_source_directory";
                continue;
            }

            var relativePath = Path.GetRelativePath(fullSourceDirectory, fullSourcePath);
            if (IsUnsafeRelativePath(relativePath))
            {
                ++failureCount;
                sidecar["storedCopyStatus"] = "failed_unsafe_relative_path";
                continue;
            }

            var storedPath = Path.GetFullPath(Path.Combine(fullQuarantineDirectory, relativePath));
            if (!IsPathWithinDirectory(storedPath, fullQuarantineDirectory))
            {
                ++failureCount;
                sidecar["storedCopyStatus"] = "failed_target_outside_quarantine";
                continue;
            }

            Directory.CreateDirectory(Path.GetDirectoryName(storedPath)!);
            File.Copy(fullSourcePath, storedPath, overwrite: true);
            var storedInfo = new FileInfo(storedPath);
            sidecar["storedPath"] = storedPath;
            sidecar["storedRelativePath"] = relativePath.Replace(Path.DirectorySeparatorChar, '/');
            sidecar["storedExists"] = true;
            sidecar["storedSha256"] = Sha256File(storedPath);
            sidecar["storedSizeBytes"] = storedInfo.Length;
            sidecar["storedCopyStatus"] = "copied";
            ++copiedCount;
        }

        dependencyInformation["storedSidecarCopyStatus"] = failureCount == 0 ? "passed" : "failed";
        dependencyInformation["storedSidecarCopyCount"] = copiedCount;
        dependencyInformation["storedSidecarSkipCount"] = skippedCount;
        dependencyInformation["storedSidecarCopyFailureCount"] = failureCount;

        if (failureCount > 0)
        {
            AppendQuarantineMetadataIssue(
                metadata,
                "error",
                "quarantine.sidecar_copy_failed",
                "one or more dependency sidecar files could not be copied into quarantine storage");
            metadata["importEligible"] = false;
            metadata["status"] = "quarantined_blocked";
        }
    }

    private static void AppendQuarantineMetadataIssue(JsonObject metadata, string severity, string code, string message)
    {
        if (metadata["metadataIssues"] is not JsonArray metadataIssues)
        {
            metadataIssues = new JsonArray();
            metadata["metadataIssues"] = metadataIssues;
        }

        metadataIssues.Add(new JsonObject
        {
            ["severity"] = severity,
            ["code"] = code,
            ["message"] = message
        });
    }

    private static QuarantineTypeInfo ClassifyQuarantineFile(string extension)
    {
        if (ImageImportExtensions.Contains(extension))
        {
            var importMethod = extension is ".tif" or ".tiff"
                ? "UAssetImportTask"
                : "FImageUtils::CreateTexture";
            return new QuarantineTypeInfo("image_source", "texture", importMethod, true);
        }
        if (AudioImportExtensions.Contains(extension))
        {
            return new QuarantineTypeInfo("audio_source", "audio", "UAssetImportTask", true);
        }
        if (CommandletSafeMeshImportExtensions.Contains(extension))
        {
            var family = extension.Equals(".fbx", StringComparison.OrdinalIgnoreCase)
                ? "fbx_mesh_skeleton_animation_source"
                : "mesh_source";
            return new QuarantineTypeInfo(family, "mesh_or_animation", "UAssetImportTask", true);
        }
        if (CommandletBlockedMeshImportExtensions.Contains(extension))
        {
            return new QuarantineTypeInfo("mesh_source_commandlet_blocked", "blocked_mesh_or_animation_source", "blocked_before_import", false);
        }
        if (BlockedArchiveExtensions.Contains(extension))
        {
            return new QuarantineTypeInfo("archive", "blocked_archive", "blocked_before_import", false);
        }
        if (BlockedExecutableOrScriptExtensions.Contains(extension))
        {
            return new QuarantineTypeInfo("executable_or_script", "blocked_executable_or_script", "blocked_before_import", false);
        }

        return new QuarantineTypeInfo("unknown", "unsupported", "blocked_before_import", false);
    }

    private static bool IsKnownLicenseText(string? license)
    {
        if (string.IsNullOrWhiteSpace(license))
        {
            return false;
        }

        var normalized = license.Trim();
        return !normalized.Equals("unknown", StringComparison.OrdinalIgnoreCase)
            && !normalized.Equals("n/a", StringComparison.OrdinalIgnoreCase)
            && !normalized.Equals("none", StringComparison.OrdinalIgnoreCase)
            && !normalized.Equals("unspecified", StringComparison.OrdinalIgnoreCase);
    }

    private static JsonObject InspectFileSignature(string file)
    {
        var info = new FileInfo(file);
        var headerLength = (int)Math.Min(512, info.Length);
        var header = new byte[headerLength];
        using (var stream = File.OpenRead(file))
        {
            _ = stream.Read(header, 0, header.Length);
        }

        var headerText = Encoding.UTF8.GetString(header).TrimStart('\uFEFF', '\0', '\t', '\r', '\n', ' ');
        return new JsonObject
        {
            ["headerBytesChecked"] = header.Length,
            ["headerHex"] = Convert.ToHexString(header.Take(Math.Min(16, header.Length)).ToArray()).ToLowerInvariant(),
            ["hasMzExecutableHeader"] = header.Length >= 2 && header[0] == (byte)'M' && header[1] == (byte)'Z',
            ["hasScriptShebang"] = headerText.StartsWith("#!", StringComparison.Ordinal),
            ["startsWithUtf8Text"] = headerText.Length > 0 && headerText.Take(Math.Min(32, headerText.Length)).All(ch => !char.IsControl(ch) || char.IsWhiteSpace(ch))
        };
    }

    private static JsonArray BuildQuarantineRiskFindings(string file, string extension, JsonObject signature, QuarantineTypeInfo typeInfo)
    {
        var findings = new JsonArray();
        if (CommandletBlockedMeshImportExtensions.Contains(extension))
        {
            findings.Add(new JsonObject
            {
                ["severity"] = "error",
                ["code"] = "quarantine.commandlet_import_unverified_or_crash_prone",
                ["message"] = $"mesh source extension is blocked before Unreal launch until a commandlet-safe import path is proven with real smoke evidence: {extension}"
            });
        }
        else if (!typeInfo.SupportedBySandboxImport
            && !BlockedExecutableOrScriptExtensions.Contains(extension)
            && !BlockedArchiveExtensions.Contains(extension))
        {
            findings.Add(new JsonObject
            {
                ["severity"] = "error",
                ["code"] = "quarantine.unsupported_extension",
                ["message"] = $"file extension is not supported by the sandbox import allow-list: {extension}"
            });
        }
        if (BlockedExecutableOrScriptExtensions.Contains(extension))
        {
            findings.Add(new JsonObject
            {
                ["severity"] = "error",
                ["code"] = "quarantine.executable_or_script_extension",
                ["message"] = $"executable or script files are blocked from asset import: {extension}"
            });
        }
        if (BlockedArchiveExtensions.Contains(extension))
        {
            findings.Add(new JsonObject
            {
                ["severity"] = "error",
                ["code"] = "quarantine.archive_extension",
                ["message"] = $"archives must be extracted and each asset must be quarantined independently: {extension}"
            });
        }
        if ((bool?)signature["hasMzExecutableHeader"] == true)
        {
            findings.Add(new JsonObject
            {
                ["severity"] = "error",
                ["code"] = "quarantine.executable_header",
                ["message"] = "file has an MZ executable header"
            });
        }
        if ((bool?)signature["hasScriptShebang"] == true)
        {
            findings.Add(new JsonObject
            {
                ["severity"] = "error",
                ["code"] = "quarantine.script_shebang",
                ["message"] = "file begins with a script shebang"
            });
        }

        var fileName = Path.GetFileName(file);
        var nameParts = fileName.Split('.', StringSplitOptions.RemoveEmptyEntries);
        if (nameParts.Length > 2)
        {
            foreach (var part in nameParts.Skip(1).SkipLast(1))
            {
                var innerExtension = "." + part;
                if (BlockedExecutableOrScriptExtensions.Contains(innerExtension) || BlockedArchiveExtensions.Contains(innerExtension))
                {
                    findings.Add(new JsonObject
                    {
                        ["severity"] = "error",
                        ["code"] = "quarantine.suspicious_double_extension",
                        ["message"] = $"filename contains suspicious inner extension {innerExtension}: {fileName}"
                    });
                    break;
                }
            }
        }

        return findings;
    }

    private static JsonObject InspectQuarantineDependencies(string file, string extension)
    {
        var sidecars = new JsonArray();
        var missing = new JsonArray();
        var issues = new JsonArray();
        var blockingIssueCount = 0;
        var sourceDirectory = Path.GetFullPath(Path.GetDirectoryName(file) ?? ".");

        if (extension.Equals(".obj", StringComparison.OrdinalIgnoreCase))
        {
            foreach (var materialLibrary in ReadObjMaterialLibraryReferences(file))
            {
                var resolved = ResolveSidecarReference(sourceDirectory, materialLibrary);
                var outsideSourceDirectory = !IsPathWithinDirectory(resolved, sourceDirectory);
                if (outsideSourceDirectory)
                {
                    ++blockingIssueCount;
                    issues.Add(new JsonObject
                    {
                        ["severity"] = "error",
                        ["code"] = "quarantine.dependency_path_outside_source_dir",
                        ["message"] = $"OBJ material library path resolves outside the source directory: {materialLibrary}"
                    });
                }
                AddSidecarRecord(sidecars, missing, resolved, "obj_material_library", materialLibrary, outsideSourceDirectory);
                if (!outsideSourceDirectory && !File.Exists(resolved))
                {
                    ++blockingIssueCount;
                    issues.Add(new JsonObject
                    {
                        ["severity"] = "error",
                        ["code"] = "quarantine.dependency_missing",
                        ["message"] = $"OBJ material library is missing: {materialLibrary}"
                    });
                }

                if (File.Exists(resolved) && !outsideSourceDirectory)
                {
                    foreach (var textureReference in ReadMtlTextureReferences(resolved))
                    {
                        var texturePath = ResolveSidecarReference(Path.GetDirectoryName(resolved)!, textureReference);
                        var textureOutsideSourceDirectory = !IsPathWithinDirectory(texturePath, sourceDirectory);
                        if (textureOutsideSourceDirectory)
                        {
                            ++blockingIssueCount;
                            issues.Add(new JsonObject
                            {
                                ["severity"] = "error",
                                ["code"] = "quarantine.dependency_path_outside_source_dir",
                                ["message"] = $"MTL texture path resolves outside the source directory: {textureReference}"
                            });
                        }
                        AddSidecarRecord(sidecars, missing, texturePath, "material_texture_reference", textureReference, textureOutsideSourceDirectory);
                        if (!textureOutsideSourceDirectory && !File.Exists(texturePath))
                        {
                            ++blockingIssueCount;
                            issues.Add(new JsonObject
                            {
                                ["severity"] = "error",
                                ["code"] = "quarantine.dependency_missing",
                                ["message"] = $"MTL texture reference is missing: {textureReference}"
                            });
                        }
                    }
                }
            }
        }
        else if (extension.Equals(".gltf", StringComparison.OrdinalIgnoreCase))
        {
            foreach (var reference in ReadGltfUriReferences(file))
            {
                if (IsEmbeddedDataUri(reference.Reference))
                {
                    continue;
                }

                if (Uri.TryCreate(reference.Reference, UriKind.Absolute, out var absoluteUri)
                    && !string.IsNullOrWhiteSpace(absoluteUri.Scheme))
                {
                    ++blockingIssueCount;
                    issues.Add(new JsonObject
                    {
                        ["severity"] = "error",
                        ["code"] = "quarantine.dependency_external_uri",
                        ["message"] = $"glTF {reference.Role} URI must be an embedded data URI or local sidecar file: {reference.Reference}"
                    });
                    continue;
                }

                var resolved = ResolveSidecarReference(sourceDirectory, Uri.UnescapeDataString(reference.Reference));
                var outsideSourceDirectory = !IsPathWithinDirectory(resolved, sourceDirectory);
                if (outsideSourceDirectory)
                {
                    ++blockingIssueCount;
                    issues.Add(new JsonObject
                    {
                        ["severity"] = "error",
                        ["code"] = "quarantine.dependency_path_outside_source_dir",
                        ["message"] = $"glTF {reference.Role} URI resolves outside the source directory: {reference.Reference}"
                    });
                }
                AddSidecarRecord(sidecars, missing, resolved, reference.Role, reference.Reference, outsideSourceDirectory);
                if (!outsideSourceDirectory && !File.Exists(resolved))
                {
                    ++blockingIssueCount;
                    issues.Add(new JsonObject
                    {
                        ["severity"] = "error",
                        ["code"] = "quarantine.dependency_missing",
                        ["message"] = $"glTF {reference.Role} sidecar is missing: {reference.Reference}"
                    });
                }
            }
        }
        else if (UsdTextImportExtensions.Contains(extension))
        {
            foreach (var reference in ReadUsdTextAssetReferences(file))
            {
                var normalizedReference = NormalizeUsdAssetReference(reference);
                if (string.IsNullOrWhiteSpace(normalizedReference) || IsAnonymousUsdAssetReference(normalizedReference))
                {
                    continue;
                }

                if (Uri.TryCreate(normalizedReference, UriKind.Absolute, out var absoluteUri)
                    && !string.IsNullOrWhiteSpace(absoluteUri.Scheme)
                    && normalizedReference.Contains("://", StringComparison.Ordinal))
                {
                    ++blockingIssueCount;
                    issues.Add(new JsonObject
                    {
                        ["severity"] = "error",
                        ["code"] = "quarantine.dependency_external_uri",
                        ["message"] = $"USD asset path must be a local sidecar file, not an external URI: {reference}"
                    });
                    continue;
                }

                var resolved = ResolveSidecarReference(sourceDirectory, normalizedReference);
                var outsideSourceDirectory = !IsPathWithinDirectory(resolved, sourceDirectory);
                if (outsideSourceDirectory)
                {
                    ++blockingIssueCount;
                    issues.Add(new JsonObject
                    {
                        ["severity"] = "error",
                        ["code"] = "quarantine.dependency_path_outside_source_dir",
                        ["message"] = $"USD asset path resolves outside the source directory: {reference}"
                    });
                }
                AddSidecarRecord(sidecars, missing, resolved, "usd_asset_path_reference", reference, outsideSourceDirectory);
                if (!outsideSourceDirectory && !File.Exists(resolved))
                {
                    ++blockingIssueCount;
                    issues.Add(new JsonObject
                    {
                        ["severity"] = "error",
                        ["code"] = "quarantine.dependency_missing",
                        ["message"] = $"USD asset path sidecar is missing: {reference}"
                    });
                }
            }
        }

        return new JsonObject
        {
            ["status"] = "checked",
            ["model"] = extension.Equals(".obj", StringComparison.OrdinalIgnoreCase)
                ? "obj_mtl_sidecar_scan"
                : extension.Equals(".gltf", StringComparison.OrdinalIgnoreCase)
                    ? "gltf_uri_sidecar_scan"
                    : UsdTextImportExtensions.Contains(extension)
                        ? "usd_text_asset_path_sidecar_scan"
                        : "single_file_or_embedded_dependencies",
            ["sourceDirectory"] = sourceDirectory,
            ["sidecarFiles"] = sidecars,
            ["missingSidecars"] = missing,
            ["issues"] = issues,
            ["sidecarFileCount"] = sidecars.Count,
            ["missingSidecarCount"] = missing.Count,
            ["blockingIssueCount"] = blockingIssueCount
        };
    }

    private static IEnumerable<string> ReadObjMaterialLibraryReferences(string objFile)
    {
        foreach (var line in File.ReadLines(objFile).Take(10000))
        {
            var trimmed = line.Trim();
            if (trimmed.StartsWith("mtllib ", StringComparison.OrdinalIgnoreCase))
            {
                foreach (var token in trimmed["mtllib ".Length..].Split(' ', StringSplitOptions.RemoveEmptyEntries | StringSplitOptions.TrimEntries))
                {
                    yield return token;
                }
            }
        }
    }

    private static IEnumerable<string> ReadMtlTextureReferences(string mtlFile)
    {
        var textureMapKeys = new HashSet<string>(StringComparer.OrdinalIgnoreCase)
        {
            "map_Ka", "map_Kd", "map_Ks", "map_Ke", "map_Ns", "map_d", "map_Bump", "map_bump", "bump", "disp", "decal", "refl"
        };

        foreach (var line in File.ReadLines(mtlFile).Take(10000))
        {
            var trimmed = line.Trim();
            if (trimmed.Length == 0 || trimmed.StartsWith("#", StringComparison.Ordinal))
            {
                continue;
            }

            var firstSpace = trimmed.IndexOf(' ');
            if (firstSpace <= 0)
            {
                continue;
            }

            var key = trimmed[..firstSpace];
            if (!textureMapKeys.Contains(key))
            {
                continue;
            }

            var value = trimmed[(firstSpace + 1)..].Trim();
            if (value.Length == 0)
            {
                continue;
            }

            var tokens = value.Split(' ', StringSplitOptions.RemoveEmptyEntries | StringSplitOptions.TrimEntries);
            var pathToken = tokens.LastOrDefault(token => !token.StartsWith("-", StringComparison.Ordinal));
            if (!string.IsNullOrWhiteSpace(pathToken))
            {
                yield return pathToken;
            }
        }
    }

    private static IEnumerable<GltfUriReference> ReadGltfUriReferences(string gltfFile)
    {
        JsonDocument document;
        try
        {
            document = JsonDocument.Parse(File.ReadAllText(gltfFile), new JsonDocumentOptions
            {
                AllowTrailingCommas = true,
                CommentHandling = JsonCommentHandling.Skip
            });
        }
        catch (JsonException)
        {
            yield break;
        }

        using (document)
        {
            if (document.RootElement.TryGetProperty("buffers", out var buffers) && buffers.ValueKind == JsonValueKind.Array)
            {
                foreach (var buffer in buffers.EnumerateArray())
                {
                    if (buffer.ValueKind == JsonValueKind.Object
                        && buffer.TryGetProperty("uri", out var uri)
                        && uri.ValueKind == JsonValueKind.String
                        && !string.IsNullOrWhiteSpace(uri.GetString()))
                    {
                        yield return new GltfUriReference("gltf_buffer", uri.GetString()!);
                    }
                }
            }

            if (document.RootElement.TryGetProperty("images", out var images) && images.ValueKind == JsonValueKind.Array)
            {
                foreach (var image in images.EnumerateArray())
                {
                    if (image.ValueKind == JsonValueKind.Object
                        && image.TryGetProperty("uri", out var uri)
                        && uri.ValueKind == JsonValueKind.String
                        && !string.IsNullOrWhiteSpace(uri.GetString()))
                    {
                        yield return new GltfUriReference("gltf_image", uri.GetString()!);
                    }
                }
            }
        }
    }

    private static IEnumerable<string> ReadUsdTextAssetReferences(string usdFile)
    {
        string text;
        try
        {
            text = File.ReadAllText(usdFile);
        }
        catch (IOException)
        {
            yield break;
        }

        var index = 0;
        while (index < text.Length)
        {
            var start = text.IndexOf('@', index);
            if (start < 0)
            {
                yield break;
            }

            var end = text.IndexOf('@', start + 1);
            if (end < 0)
            {
                yield break;
            }

            var reference = text[(start + 1)..end].Trim();
            if (!string.IsNullOrWhiteSpace(reference))
            {
                yield return reference;
            }

            index = end + 1;
        }
    }

    private static string NormalizeUsdAssetReference(string reference)
    {
        var normalized = reference.Trim();
        var formatArgsIndex = normalized.IndexOf(":SDF_FORMAT_ARGS:", StringComparison.OrdinalIgnoreCase);
        if (formatArgsIndex > 0)
        {
            normalized = normalized[..formatArgsIndex];
        }
        return normalized;
    }

    private static bool IsAnonymousUsdAssetReference(string reference)
        => reference.StartsWith("anon:", StringComparison.OrdinalIgnoreCase);

    private static bool IsEmbeddedDataUri(string reference)
        => reference.StartsWith("data:", StringComparison.OrdinalIgnoreCase);

    private static string ResolveSidecarReference(string sourceDirectory, string reference)
    {
        var sanitizedReference = reference.Replace('/', Path.DirectorySeparatorChar);
        return Path.GetFullPath(Path.IsPathRooted(sanitizedReference)
            ? sanitizedReference
            : Path.Combine(sourceDirectory, sanitizedReference));
    }

    private static void AddSidecarRecord(JsonArray sidecars, JsonArray missing, string path, string role, string reference, bool outsideSourceDirectory)
    {
        var exists = File.Exists(path);
        var record = new JsonObject
        {
            ["role"] = role,
            ["reference"] = reference,
            ["path"] = path,
            ["exists"] = exists,
            ["outsideSourceDirectory"] = outsideSourceDirectory
        };
        if (exists)
        {
            var info = new FileInfo(path);
            record["sha256"] = Sha256File(path);
            record["sizeBytes"] = info.Length;
            sidecars.Add(record);
        }
        else
        {
            missing.Add(record);
        }
    }

    private static bool IsPathWithinDirectory(string path, string directory)
    {
        var fullPath = Path.GetFullPath(path).TrimEnd(Path.DirectorySeparatorChar, Path.AltDirectorySeparatorChar);
        var fullDirectory = Path.GetFullPath(directory).TrimEnd(Path.DirectorySeparatorChar, Path.AltDirectorySeparatorChar);
        return fullPath.Equals(fullDirectory, StringComparison.OrdinalIgnoreCase)
            || fullPath.StartsWith(fullDirectory + Path.DirectorySeparatorChar, StringComparison.OrdinalIgnoreCase)
            || fullPath.StartsWith(fullDirectory + Path.AltDirectorySeparatorChar, StringComparison.OrdinalIgnoreCase);
    }

    private static bool IsUnsafeRelativePath(string relativePath)
    {
        if (string.IsNullOrWhiteSpace(relativePath) || Path.IsPathRooted(relativePath))
        {
            return true;
        }

        var parts = relativePath.Split(
            new[] { Path.DirectorySeparatorChar, Path.AltDirectorySeparatorChar },
            StringSplitOptions.RemoveEmptyEntries);
        return parts.Any(part => part.Equals("..", StringComparison.Ordinal));
    }

    private static List<string> ValidateQuarantineMetadataForImport(JsonObject metadata, string requestedFile, string requestedFileHash)
    {
        var errors = new List<string>();
        var requestedExtension = Path.GetExtension(requestedFile).ToLowerInvariant();
        var currentTypeInfo = ClassifyQuarantineFile(requestedExtension);
        var storedFile = (string?)metadata["storedFile"];
        var schemaVersion = (string?)metadata["schemaVersion"];
        if (!string.Equals(schemaVersion, "1.1.0", StringComparison.Ordinal))
        {
            errors.Add("quarantine metadata must be regenerated with schemaVersion 1.1.0 or newer");
        }
        if (!string.Equals((string?)metadata["extension"], requestedExtension, StringComparison.OrdinalIgnoreCase))
        {
            errors.Add($"quarantine metadata extension does not match the requested file: {(string?)metadata["extension"] ?? "missing"} != {requestedExtension}");
        }
        if ((bool?)metadata["supportedBySandboxImport"] != currentTypeInfo.SupportedBySandboxImport
            || !string.Equals((string?)metadata["recommendedImportMethod"], currentTypeInfo.ImportMethod, StringComparison.OrdinalIgnoreCase))
        {
            errors.Add("quarantine metadata import policy is stale; rerun quarantine add for this file");
        }
        if (!currentTypeInfo.SupportedBySandboxImport)
        {
            errors.Add($"current sandbox policy blocks import type: {requestedExtension}");
        }
        if (!string.Equals((string?)metadata["quarantineId"], requestedFileHash, StringComparison.OrdinalIgnoreCase)
            || !string.Equals((string?)metadata["sha256"], requestedFileHash, StringComparison.OrdinalIgnoreCase))
        {
            errors.Add("quarantine hash does not match the requested file");
        }
        if ((bool?)metadata["sourceKnown"] != true)
        {
            errors.Add("source/provenance is missing");
        }
        if ((bool?)metadata["licenseKnown"] != true)
        {
            errors.Add("license is missing or unknown");
        }
        if ((bool?)metadata["supportedBySandboxImport"] != true)
        {
            errors.Add($"unsupported sandbox import type: {(string?)metadata["extension"] ?? Path.GetExtension(requestedFile)}");
        }
        if (!string.Equals((string?)metadata["riskSeverity"], "passed", StringComparison.OrdinalIgnoreCase)
            && !string.Equals((string?)metadata["riskSeverity"], "warning", StringComparison.OrdinalIgnoreCase))
        {
            errors.Add($"suspicious-content scan is blocked: {(string?)metadata["riskSeverity"] ?? "missing"}");
        }
        if ((bool?)metadata["importEligible"] != true)
        {
            errors.Add("quarantine importEligible is not true");
        }
        if (metadata["dependencyInformation"] is not JsonObject dependencyInformation)
        {
            errors.Add("dependency information is missing");
        }
        else if (((int?)dependencyInformation["blockingIssueCount"] ?? 0) > 0)
        {
            errors.Add("dependency inspection has blocking issues");
        }
        else
        {
            errors.AddRange(ValidateQuarantineStoredSidecars(dependencyInformation, storedFile));
        }

        if (string.IsNullOrWhiteSpace(storedFile) || !File.Exists(storedFile))
        {
            errors.Add("stored quarantine copy is missing");
        }
        else if (!string.Equals(Sha256File(storedFile), requestedFileHash, StringComparison.OrdinalIgnoreCase))
        {
            errors.Add("stored quarantine copy hash does not match metadata");
        }

        return errors;
    }

    private static IEnumerable<string> ValidateQuarantineStoredSidecars(JsonObject dependencyInformation, string? storedFile)
    {
        var errors = new List<string>();
        if (dependencyInformation["sidecarFiles"] is not JsonArray sidecars || sidecars.Count == 0)
        {
            return errors;
        }

        if (string.IsNullOrWhiteSpace(storedFile))
        {
            errors.Add("stored quarantine copy is missing, so dependency sidecars cannot be validated");
            return errors;
        }

        var storedDirectory = Path.GetFullPath(Path.GetDirectoryName(storedFile) ?? ".");
        foreach (var sidecar in sidecars.OfType<JsonObject>())
        {
            if ((bool?)sidecar["exists"] != true || (bool?)sidecar["outsideSourceDirectory"] == true)
            {
                continue;
            }

            var role = (string?)sidecar["role"] ?? "sidecar";
            var reference = (string?)sidecar["reference"] ?? "(unknown reference)";
            var storedPath = (string?)sidecar["storedPath"];
            var expectedSha256 = (string?)sidecar["sha256"];
            if (string.IsNullOrWhiteSpace(storedPath))
            {
                errors.Add($"stored quarantine sidecar copy is missing from metadata: {role} {reference}");
                continue;
            }

            var fullStoredPath = Path.GetFullPath(storedPath);
            if (!IsPathWithinDirectory(fullStoredPath, storedDirectory))
            {
                errors.Add($"stored quarantine sidecar resolves outside quarantine storage: {role} {reference}");
                continue;
            }

            if (!File.Exists(fullStoredPath))
            {
                errors.Add($"stored quarantine sidecar copy is missing on disk: {role} {reference}");
                continue;
            }

            var actualSha256 = Sha256File(fullStoredPath);
            if (!string.IsNullOrWhiteSpace(expectedSha256)
                && !string.Equals(actualSha256, expectedSha256, StringComparison.OrdinalIgnoreCase))
            {
                errors.Add($"stored quarantine sidecar hash does not match source metadata: {role} {reference}");
            }

            var storedSha256 = (string?)sidecar["storedSha256"];
            if (!string.IsNullOrWhiteSpace(storedSha256)
                && !string.Equals(actualSha256, storedSha256, StringComparison.OrdinalIgnoreCase))
            {
                errors.Add($"stored quarantine sidecar hash does not match stored metadata: {role} {reference}");
            }
        }

        return errors;
    }

    private static int WriteQuarantineImportPreflightFailure(
        string file,
        string hash,
        string metadataPath,
        JsonObject metadata,
        List<string> gateErrors,
        string destinationPath,
        string importKind,
        string? skeletonAsset,
        bool replaceExisting)
    {
        var id = $"{DateTimeOffset.UtcNow:yyyyMMddHHmmss}-{Guid.NewGuid():N}"[..24];
        var reportPath = Path.Combine(StateRoot(), "reports", $"ImportAssetsPreflight-{id}.json");
        var issues = new JsonArray(gateErrors.Select(error => new JsonObject
        {
            ["severity"] = "error",
            ["code"] = "quarantine.import_preflight_blocked",
            ["message"] = error
        }).ToArray<JsonNode?>());
        var report = new JsonObject
        {
            ["schemaVersion"] = "1.0.0",
            ["mode"] = "import_assets_preflight",
            ["status"] = "failed",
            ["createdUtc"] = DateTimeOffset.UtcNow.ToString("O"),
            ["sourceFile"] = Path.GetFullPath(file),
            ["sha256"] = hash,
            ["metadataPath"] = metadataPath,
            ["destinationPath"] = destinationPath,
            ["importKind"] = importKind,
            ["skeletonAsset"] = skeletonAsset,
            ["replaceExisting"] = replaceExisting,
            ["quarantineMetadata"] = metadata.DeepClone(),
            ["issues"] = issues,
            ["errorCount"] = gateErrors.Count
        };
        SaveJson(reportPath, report);
        return Fail($"Quarantine metadata is not import-eligible for {file}: {string.Join("; ", gateErrors)}. Report: {reportPath}");
    }

    private sealed record ExportedPacketRecord(string Path, DateTimeOffset ExecutedUtc, DateTime LastWriteUtc);

    private static List<string> ResolveVerificationPacketPaths(IReadOnlyList<string> packetOptions)
    {
        if (packetOptions.Count == 0)
        {
            return [];
        }

        var records = new Dictionary<string, ExportedPacketRecord>(StringComparer.OrdinalIgnoreCase);
        foreach (var option in packetOptions)
        {
            var trimmed = option.Trim();
            if (IsAllExportedSelector(trimmed)
                || IsAllExportedCurrentUefnContentFilesSelector(trimmed)
                || IsAllExportedCurrentHashBackedUefnContentFilesSelector(trimmed))
            {
                foreach (var record in ResolveExportedPacketRecords())
                {
                    records[NormalizeHostPathKey(record.Path)] = record;
                }
                continue;
            }

            var path = ResolvePacketPath(trimmed, allowLatestExportedAlias: true);
            var explicitRecord = BuildPacketRecord(path);
            records[NormalizeHostPathKey(explicitRecord.Path)] = explicitRecord;
        }

        return records.Values
            .OrderBy(record => record.ExecutedUtc)
            .ThenBy(record => record.LastWriteUtc)
            .Select(record => record.Path)
            .ToList();
    }

    private static bool IsAllExportedSelector(string value)
        => value.Equals("all-exported", StringComparison.OrdinalIgnoreCase)
           || value.Equals("all-successful-exports", StringComparison.OrdinalIgnoreCase)
           || value.Equals("exported", StringComparison.OrdinalIgnoreCase);

    private static bool IsAllExportedCurrentUefnContentFilesSelector(string value)
        => value.Equals("all-exported-current-content", StringComparison.OrdinalIgnoreCase)
           || value.Equals("all-exported-current-uefn-content", StringComparison.OrdinalIgnoreCase)
           || value.Equals("all-exported-current-files", StringComparison.OrdinalIgnoreCase)
           || value.Equals("all-successful-exports-current-content", StringComparison.OrdinalIgnoreCase)
           || value.Equals("exported-current-content", StringComparison.OrdinalIgnoreCase);

    private static bool IsAllExportedCurrentHashBackedUefnContentFilesSelector(string value)
        => value.Equals("all-exported-current-hash-backed", StringComparison.OrdinalIgnoreCase)
           || value.Equals("all-exported-current-hashbacked", StringComparison.OrdinalIgnoreCase)
           || value.Equals("all-exported-current-content-hash-backed", StringComparison.OrdinalIgnoreCase)
           || value.Equals("all-exported-current-content-hashbacked", StringComparison.OrdinalIgnoreCase)
           || value.Equals("all-successful-exports-current-hash-backed", StringComparison.OrdinalIgnoreCase)
           || value.Equals("exported-current-hash-backed", StringComparison.OrdinalIgnoreCase);

    private static ExportedPacketRecord BuildPacketRecord(string path)
    {
        var info = new FileInfo(path);
        DateTimeOffset? executedUtc = null;
        try
        {
            var packet = JsonNode.Parse(File.ReadAllText(path))?.AsObject();
            executedUtc = TryParseDateTimeOffset((string?)packet?["export"]?["executedUtc"]);
        }
        catch
        {
            // Packet resolution already proved the file exists; fall back to last-write time for ordering.
        }

        return new ExportedPacketRecord(
            info.FullName,
            executedUtc ?? new DateTimeOffset(info.LastWriteTimeUtc, TimeSpan.Zero),
            info.LastWriteTimeUtc);
    }

    private static string ResolvePacketPath(string? idOrPath, bool allowLatestExportedAlias = false)
    {
        if (string.IsNullOrWhiteSpace(idOrPath))
        {
            throw new InvalidOperationException("--packet is required.");
        }
        if (allowLatestExportedAlias && idOrPath.Equals("latest", StringComparison.OrdinalIgnoreCase))
        {
            return ResolveLatestExportedPacketPath();
        }
        if (File.Exists(idOrPath))
        {
            return Path.GetFullPath(idOrPath);
        }
        var path = Path.Combine(StateRoot(), "packets", idOrPath.EndsWith(".json", StringComparison.OrdinalIgnoreCase) ? idOrPath : $"{idOrPath}.json");
        if (!File.Exists(path))
        {
            throw new InvalidOperationException($"Packet not found: {idOrPath}");
        }
        return path;
    }

    private static string ResolveLatestExportedPacketPath()
    {
        var latest = ResolveExportedPacketRecords()
            .OrderByDescending(packet => packet.ExecutedUtc)
            .ThenByDescending(packet => packet.LastWriteUtc)
            .First();

        return latest.Path;
    }

    private static List<ExportedPacketRecord> ResolveExportedPacketRecords()
    {
        var packetsDir = Path.Combine(StateRoot(), "packets");
        if (!Directory.Exists(packetsDir))
        {
            throw new InvalidOperationException("No packet directory exists for exported packet resolution.");
        }

        var exportedPackets = new List<ExportedPacketRecord>();
        foreach (var candidate in Directory.EnumerateFiles(packetsDir, "*.json"))
        {
            JsonObject? packet;
            try
            {
                packet = JsonNode.Parse(File.ReadAllText(candidate))?.AsObject();
            }
            catch
            {
                continue;
            }

            var export = packet?["export"] as JsonObject;
            if (export is null)
            {
                continue;
            }

            var exitCode = (int?)export["exitCode"] ?? (int?)export["processExitCode"];
            if (exitCode.HasValue && exitCode.Value != 0)
            {
                continue;
            }

            var reportPath = (string?)export["reportPath"];
            if (string.IsNullOrWhiteSpace(reportPath) || !File.Exists(reportPath))
            {
                continue;
            }

            var info = new FileInfo(candidate);
            var executedUtc = TryParseDateTimeOffset((string?)export["executedUtc"])
                ?? new DateTimeOffset(info.LastWriteTimeUtc, TimeSpan.Zero);
            exportedPackets.Add(new ExportedPacketRecord(info.FullName, executedUtc, info.LastWriteTimeUtc));
        }

        if (exportedPackets.Count == 0)
        {
            throw new InvalidOperationException("No successful exported packets were found.");
        }

        return exportedPackets;
    }

    private static string ResolveRollbackPath(string? idOrPath)
    {
        if (string.IsNullOrWhiteSpace(idOrPath))
        {
            throw new InvalidOperationException("--manifest is required.");
        }
        if (File.Exists(idOrPath))
        {
            return Path.GetFullPath(idOrPath);
        }
        var path = Path.Combine(StateRoot(), "rollback", idOrPath, "rollback.json");
        if (!File.Exists(path))
        {
            throw new InvalidOperationException($"Rollback manifest not found: {idOrPath}");
        }
        return path;
    }

    private static int CommandletTimeoutSeconds(Dictionary<string, List<string>> options)
        => ParseIntOption(Get(options, "timeout-seconds") ?? "1200", "--timeout-seconds");

    private static int RunUnrealCommandlet(JsonObject config, string mode, string? requestPath, string outPath, int timeoutSeconds)
    {
        var editor = (string?)config["unrealEditorCmd"] ?? throw new InvalidOperationException("config.unrealEditorCmd is missing");
        var project = (string?)config["sandboxProject"] ?? throw new InvalidOperationException("config.sandboxProject is missing");
        var args = new List<string>
        {
            project,
            "-run=CodexAssetAutomation",
            $"-Mode={mode}",
            $"-Out={outPath}",
            "-unattended",
            "-nop4",
            "-NoSplash"
        };
        if (!mode.Equals("ImportAssets", StringComparison.OrdinalIgnoreCase))
        {
            args.Add("-NoSound");
        }
        if (mode.Equals("Observe", StringComparison.OrdinalIgnoreCase)
            || mode.Equals("Validate", StringComparison.OrdinalIgnoreCase)
            || mode.Equals("PlanExport", StringComparison.OrdinalIgnoreCase)
            || mode.Equals("AuthorAssets", StringComparison.OrdinalIgnoreCase)
            || mode.Equals("RepairAssets", StringComparison.OrdinalIgnoreCase))
        {
            args.Add("-AllowCommandletRendering");
        }
        if (requestPath is not null)
        {
            args.Add($"-Request={requestPath}");
        }
        var extraPlugins = CommandletExtraPluginsForRequest(mode, requestPath);
        if (extraPlugins.Count > 0)
        {
            args.Add($"-EnablePlugins={string.Join(",", extraPlugins)}");
        }
        return RunProcess(editor, args, Path.GetDirectoryName(project)!, timeoutSeconds);
    }

    private static IReadOnlyList<string> CommandletExtraPluginsForRequest(string mode, string? requestPath)
    {
        if (!mode.Equals("ImportAssets", StringComparison.OrdinalIgnoreCase)
            || string.IsNullOrWhiteSpace(requestPath)
            || !File.Exists(requestPath))
        {
            return [];
        }

        JsonObject? request;
        try
        {
            request = JsonNode.Parse(File.ReadAllText(requestPath)) as JsonObject;
        }
        catch (JsonException)
        {
            return [];
        }
        catch (IOException)
        {
            return [];
        }

        var plugins = new SortedSet<string>(StringComparer.OrdinalIgnoreCase);
        foreach (var import in ((request?["imports"] as JsonArray) ?? []).OfType<JsonObject>())
        {
            var sourceFile = (string?)import["source_file"];
            var extension = Path.GetExtension(sourceFile ?? "");
            if (UsdFamilyImportExtensions.Contains(extension))
            {
                plugins.Add("USDImporter");
                plugins.Add("InterchangeOpenUSD");
            }
            if (extension.Equals(".abc", StringComparison.OrdinalIgnoreCase))
            {
                plugins.Add("AlembicImporter");
                plugins.Add("GeometryCache");
            }
        }

        return plugins.ToList();
    }

    private static int RunUnrealEditorPython(JsonObject config, string scriptPath, bool isUefn, int timeoutSeconds, bool enableAudioPlayback = false)
    {
        var project = isUefn
            ? (string?)config["uefnProject"] ?? throw new InvalidOperationException("config.uefnProject is missing")
            : (string?)config["sandboxProject"] ?? throw new InvalidOperationException("config.sandboxProject is missing");
        var executable = isUefn ? ResolveUefnEditorExe(config) : ResolveUnrealEditorExe(config);
        var args = new List<string>
        {
            project,
            $"-ExecutePythonScript={scriptPath}",
            "-unattended",
            "-NoSplash"
        };
        if (!enableAudioPlayback)
        {
            args.Add("-NoSound");
        }
        if (!isUefn)
        {
            args.Add("-nop4");
            args.Add("-NoLiveCoding");
        }
        return RunProcess(executable, args, Path.GetDirectoryName(project)!, timeoutSeconds);
    }

    private static string ResolveUnrealEditorExe(JsonObject config)
    {
        var explicitPath = (string?)config["unrealEditorExe"];
        if (!string.IsNullOrWhiteSpace(explicitPath) && File.Exists(explicitPath))
        {
            return explicitPath;
        }

        var commandletPath = (string?)config["unrealEditorCmd"] ?? throw new InvalidOperationException("config.unrealEditorCmd is missing");
        var sibling = ResolveSiblingExecutable(commandletPath, "UnrealEditor.exe");
        return File.Exists(sibling) ? sibling : commandletPath;
    }

    private static string ResolveUefnEditorExe(JsonObject config)
    {
        var explicitPath = (string?)config["unrealEditorFortniteExe"];
        if (!string.IsNullOrWhiteSpace(explicitPath) && File.Exists(explicitPath))
        {
            return explicitPath;
        }

        var defaultPath = ResolveDefaultUefnEditorExe();
        if (File.Exists(defaultPath))
        {
            return defaultPath;
        }

        throw new InvalidOperationException($"UnrealEditorFortnite executable not found: {defaultPath}");
    }

    private static string ResolveSiblingExecutable(string executablePath, string siblingName)
    {
        var directory = Path.GetDirectoryName(executablePath);
        return string.IsNullOrWhiteSpace(directory) ? siblingName : Path.Combine(directory, siblingName);
    }

    private static string ResolveDefaultUefnEditorExe()
        => @"C:\Program Files\Epic Games\Fortnite\FortniteGame\Binaries\Win64\UnrealEditorFortnite-Win64-Shipping.exe";

    private static string BuildLiveEditorAuthoringPython(string requestPath, string reportPath)
    {
        return """
import json
import hashlib
import os
import traceback

import unreal

REQUEST_PATH = __REQUEST_PATH__
REPORT_PATH = __REPORT_PATH__


def write_report(report):
    os.makedirs(os.path.dirname(REPORT_PATH), exist_ok=True)
    with open(REPORT_PATH, "w", encoding="utf-8") as handle:
        json.dump(report, handle, indent=2, sort_keys=True)


def fail(report, code, message, operation=None):
    report["status"] = "failed"
    report.setdefault("issues", []).append({
        "severity": "error",
        "code": code,
        "message": message,
        "operation": operation,
    })
    write_report(report)
    raise SystemExit(1)


def asset_folder_and_name(asset_path):
    if not isinstance(asset_path, str) or not asset_path.startswith("/Game/") or asset_path.endswith("/"):
        raise RuntimeError("asset_path must be a /Game/... asset path")
    folder, name = asset_path.rsplit("/", 1)
    if not folder or not name:
        raise RuntimeError("asset_path must include a folder and asset name")
    return folder, name


def set_editor_property_any(obj, names, value):
    errors = []
    for name in names:
        try:
            obj.set_editor_property(name, value)
            return name
        except Exception as exc:
            errors.append(f"{name}: {exc}")
    raise RuntimeError("; ".join(errors))


def material_property(enum_name):
    candidates = [enum_name]
    if not enum_name.startswith("MP_"):
        candidates.append("MP_" + enum_name)
    for candidate in candidates:
        if hasattr(unreal.MaterialProperty, candidate):
            return getattr(unreal.MaterialProperty, candidate)
    raise RuntimeError(f"MaterialProperty enum not found: {enum_name}")


def save_asset(asset_path, asset):
    saved = False
    try:
        saved = bool(unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False))
    except TypeError:
        saved = bool(unreal.EditorAssetLibrary.save_loaded_asset(asset))
    except Exception:
        saved = False
    if not saved:
        saved = bool(unreal.EditorAssetLibrary.save_asset(asset_path, only_if_is_dirty=False))
    if not saved:
        raise RuntimeError(f"failed to save {asset_path}")


def create_material(op):
    if op.get("base_color_texture") or op.get("normal_texture") or op.get("orm_texture") or op.get("emissive_color") or op.get("opacity") is not None or op.get("opacity_mask") is not None or op.get("blend_mode") or op.get("world_position_offset"):
        raise RuntimeError("advanced material authoring requires the CodexAssetAutomation live editor C++ bridge")
    asset_path = op["asset_path"]
    folder, name = asset_folder_and_name(asset_path)
    replace_existing = bool(op.get("replace_existing", False))
    if unreal.EditorAssetLibrary.does_asset_exist(asset_path):
        if not replace_existing:
            raise RuntimeError(f"asset already exists: {asset_path}")
        if not unreal.EditorAssetLibrary.delete_asset(asset_path):
            raise RuntimeError(f"failed to delete existing asset: {asset_path}")

    tools = unreal.AssetToolsHelpers.get_asset_tools()
    material = tools.create_asset(name, folder, unreal.Material, unreal.MaterialFactoryNew())
    if material is None:
        raise RuntimeError(f"failed to create material: {asset_path}")

    base_color = op.get("base_color", [0.8, 0.8, 0.8, 1.0])
    while len(base_color) < 4:
        base_color.append(1.0)
    roughness = float(op.get("roughness", 0.5))
    metallic = float(op.get("metallic", 0.0))

    base_expr = unreal.MaterialEditingLibrary.create_material_expression(
        material, unreal.MaterialExpressionVectorParameter, -420, -120)
    set_editor_property_any(base_expr, ["parameter_name"], "BaseColor")
    set_editor_property_any(base_expr, ["default_value"], unreal.LinearColor(
        float(base_color[0]), float(base_color[1]), float(base_color[2]), float(base_color[3])))
    unreal.MaterialEditingLibrary.connect_material_property(
        base_expr, "", material_property("MP_BASE_COLOR"))

    roughness_expr = unreal.MaterialEditingLibrary.create_material_expression(
        material, unreal.MaterialExpressionScalarParameter, -420, 40)
    set_editor_property_any(roughness_expr, ["parameter_name"], "Roughness")
    set_editor_property_any(roughness_expr, ["default_value"], roughness)
    unreal.MaterialEditingLibrary.connect_material_property(
        roughness_expr, "", material_property("MP_ROUGHNESS"))

    metallic_expr = unreal.MaterialEditingLibrary.create_material_expression(
        material, unreal.MaterialExpressionScalarParameter, -420, 200)
    set_editor_property_any(metallic_expr, ["parameter_name"], "Metallic")
    set_editor_property_any(metallic_expr, ["default_value"], metallic)
    unreal.MaterialEditingLibrary.connect_material_property(
        metallic_expr, "", material_property("MP_METALLIC"))

    try:
        unreal.MaterialEditingLibrary.layout_material_expressions(material)
    except Exception:
        pass
    try:
        unreal.MaterialEditingLibrary.recompile_material(material)
    except Exception:
        pass
    try:
        material.post_edit_change()
    except Exception:
        pass
    save_asset(asset_path, material)
    return {
        "operation": "create_material",
        "asset_path": asset_path,
        "class": material.get_class().get_name(),
        "expression_count": 3,
        "runtime": "live_unreal_editor_python",
    }


def create_material_instance(op):
    if op.get("texture_parameters"):
        raise RuntimeError("material instance texture overrides require the CodexAssetAutomation live editor C++ bridge")
    if op.get("world_position_offset"):
        raise RuntimeError("WorldPositionOffset material instance overrides require the CodexAssetAutomation live editor C++ bridge")
    asset_path = op["asset_path"]
    parent_path = op["parent"]
    folder, name = asset_folder_and_name(asset_path)
    replace_existing = bool(op.get("replace_existing", False))
    parent = unreal.load_asset(parent_path)
    if parent is None:
        raise RuntimeError(f"parent material could not be loaded: {parent_path}")
    if unreal.EditorAssetLibrary.does_asset_exist(asset_path):
        if not replace_existing:
            raise RuntimeError(f"asset already exists: {asset_path}")
        if not unreal.EditorAssetLibrary.delete_asset(asset_path):
            raise RuntimeError(f"failed to delete existing asset: {asset_path}")

    tools = unreal.AssetToolsHelpers.get_asset_tools()
    factory = unreal.MaterialInstanceConstantFactoryNew()
    instance = tools.create_asset(name, folder, unreal.MaterialInstanceConstant, factory)
    if instance is None:
        raise RuntimeError(f"failed to create material instance: {asset_path}")

    try:
        unreal.MaterialEditingLibrary.set_material_instance_parent(instance, parent)
    except Exception:
        set_editor_property_any(instance, ["parent"], parent)

    scalar_parameters = op.get("scalar_parameters") or {}
    for key, value in scalar_parameters.items():
        unreal.MaterialEditingLibrary.set_material_instance_scalar_parameter_value(
            instance, key, float(value))

    vector_parameters = op.get("vector_parameters") or {}
    for key, value in vector_parameters.items():
        values = list(value)
        while len(values) < 4:
            values.append(1.0)
        unreal.MaterialEditingLibrary.set_material_instance_vector_parameter_value(
            instance, key, unreal.LinearColor(float(values[0]), float(values[1]), float(values[2]), float(values[3])))

    try:
        instance.post_edit_change()
    except Exception:
        pass
    save_asset(asset_path, instance)
    return {
        "operation": "create_material_instance",
        "asset_path": asset_path,
        "parent": parent_path,
        "class": instance.get_class().get_name(),
        "scalar_parameter_count": len(scalar_parameters),
        "vector_parameter_count": len(vector_parameters),
        "runtime": "live_unreal_editor_python",
    }


def main():
    bridge = getattr(unreal, "CodexAssetAutomationBPLibrary", None)
    if bridge is not None and hasattr(bridge, "run_live_editor_authoring_request"):
        ok = bool(bridge.run_live_editor_authoring_request(REQUEST_PATH, REPORT_PATH))
        if not ok:
            raise SystemExit(1)
        return

    with open(REQUEST_PATH, "r", encoding="utf-8") as handle:
        request = json.load(handle)
    report = {
        "schemaVersion": "1.0.0",
        "tool": "CodexUefnTools.Cli",
        "runtime": "live_unreal_editor_python",
        "request_path": REQUEST_PATH,
        "status": "completed",
        "operations": [],
        "issues": [],
    }
    try:
        for op in request.get("operations", []):
            operation = op.get("operation")
            if operation == "create_material":
                report["operations"].append(create_material(op))
            elif operation == "create_material_instance":
                report["operations"].append(create_material_instance(op))
            else:
                fail(report, "authoring.unsupported_operation", f"unsupported live editor operation: {operation}", operation)
        write_report(report)
    except SystemExit:
        raise
    except Exception as exc:
        report["status"] = "failed"
        report.setdefault("issues", []).append({
            "severity": "error",
            "code": "authoring.exception",
            "message": str(exc),
            "traceback": traceback.format_exc(),
        })
        write_report(report)
        raise


main()
""".Replace("__REQUEST_PATH__", JsonSerializer.Serialize(requestPath))
            .Replace("__REPORT_PATH__", JsonSerializer.Serialize(reportPath));
    }

    private static string BuildLiveEditorObservationPython(string requestPath, string reportPath)
    {
        return """
import json
import hashlib
import os
import traceback

import unreal

REQUEST_PATH = __REQUEST_PATH__
REPORT_PATH = __REPORT_PATH__


def write_report(report):
    os.makedirs(os.path.dirname(REPORT_PATH), exist_ok=True)
    with open(REPORT_PATH, "w", encoding="utf-8") as handle:
        json.dump(report, handle, indent=2, sort_keys=True)


def add_issue(issues, severity, code, message):
    issues.append({
        "severity": severity,
        "code": code,
        "message": message,
    })


def normalize_package_name(asset_path):
    if "." in asset_path:
        return asset_path.split(".", 1)[0]
    return asset_path


def domain_for_asset(asset):
    if asset is None:
        return "unknown"
    class_name = asset.get_class().get_name()
    if class_name in ("Texture2D", "TextureCube") or "Texture" in class_name:
        return "textures"
    if "MaterialInstance" in class_name:
        return "material_instances"
    if "MaterialFunction" in class_name:
        return "material_functions"
    if class_name == "Material":
        return "materials"
    if class_name == "StaticMesh":
        return "static_meshes"
    if class_name == "SkeletalMesh":
        return "skeletal_meshes"
    if class_name == "AnimSequence":
        return "animations"
    if class_name == "SoundWave":
        return "audio"
    if "WidgetBlueprint" in class_name:
        return "widgets_ui"
    if "ControlRig" in class_name:
        return "control_rig"
    if "Niagara" in class_name:
        return "niagara_vfx"
    return "unknown"


def parse_report(report_text, domain, asset_path):
    try:
        parsed = json.loads(report_text)
        if isinstance(parsed, dict):
            return parsed
    except Exception:
        pass
    return {
        "domain": domain,
        "asset_path": asset_path,
        "status": "unknown",
        "reason": "Bridge returned invalid JSON",
    }


def contains_unknown(value):
    if value is None:
        return True
    if isinstance(value, dict):
        status = str(value.get("status", ""))
        if "unknown" in status:
            return True
        if value.get("compile_status") == "unknown":
            return True
        return any(contains_unknown(v) for v in value.values())
    if isinstance(value, list):
        return any(contains_unknown(v) for v in value)
    if isinstance(value, str):
        return value == "unknown" or "unknown" in value
    return False


def contains_failed_status(value):
    if value is None:
        return True
    if isinstance(value, dict):
        if value.get("status") == "failed":
            return True
        return any(contains_failed_status(v) for v in value.values())
    if isinstance(value, list):
        return any(contains_failed_status(v) for v in value if isinstance(v, (dict, list)))
    return False


def build_domain_report(asset, domain):
    bridge = getattr(unreal, "CodexAssetAutomationBPLibrary", None)
    asset_path = asset.get_path_name() if asset else ""
    if bridge is None:
        return {
            "domain": domain,
            "asset_path": asset_path,
            "status": "unknown",
            "reason": "CodexAssetAutomationBPLibrary is not available in the live editor runtime",
        }

    method_by_domain = {
        "static_meshes": "build_static_mesh_deep_report_json",
        "textures": "build_texture_report_json",
        "materials": "build_material_report_json",
        "material_instances": "build_material_report_json",
        "material_functions": "build_material_report_json",
        "skeletal_meshes": "build_skeletal_mesh_report_json",
        "animations": "build_animation_report_json",
        "control_rig": "build_control_rig_report_json",
        "niagara_vfx": "build_niagara_report_json",
        "audio": "build_audio_report_json",
        "widgets_ui": "build_widget_report_json",
    }
    method_name = method_by_domain.get(domain)
    if not method_name or not hasattr(bridge, method_name):
        if hasattr(bridge, "build_unknown_validator_json"):
            return parse_report(
                bridge.build_unknown_validator_json(domain, asset_path, "No deterministic validator exists for this asset class"),
                domain,
                asset_path,
            )
        return {
            "domain": "unknown",
            "asset_path": asset_path,
            "status": "unknown",
            "reason": "No deterministic validator exists for this asset class",
        }
    return parse_report(getattr(bridge, method_name)(asset), domain, asset_path)


def render_widget_visuals(asset, output_dir):
    bridge = getattr(unreal, "CodexAssetAutomationBPLibrary", None)
    if bridge is None or not hasattr(bridge, "render_widget_preview_images_json"):
        return {
            "status": "failed",
            "visual_images": [{
                "kind": "widget_umg_render",
                "asset": asset.get_path_name() if asset else "",
                "status": "failed",
                "reason": "CodexAssetAutomationBPLibrary.render_widget_preview_images_json is unavailable",
            }],
            "visual_rendered_count": 0,
        }
    return parse_report(bridge.render_widget_preview_images_json(asset, output_dir), "widgets_ui", asset.get_path_name())


def render_material_visuals(asset, output_dir, domain):
    bridge = getattr(unreal, "CodexAssetAutomationBPLibrary", None)
    if bridge is None or not hasattr(bridge, "render_material_observation_images_json"):
        return {
            "status": "failed",
            "visual_images": [{
                "kind": "material_graph_summary",
                "asset": asset.get_path_name() if asset else "",
                "status": "failed",
                "reason": "CodexAssetAutomationBPLibrary.render_material_observation_images_json is unavailable",
            }],
            "visual_rendered_count": 0,
        }
    return parse_report(bridge.render_material_observation_images_json(asset, output_dir), domain, asset.get_path_name())


def render_niagara_visuals(asset, output_dir):
    bridge = getattr(unreal, "CodexAssetAutomationBPLibrary", None)
    if bridge is None or not hasattr(bridge, "render_niagara_observation_images_json"):
        return {
            "status": "failed",
            "visual_images": [{
                "kind": "niagara_system_summary",
                "asset": asset.get_path_name() if asset else "",
                "status": "failed",
                "reason": "CodexAssetAutomationBPLibrary.render_niagara_observation_images_json is unavailable",
            }],
            "visual_rendered_count": 0,
        }
    return parse_report(bridge.render_niagara_observation_images_json(asset, output_dir), "niagara_vfx", asset.get_path_name())


def render_animation_visuals(asset, output_dir):
    bridge = getattr(unreal, "CodexAssetAutomationBPLibrary", None)
    if bridge is None or not hasattr(bridge, "render_animation_observation_images_json"):
        return {
            "status": "failed",
            "visual_images": [{
                "kind": "animation_editor_thumbnail_render",
                "asset": asset.get_path_name() if asset else "",
                "status": "failed",
                "reason": "CodexAssetAutomationBPLibrary.render_animation_observation_images_json is unavailable",
            }],
            "visual_rendered_count": 0,
        }
    return parse_report(bridge.render_animation_observation_images_json(asset, output_dir), "animations", asset.get_path_name())


def render_audio_visuals(asset, output_dir):
    bridge = getattr(unreal, "CodexAssetAutomationBPLibrary", None)
    if bridge is None or not hasattr(bridge, "render_audio_observation_images_json"):
        return {
            "status": "failed",
            "visual_images": [{
                "kind": "sound_live_playback_probe",
                "asset": asset.get_path_name() if asset else "",
                "status": "failed",
                "reason": "CodexAssetAutomationBPLibrary.render_audio_observation_images_json is unavailable",
            }],
            "visual_rendered_count": 0,
            "playback_probe": {
                "status": "failed",
                "reason": "CodexAssetAutomationBPLibrary.render_audio_observation_images_json is unavailable",
            },
        }
    return parse_report(bridge.render_audio_observation_images_json(asset, output_dir), "audio", asset.get_path_name())


def is_rendered_visual(image):
    return isinstance(image, dict) and image.get("status") in ("rendered", "rendered_with_warnings")


def main():
    try:
        with open(REQUEST_PATH, "r", encoding="utf-8") as handle:
            request = json.load(handle)

        output_dir = request.get("observation_output_dir") or os.path.join(os.path.dirname(REPORT_PATH), "observations")
        os.makedirs(output_dir, exist_ok=True)
        requested_assets = request.get("assets") or []

        validation_assets = []
        root_packages = []
        dependency_packages = []
        global_issues = []
        visual_images = []
        assets_with_visuals = 0
        error_count = 0
        warning_count = 0
        waiver_required_count = 0

        for asset_path in requested_assets:
            package = normalize_package_name(asset_path)
            root_packages.append(package)
            dependency_packages.append(package)
            asset = unreal.load_asset(asset_path)
            issues = []

            if asset is None:
                add_issue(issues, "error", "asset.load_failed", f"Asset could not be loaded: {asset_path}")
                domain_report = {
                    "domain": "unknown",
                    "asset_path": asset_path,
                    "status": "failed",
                    "reason": "Asset could not be loaded",
                }
                domain = "unknown"
            else:
                domain = domain_for_asset(asset)
                domain_report = build_domain_report(asset, domain)
                if domain == "unknown":
                    add_issue(issues, "error", "asset.unsupported_class", "Asset class is not in the supported UEFN export validator set")
                if contains_unknown(domain_report):
                    add_issue(issues, "waiver_required", "validation.unknown", "Validator returned unknown status")
                if contains_failed_status(domain_report):
                    add_issue(issues, "error", "validation.failed_status", "Validator returned a failed status")

                visual_count_before_asset = len(visual_images)
                if domain == "widgets_ui":
                    widget_visual_report = render_widget_visuals(asset, output_dir)
                    runtime_navigation = widget_visual_report.get("runtime_navigation")
                    if isinstance(runtime_navigation, dict):
                        domain_report["runtime_navigation"] = runtime_navigation
                        if runtime_navigation.get("status") == "failed":
                            add_issue(
                                issues,
                                "error",
                                "widget.runtime_navigation_failed",
                                runtime_navigation.get("reason") or "Live Widget Blueprint controller navigation traversal failed",
                            )
                    else:
                        add_issue(
                            issues,
                            "error",
                            "widget.runtime_navigation_missing",
                            "Live Widget Blueprint observation did not return a runtime controller-navigation traversal report",
                        )
                    gameplay_viewport_input = widget_visual_report.get("gameplay_viewport_input")
                    if isinstance(gameplay_viewport_input, dict):
                        domain_report["gameplay_viewport_input"] = gameplay_viewport_input
                        if gameplay_viewport_input.get("status") != "checked":
                            add_issue(
                                issues,
                                "error",
                                "widget.gameplay_viewport_input_failed",
                                gameplay_viewport_input.get("reason") or "Live Widget Blueprint PIE gameplay viewport input probe did not pass",
                            )
                    else:
                        add_issue(
                            issues,
                            "error",
                            "widget.gameplay_viewport_input_missing",
                            "Live Widget Blueprint observation did not return a PIE gameplay viewport input report",
                        )
                    animation_state = widget_visual_report.get("animation_state")
                    if isinstance(animation_state, dict):
                        domain_report["animation_state"] = animation_state
                        if animation_state.get("status") == "failed":
                            add_issue(
                                issues,
                                "error",
                                "widget.animation_state_failed",
                                animation_state.get("reason") or "Live Widget Blueprint animation-state observation did not pass",
                            )
                    for image in widget_visual_report.get("visual_images", []):
                        visual_images.append(image)
                elif domain in ("materials", "material_instances", "material_functions"):
                    material_visual_report = render_material_visuals(asset, output_dir, domain)
                    for image in material_visual_report.get("visual_images", []):
                        visual_images.append(image)
                elif domain == "niagara_vfx":
                    niagara_visual_report = render_niagara_visuals(asset, output_dir)
                    for image in niagara_visual_report.get("visual_images", []):
                        visual_images.append(image)
                elif domain == "animations":
                    animation_visual_report = render_animation_visuals(asset, output_dir)
                    for image in animation_visual_report.get("visual_images", []):
                        visual_images.append(image)
                    animation_preview_frames = [
                        image for image in animation_visual_report.get("visual_images", [])
                        if isinstance(image, dict)
                        and image.get("kind") == "animation_lit_preview_scene_frame"
                        and is_rendered_visual(image)
                    ]
                    if len(animation_preview_frames) < 3:
                        add_issue(
                            issues,
                            "error",
                            "animation.live_preview_scene_frames_missing",
                            "Live animation observation must render start/mid/end preview-scene frames through the editor C++ bridge",
                        )
                elif domain == "audio":
                    audio_visual_report = render_audio_visuals(asset, output_dir)
                    playback_probe = audio_visual_report.get("playback_probe")
                    if isinstance(playback_probe, dict):
                        domain_report["live_playback_probe"] = playback_probe
                        if playback_probe.get("status") != "checked":
                            add_issue(
                                issues,
                                "error",
                                "audio.live_playback_probe_failed",
                                playback_probe.get("reason") or "Live SoundWave playback probe did not pass",
                            )
                    else:
                        add_issue(
                            issues,
                            "error",
                            "audio.live_playback_probe_missing",
                            "Live SoundWave observation did not return a playback probe report",
                        )
                    for image in audio_visual_report.get("visual_images", []):
                        visual_images.append(image)
                has_rendered_visual = any(
                    is_rendered_visual(image)
                    for image in visual_images[visual_count_before_asset:]
                )
                if has_rendered_visual:
                    assets_with_visuals += 1

            for issue in issues:
                if issue.get("severity") == "error":
                    error_count += 1
                elif issue.get("severity") == "warning":
                    warning_count += 1
                elif issue.get("severity") == "waiver_required":
                    waiver_required_count += 1

            validation_assets.append({
                "requested_path": asset_path,
                "package": package,
                "object_path": asset.get_path_name() if asset else asset_path,
                "asset_class": asset.get_class().get_name() if asset else "",
                "domain": domain,
                "status": "checked" if asset else "failed",
                "ready": len([x for x in issues if x.get("severity") in ("error", "waiver_required")]) == 0,
                "error_count": len([x for x in issues if x.get("severity") == "error"]),
                "warning_count": len([x for x in issues if x.get("severity") == "warning"]),
                "waiver_required_count": len([x for x in issues if x.get("severity") == "waiver_required"]),
                "issues": issues,
                "domain_report": domain_report,
            })

        validation_ready = error_count == 0 and waiver_required_count == 0
        visual_rendered_count = len([x for x in visual_images if is_rendered_visual(x)])
        visual_warning_count = len([x for x in visual_images if isinstance(x, dict) and x.get("status") == "rendered_with_warnings"])
        failed_visuals = [x for x in visual_images if isinstance(x, dict) and not is_rendered_visual(x)]
        widget_assets = [x for x in validation_assets if x.get("domain") == "widgets_ui"]
        material_assets = [x for x in validation_assets if x.get("domain") in ("materials", "material_instances", "material_functions")]
        niagara_assets = [x for x in validation_assets if x.get("domain") == "niagara_vfx"]
        animation_assets = [x for x in validation_assets if x.get("domain") == "animations"]
        audio_assets = [x for x in validation_assets if x.get("domain") == "audio"]
        all_assets_have_visuals = assets_with_visuals == len(requested_assets) and assets_with_visuals > 0
        if not validation_ready:
            observation_status = "failed"
            observation_status_reason = "Validation has errors, waivers, or unknowns; observation bundles cannot pass without validation-ready assets."
        elif failed_visuals:
            observation_status = "failed"
            observation_status_reason = f"{len(failed_visuals)} visual evidence item(s) failed to render."
        elif not all_assets_have_visuals:
            observation_status = "failed"
            observation_status_reason = f"{assets_with_visuals} of {len(requested_assets)} requested asset(s) produced rendered visual evidence."
        elif visual_warning_count > 0:
            observation_status = "observation_bundle_ready_with_warnings"
            observation_status_reason = f"All requested assets produced rendered visual evidence, with {visual_warning_count} warning visual(s)."
        else:
            observation_status = "observation_bundle_ready"
            observation_status_reason = "Validation passed and every requested asset produced rendered visual evidence."

        report = {
            "schema_version": "1.0.0",
            "mode": "observe",
            "runtime": "live_unreal_editor_python",
            "status": observation_status,
            "status_reason": observation_status_reason,
            "validation": {
                "schema_version": "1.0.0",
                "mode": "validate",
                "runtime": "live_unreal_editor_python",
                "unknown_is_pass": False,
                "status": "passed" if validation_ready else "failed",
                "ready": validation_ready,
                "error_count": error_count,
                "warning_count": warning_count,
                "waiver_required_count": waiver_required_count,
                "global_issues": global_issues,
                "assets": validation_assets,
                "root_packages": sorted(set(root_packages)),
                "dependency_packages": sorted(set(dependency_packages)),
            },
            "observation_output_dir": output_dir,
            "thumbnail_images": [],
            "thumbnail_image_count": 0,
            "thumbnail_rendered_count": 0,
            "visual_images": visual_images,
            "visual_image_count": len(visual_images),
            "visual_rendered_count": visual_rendered_count,
            "visual_warning_count": visual_warning_count,
            "visual_failed_count": len(failed_visuals),
            "assets_with_visuals": assets_with_visuals,
            "visual_status": ("rendered_with_warnings" if visual_warning_count > 0 else "rendered") if all_assets_have_visuals and not failed_visuals else ("failed" if failed_visuals and visual_rendered_count == 0 else "partial"),
            "visual_reason": "Live editor observation uses the CodexAssetAutomation C++ bridge for material graph diagrams, UE material thumbnail previews, material preview-scene renders, material instance override/parent preview comparison diagrams, Niagara emitter/renderer/material/spawn/bounds summary diagrams, UMG FWidgetRenderer Widget Blueprint rendered previews, live Slate virtual-window controller navigation traversal, PIE/gameplay-viewport Widget Blueprint input probes, AnimSequence editor thumbnail renders, explicit start/mid/end animation preview-scene frames through a real USkeletalMeshComponent single-node playback path, and opt-in SoundWave UAudioComponent playback probes when the editor is launched without -NoSound. Other non-editor-only observation views remain covered by commandlet observe.",
            "required_visual_views": [
                "front",
                "back",
                "left",
                "right",
                "top",
                "bottom",
                "three_quarter",
                "wireframe",
                "collision",
                "uv",
                "material_graph",
                "material_instance_parameters",
                "material_preview_thumbnail",
                "material_preview_scene_render",
                "material_instance_parent_preview_comparison",
                "niagara_system_summary",
                "niagara_emitters_renderers_spawn",
                "animation_editor_thumbnail_render",
                "animation_lit_preview_scene_frame",
                "sound_live_playback_probe",
                "widget_render_1280x720",
                "widget_render_1920x1080",
            ],
            "widget_asset_count": len(widget_assets),
            "material_asset_count": len(material_assets),
            "niagara_asset_count": len(niagara_assets),
            "animation_asset_count": len(animation_assets),
            "audio_asset_count": len(audio_assets),
            "enable_audio_playback": bool(request.get("enable_audio_playback")),
        }
        write_report(report)
    except Exception:
        write_report({
            "schema_version": "1.0.0",
            "mode": "observe",
            "runtime": "live_unreal_editor_python",
            "status": "failed",
            "error": traceback.format_exc(),
        })
        raise


main()
""".Replace("__REQUEST_PATH__", JsonSerializer.Serialize(requestPath))
            .Replace("__REPORT_PATH__", JsonSerializer.Serialize(reportPath));
    }

    private static string BuildLiveEditorValidationPython(string requestPath, string reportPath)
    {
        return """
import json
import hashlib
import os
import traceback

import unreal

REQUEST_PATH = __REQUEST_PATH__
REPORT_PATH = __REPORT_PATH__
STATIC_MESH_VERTEX_LIMIT = 20000


def write_report(report):
    os.makedirs(os.path.dirname(REPORT_PATH), exist_ok=True)
    with open(REPORT_PATH, "w", encoding="utf-8") as handle:
        json.dump(report, handle, indent=2, sort_keys=True)


def add_issue(issues, severity, code, message):
    issues.append({
        "severity": severity,
        "code": code,
        "message": message,
    })


def normalize_package_name(asset_path):
    if "." in asset_path:
        return asset_path.split(".", 1)[0]
    return asset_path


def domain_for_asset(asset):
    if asset is None:
        return "unknown"
    class_name = asset.get_class().get_name()
    if class_name in ("Texture2D", "TextureCube") or "Texture" in class_name:
        return "textures"
    if "MaterialInstance" in class_name:
        return "material_instances"
    if "MaterialFunction" in class_name:
        return "material_functions"
    if class_name == "Material":
        return "materials"
    if class_name == "StaticMesh":
        return "static_meshes"
    if class_name == "SkeletalMesh":
        return "skeletal_meshes"
    if class_name == "AnimSequence":
        return "animations"
    if class_name == "SoundWave":
        return "audio"
    if "WidgetBlueprint" in class_name:
        return "widgets_ui"
    if "ControlRig" in class_name:
        return "control_rig"
    if "Niagara" in class_name:
        return "niagara_vfx"
    return "unknown"


def parse_report(report_text, domain, asset_path):
    try:
        parsed = json.loads(report_text)
        if isinstance(parsed, dict):
            return parsed
    except Exception:
        pass
    return {
        "domain": domain,
        "asset_path": asset_path,
        "status": "unknown",
        "reason": "Validator returned invalid JSON",
    }


def build_domain_report(asset, domain):
    bridge = getattr(unreal, "CodexAssetAutomationBPLibrary", None)
    if bridge is None:
        return {
            "domain": domain,
            "asset_path": asset.get_path_name() if asset else "",
            "status": "unknown",
            "reason": "CodexAssetAutomationBPLibrary is not available in the live editor runtime",
        }

    method_by_domain = {
        "static_meshes": "build_static_mesh_deep_report_json",
        "textures": "build_texture_report_json",
        "materials": "build_material_report_json",
        "material_instances": "build_material_report_json",
        "material_functions": "build_material_report_json",
        "skeletal_meshes": "build_skeletal_mesh_report_json",
        "animations": "build_animation_report_json",
        "control_rig": "build_control_rig_report_json",
        "niagara_vfx": "build_niagara_report_json",
        "audio": "build_audio_report_json",
        "widgets_ui": "build_widget_report_json",
    }
    method_name = method_by_domain.get(domain)
    if not method_name or not hasattr(bridge, method_name):
        if hasattr(bridge, "build_unknown_validator_json"):
            return parse_report(
                bridge.build_unknown_validator_json(domain, asset.get_path_name() if asset else "", "No deterministic validator exists for this asset class"),
                domain,
                asset.get_path_name() if asset else "",
            )
        return {
            "domain": "unknown",
            "asset_path": asset.get_path_name() if asset else "",
            "status": "unknown",
            "reason": "No deterministic validator exists for this asset class",
        }
    return parse_report(getattr(bridge, method_name)(asset), domain, asset.get_path_name())


def contains_unknown(value):
    if value is None:
        return True
    if isinstance(value, dict):
        status = str(value.get("status", ""))
        if "unknown" in status:
            return True
        if value.get("compile_status") == "unknown":
            return True
        return any(contains_unknown(v) for v in value.values())
    if isinstance(value, list):
        return any(contains_unknown(v) for v in value)
    if isinstance(value, str):
        return value == "unknown" or "unknown" in value
    return False


def contains_failed_status(value):
    if value is None:
        return True
    if isinstance(value, dict):
        if value.get("status") == "failed":
            return True
        return any(contains_failed_status(v) for v in value.values())
    if isinstance(value, list):
        return any(contains_failed_status(v) for v in value if isinstance(v, (dict, list)))
    return False


def add_policy_findings(domain_report, issues):
    if not isinstance(domain_report, dict):
        add_issue(issues, "error", "report.invalid", "Validator report is invalid")
        return

    domain = domain_report.get("domain", "unknown")
    if domain_report.get("status") == "unknown":
        add_issue(issues, "waiver_required", "validation.unknown", "Validator returned unknown status")
    if domain == "unknown":
        add_issue(issues, "error", "asset.unsupported_class", "Asset class is not in the supported UEFN export validator set")

    if domain == "static_meshes":
        vertex_count = float(domain_report.get("vertex_count", 0) or 0)
        if vertex_count > STATIC_MESH_VERTEX_LIMIT:
            add_issue(issues, "error", "uefn.static_mesh.vertex_limit", f"Static mesh has {vertex_count:.0f} vertices, above the UEFN static mesh policy limit of {STATIC_MESH_VERTEX_LIMIT}")
        if bool(domain_report.get("degenerate_triangles", False)):
            add_issue(issues, "error", "mesh.degenerate_triangles", "Static mesh contains degenerate triangles")
        if bool(domain_report.get("non_manifold_edges", False)):
            add_issue(issues, "warning", "mesh.non_manifold_edges", "Static mesh contains non-manifold edges")
        if bool(domain_report.get("flipped_normals", False)):
            add_issue(issues, "warning", "mesh.normal_orientation_mismatch", "Static mesh contains triangles whose geometric normal opposes the stored vertex normals")
        normals_tangents = domain_report.get("normals_tangents")
        if isinstance(normals_tangents, dict):
            invalid_normal_count = float(normals_tangents.get("invalid_normal_count", 0) or 0)
            invalid_tangent_count = float(normals_tangents.get("invalid_tangent_count", 0) or 0)
            if invalid_normal_count > 0:
                add_issue(issues, "error", "mesh.invalid_normals", f"Static mesh source MeshDescription contains {invalid_normal_count:.0f} non-finite or zero-length normals")
            if invalid_tangent_count > 0:
                add_issue(issues, "warning", "mesh.invalid_tangents", f"Static mesh source MeshDescription contains {invalid_tangent_count:.0f} non-finite or zero-length tangents; UE render data may rebuild tangents, but source data requires review")
        if float(domain_report.get("simple_collision_count", 1) or 0) <= 0:
            add_issue(issues, "warning", "collision.simple_missing", "Static mesh has no simple collision primitives")
        lightmap = domain_report.get("lightmap_uv_channel")
        if isinstance(lightmap, dict) and lightmap.get("status") == "failed":
            add_issue(issues, "error", "static_mesh.lightmap_uv_channel_unavailable", "Static mesh lightmap coordinate index is unavailable")

    elif domain == "textures":
        if domain_report.get("power_of_two") is False:
            add_issue(issues, "warning", "texture.non_power_of_two", "Texture dimensions are not power-of-two")
        dimensions = domain_report.get("dimensions")
        if isinstance(dimensions, dict) and (float(dimensions.get("width", 0) or 0) > 2048 or float(dimensions.get("height", 0) or 0) > 2048):
            add_issue(issues, "warning", "texture.switch_size_review", "Texture exceeds 2048 pixels on at least one axis; review Nintendo Switch budget")

    elif domain in ("materials", "material_instances"):
        compile_status = domain_report.get("compile_status")
        if compile_status and compile_status != "passed":
            add_issue(issues, "waiver_required" if compile_status == "unknown" else "error", "material.compile_status", f"Material compile status is {compile_status}")
        if domain == "materials":
            graph = domain_report.get("graph")
            if isinstance(graph, dict):
                node_count = float(graph.get("node_count", 0) or 0)
                inputs = graph.get("material_inputs") if isinstance(graph.get("material_inputs"), list) else []
                has_connected_input = any(bool(item.get("connected")) for item in inputs if isinstance(item, dict))
                if graph.get("status") == "extracted" and node_count <= 0 and not has_connected_input:
                    add_issue(issues, "error", "material.graph_empty", "Material graph has no nodes and no connected root inputs")

    elif domain == "material_functions":
        validation_status = domain_report.get("validation_status")
        if validation_status and validation_status != "passed":
            add_issue(issues, "error", "material_function.validation_status", f"Material function validation status is {validation_status}")
        graph = domain_report.get("graph")
        if isinstance(graph, dict):
            node_count = float(graph.get("node_count", 0) or 0)
            output_count = float(graph.get("function_output_count", 0) or 0)
            input_count = float(graph.get("function_input_count", 0) or 0)
            if graph.get("status") != "extracted":
                add_issue(issues, "error", "material_function.graph_unavailable", "Material function graph could not be extracted")
            if node_count <= 0:
                add_issue(issues, "error", "material_function.graph_empty", "Material function graph has no expression nodes")
            if output_count <= 0:
                add_issue(issues, "error", "material_function.output_missing", "Material function exposes no function output")
            if domain_report.get("usage") == "MaterialLayerBlend" and input_count < 2:
                add_issue(issues, "error", "material_function.layer_blend_inputs_missing", "Material layer blend function exposes fewer than two material-attribute inputs")
        else:
            add_issue(issues, "error", "material_function.graph_missing", "Material function report is missing graph data")

    elif domain == "skeletal_meshes":
        skin_weights = domain_report.get("skin_weights")
        if isinstance(skin_weights, dict) and float(skin_weights.get("unweighted_vertices", 0) or 0) > 0:
            add_issue(issues, "error", "skeletal.unweighted_vertices", "Skeletal mesh has unweighted vertices")
        material_slots = domain_report.get("material_slots")
        if isinstance(material_slots, dict) and float(material_slots.get("unknown_material_triangle_count", 0) or 0) > 0:
            add_issue(issues, "warning", "skeletal.material_slots_unresolved", f"Skeletal mesh has {float(material_slots.get('unknown_material_triangle_count', 0) or 0):.0f} LOD0 triangles whose section material could not be resolved to a material asset")

    elif domain == "niagara_vfx":
        emitters = domain_report.get("emitters")
        if isinstance(emitters, dict) and emitters.get("status") == "failed":
            add_issue(
                issues,
                "error",
                emitters.get("issue_code") or "niagara.emitters_failed",
                emitters.get("reason") or "Niagara emitter validation failed")
        spawn_rate = domain_report.get("spawn_rate")
        if isinstance(spawn_rate, dict) and spawn_rate.get("status") == "failed":
            add_issue(
                issues,
                "error",
                spawn_rate.get("issue_code") or "niagara.spawn_rate_failed",
                spawn_rate.get("reason") or "Niagara spawn-rate validation failed")

    elif domain == "widgets_ui":
        navigation = domain_report.get("controller_navigation")
        if isinstance(navigation, dict):
            focusable_count = float(navigation.get("focusable_widget_count", 0) or 0)
            focusable_missing = float(navigation.get("focusable_without_explicit_navigation_count", 0) or 0)
            if navigation.get("status") == "checked_with_warnings" or (focusable_count > 1 and focusable_missing > 0):
                add_issue(
                    issues,
                    "warning",
                    "widget.controller_navigation_missing",
                    "Widget blueprint has multiple focusable widgets without explicit controller navigation coverage")

    if contains_unknown(domain_report):
        add_issue(issues, "waiver_required", "validation.unknown_fields", "Report contains one or more explicit unknown fields")
    if contains_failed_status(domain_report):
        add_issue(issues, "error", "validation.failed_fields", "Report contains one or more failed validator sections")


def count_issues(issues):
    return (
        sum(1 for issue in issues if issue.get("severity") == "error"),
        sum(1 for issue in issues if issue.get("severity") == "warning"),
        sum(1 for issue in issues if issue.get("severity") == "waiver_required"),
    )


def main():
    with open(REQUEST_PATH, "r", encoding="utf-8") as handle:
        request = json.load(handle)

    asset_paths = request.get("assets") or []
    report = {
        "schema_version": "1.0.0",
        "mode": "validate",
        "runtime": "live_unreal_editor_python",
        "engine_version": str(unreal.SystemLibrary.get_engine_version()),
        "unknown_is_pass": False,
        "global_issues": [],
        "assets": [],
        "root_packages": [],
        "dependency_packages": [],
        "external_dependency_packages": [],
    }
    total_errors = 0
    total_warnings = 0
    total_waivers = 0

    if not asset_paths:
        add_issue(report["global_issues"], "error", "request.assets_empty", "Request contains no assets")
        total_errors += 1

    for asset_path in asset_paths:
        asset_record = {"requested_path": asset_path}
        try:
            asset = unreal.load_asset(asset_path)
        except Exception:
            asset = None
        if asset is None:
            issues = []
            add_issue(issues, "error", "asset.load_failed", "Asset could not be resolved or loaded")
            asset_record.update({
                "status": "failed",
                "ready": False,
                "error_count": 1,
                "warning_count": 0,
                "waiver_required_count": 0,
                "issues": issues,
            })
            total_errors += 1
            report["assets"].append(asset_record)
            continue

        domain = domain_for_asset(asset)
        package_name = normalize_package_name(asset_path)
        if package_name not in report["root_packages"]:
            report["root_packages"].append(package_name)
        if package_name not in report["dependency_packages"]:
            report["dependency_packages"].append(package_name)

        domain_report = build_domain_report(asset, domain)
        issues = []
        add_policy_findings(domain_report, issues)
        errors, warnings, waivers = count_issues(issues)
        total_errors += errors
        total_warnings += warnings
        total_waivers += waivers
        asset_record.update({
            "package": package_name,
            "object_path": asset.get_path_name(),
            "asset_class": asset.get_class().get_name(),
            "domain": domain,
            "status": "failed" if errors else ("waiver_required" if waivers else "checked"),
            "ready": errors == 0 and waivers == 0,
            "error_count": errors,
            "warning_count": warnings,
            "waiver_required_count": waivers,
            "issues": issues,
            "domain_report": domain_report,
        })
        report["assets"].append(asset_record)

    report["status"] = "passed" if total_errors == 0 and total_waivers == 0 else ("waiver_required" if total_errors == 0 else "failed")
    report["ready"] = total_errors == 0 and total_waivers == 0
    report["error_count"] = total_errors
    report["warning_count"] = total_warnings
    report["waiver_required_count"] = total_waivers
    write_report(report)
    if report["status"] != "passed":
        raise SystemExit(1)


try:
    main()
except SystemExit:
    raise
except Exception as exc:
    failure = {
        "schema_version": "1.0.0",
        "mode": "validate",
        "runtime": "live_unreal_editor_python",
        "status": "failed",
        "ready": False,
        "error_count": 1,
        "warning_count": 0,
        "waiver_required_count": 0,
        "global_issues": [{
            "severity": "error",
            "code": "validation.exception",
            "message": str(exc),
            "traceback": traceback.format_exc(),
        }],
        "assets": [],
    }
    write_report(failure)
    raise
""".Replace("__REQUEST_PATH__", JsonSerializer.Serialize(requestPath))
            .Replace("__REPORT_PATH__", JsonSerializer.Serialize(reportPath));
    }

    private static string BuildUefnRemoteExistingVerificationBridgePython(
        string remoteExecutionPath,
        string verifierScriptPath,
        string reportPath,
        string bridgeLogPath,
        IReadOnlyList<string> projectMarkers,
        int timeoutSeconds)
    {
        return """
import json
import os
import sys
import time
import traceback

REMOTE_EXECUTION_PATH = __REMOTE_EXECUTION_PATH__
VERIFY_SCRIPT = __VERIFY_SCRIPT__
REPORT_PATH = __REPORT_PATH__
BRIDGE_LOG_PATH = __BRIDGE_LOG_PATH__
PROJECT_MARKERS = __PROJECT_MARKERS__
TIMEOUT_SECONDS = __TIMEOUT_SECONDS__


def normalize_text(value):
    return str(value or "").replace("\\", "/").lower()


def write_bridge_log(payload):
    os.makedirs(os.path.dirname(BRIDGE_LOG_PATH), exist_ok=True)
    with open(BRIDGE_LOG_PATH, "w", encoding="utf-8") as handle:
        json.dump(payload, handle, indent=2, sort_keys=True, default=str)


def write_failure_report(code, message, extra=None):
    if os.path.exists(REPORT_PATH):
        return
    os.makedirs(os.path.dirname(REPORT_PATH), exist_ok=True)
    report = {
        "schemaVersion": "1.0.0",
        "tool": "CodexUefnTools.Cli",
        "runtime": "uefn_editor_python_remote_execution",
        "status": "failed",
        "asset_checks": [],
        "file_checks": [],
        "issues": [
            {
                "severity": "error",
                "code": code,
                "message": message,
            }
        ],
        "bridge": extra or {},
    }
    with open(REPORT_PATH, "w", encoding="utf-8") as handle:
        json.dump(report, handle, indent=2, sort_keys=True)


def fail(code, message, extra=None):
    payload = {"status": "failed", "code": code, "message": message, "extra": extra or {}}
    write_bridge_log(payload)
    write_failure_report(code, message, extra)
    print(json.dumps(payload, sort_keys=True, default=str), flush=True)
    return 1


def node_text(node):
    try:
        return normalize_text(json.dumps(node, sort_keys=True, default=str))
    except Exception:
        return normalize_text(node)


def select_matching_node(nodes):
    markers = [normalize_text(marker) for marker in PROJECT_MARKERS if normalize_text(marker)]
    for node in nodes:
        text = node_text(node)
        for marker in markers:
            if marker in text:
                selected = dict(node)
                selected["_selection_reason"] = "marker:" + marker
                return selected
    if len(nodes) == 1:
        selected = dict(nodes[0])
        selected["_selection_reason"] = "single_live_node"
        return selected
    return None


def make_remote_exec(remote_execution, bind_address):
    config = remote_execution.RemoteExecutionConfig()
    config.multicast_bind_address = bind_address
    config.multicast_group_endpoint = ("239.0.0.1", 6766)
    config.command_endpoint = ("127.0.0.1", 6776)
    return remote_execution.RemoteExecution(config)


def try_discover(remote_execution, bind_address, discovery_seconds):
    attempt = {
        "bind_address": bind_address,
        "multicast_group_endpoint": "239.0.0.1:6766",
        "command_endpoint": "127.0.0.1:6776",
        "nodes": [],
        "selected": None,
        "error": None,
    }
    remote_exec = None
    try:
        remote_exec = make_remote_exec(remote_execution, bind_address)
        remote_exec.start()
        started = time.time()
        deadline = started + discovery_seconds
        selected = None
        last_nodes = []
        while time.time() < deadline:
            nodes = list(remote_exec.remote_nodes)
            if nodes:
                last_nodes = nodes
                selected = select_matching_node(nodes)
                if selected is not None:
                    break
            time.sleep(1.0)
        attempt["nodes"] = last_nodes
        attempt["selected"] = selected
        if selected is not None:
            return remote_exec, attempt
    except Exception as exc:
        attempt["error"] = str(exc)
        attempt["traceback"] = traceback.format_exc()

    try:
        if remote_exec is not None:
            remote_exec.stop()
    except Exception:
        pass
    return None, attempt


def read_report():
    if not os.path.exists(REPORT_PATH):
        return None
    with open(REPORT_PATH, "r", encoding="utf-8") as handle:
        return json.load(handle)


def main():
    if not os.path.exists(REMOTE_EXECUTION_PATH):
        return fail("uefn.remote_execution_missing", "remote_execution.py not found: " + REMOTE_EXECUTION_PATH)
    if not os.path.exists(VERIFY_SCRIPT):
        return fail("uefn.verify_script_missing", "verification script not found: " + VERIFY_SCRIPT)

    sys.path.insert(0, os.path.dirname(REMOTE_EXECUTION_PATH))
    import remote_execution

    timeout_seconds = TIMEOUT_SECONDS if TIMEOUT_SECONDS > 0 else 1200
    discovery_seconds = min(timeout_seconds, max(15, min(60, timeout_seconds // 4)))
    remote_exec = None
    try:
        selected = None
        discovery_attempts = []
        for bind_address in ["127.0.0.1", "0.0.0.0"]:
            remote_exec, attempt = try_discover(remote_execution, bind_address, discovery_seconds)
            discovery_attempts.append(attempt)
            selected = attempt.get("selected")
            if remote_exec is not None and selected is not None:
                break

        if selected is None:
            all_nodes = []
            for attempt in discovery_attempts:
                all_nodes.extend(attempt.get("nodes") or [])
            last_nodes = all_nodes
            if not last_nodes:
                return fail(
                    "uefn.remote_node_not_found",
                    "Live UEFN Python remote execution was not discovered. Prepare the UEFN bridge, open the configured UEFN project, run the manual bridge command in the UEFN Python console if needed, then use --runtime pending-status. The UEFN commandlet runtime is diagnostic-only.",
                    {
                        "bridge_log": BRIDGE_LOG_PATH,
                        "discovery_seconds": discovery_seconds,
                        "discovery_attempts": discovery_attempts,
                        "project_markers": PROJECT_MARKERS,
                        "nodes": [],
                    },
                )
            return fail(
                "uefn.remote_node_ambiguous",
                "Multiple Python remote execution nodes were discovered but none matched the configured UEFN project.",
                {
                    "bridge_log": BRIDGE_LOG_PATH,
                    "discovery_attempts": discovery_attempts,
                    "project_markers": PROJECT_MARKERS,
                    "nodes": last_nodes,
                },
            )

        write_bridge_log({"status": "node_selected", "node": selected, "discovery_attempts": discovery_attempts})
        remote_exec.open_command_connection(selected["node_id"])
        command = VERIFY_SCRIPT.replace("\\", "/")
        result = remote_exec.run_command(command, unattended=True, exec_mode=remote_execution.MODE_EXEC_FILE, raise_on_failure=False)
        report = read_report()
        if report is None:
            for _ in range(30):
                time.sleep(1.0)
                report = read_report()
                if report is not None:
                    break

        if report is None:
            return fail(
                "uefn.report_missing",
                "Live UEFN verification finished without writing a report.",
                {"bridge_log": BRIDGE_LOG_PATH, "remote_result": result, "node": selected},
            )

        write_bridge_log({"status": "completed", "node": selected, "remote_result": result, "report_status": report.get("status")})
        if not result.get("success", False):
            return 1
        return 0 if str(report.get("status", "")).lower() == "passed" else 1
    except Exception as exc:
        return fail(
            "uefn.remote_verification_exception",
            str(exc),
            {"traceback": traceback.format_exc(), "bridge_log": BRIDGE_LOG_PATH},
        )
    finally:
        try:
            remote_exec.stop()
        except Exception:
            pass


sys.exit(main())
""".Replace("__REMOTE_EXECUTION_PATH__", JsonSerializer.Serialize(remoteExecutionPath))
            .Replace("__VERIFY_SCRIPT__", JsonSerializer.Serialize(verifierScriptPath))
            .Replace("__REPORT_PATH__", JsonSerializer.Serialize(reportPath))
            .Replace("__BRIDGE_LOG_PATH__", JsonSerializer.Serialize(bridgeLogPath))
            .Replace("__PROJECT_MARKERS__", JsonSerializer.Serialize(projectMarkers))
            .Replace("__TIMEOUT_SECONDS__", timeoutSeconds.ToString(CultureInfo.InvariantCulture));
    }

    private static string BuildUefnRemoteVerificationBridgePython(
        string uefnExe,
        string uefnProject,
        string remoteExecutionPath,
        string verifierScriptPath,
        string reportPath,
        string uefnProcessLogPath,
        IReadOnlyList<string> projectMarkers,
        int timeoutSeconds)
    {
        return """
import json
import os
import subprocess
import sys
import time
import traceback

UEFN_EXE = __UEFN_EXE__
UEFN_PROJECT = __UEFN_PROJECT__
REMOTE_EXECUTION_PATH = __REMOTE_EXECUTION_PATH__
VERIFY_SCRIPT = __VERIFY_SCRIPT__
REPORT_PATH = __REPORT_PATH__
UEFN_PROCESS_LOG_PATH = __UEFN_PROCESS_LOG_PATH__
PROJECT_MARKERS = __PROJECT_MARKERS__
TIMEOUT_SECONDS = __TIMEOUT_SECONDS__


def normalize_text(value):
    return str(value or "").replace("\\", "/").lower()


def write_failure_report(code, message, extra=None):
    if os.path.exists(REPORT_PATH):
        return
    os.makedirs(os.path.dirname(REPORT_PATH), exist_ok=True)
    report = {
        "schemaVersion": "1.0.0",
        "tool": "CodexUefnTools.Cli",
        "runtime": "uefn_editor_python_remote_execution",
        "status": "failed",
        "asset_checks": [],
        "file_checks": [],
        "issues": [
            {
                "severity": "error",
                "code": code,
                "message": message,
            }
        ],
        "bridge": extra or {},
    }
    with open(REPORT_PATH, "w", encoding="utf-8") as handle:
        json.dump(report, handle, indent=2, sort_keys=True)


def fail(code, message, extra=None):
    write_failure_report(code, message, extra)
    print(json.dumps({"status": "failed", "code": code, "message": message, "extra": extra or {}}, sort_keys=True), flush=True)
    return 1


def node_text(node):
    try:
        return normalize_text(json.dumps(node, sort_keys=True, default=str))
    except Exception:
        return normalize_text(node)


def select_matching_node(nodes, started_pid):
    markers = [normalize_text(marker) for marker in PROJECT_MARKERS if normalize_text(marker)]
    for node in nodes:
        text = node_text(node)
        if str(started_pid) in text:
            node["_selection_reason"] = "process_id"
            return node
        for marker in markers:
            if marker in text:
                node["_selection_reason"] = f"marker:{marker}"
                return node
    return None


def read_report_status():
    if not os.path.exists(REPORT_PATH):
        return None
    with open(REPORT_PATH, "r", encoding="utf-8") as handle:
        return json.load(handle)


def main():
    if not os.path.exists(UEFN_EXE):
        return fail("uefn.executable_missing", f"UEFN executable not found: {UEFN_EXE}")
    if not os.path.exists(UEFN_PROJECT):
        return fail("uefn.project_missing", f"UEFN project not found: {UEFN_PROJECT}")
    if not os.path.exists(REMOTE_EXECUTION_PATH):
        return fail("uefn.remote_execution_missing", f"remote_execution.py not found: {REMOTE_EXECUTION_PATH}")
    if not os.path.exists(VERIFY_SCRIPT):
        return fail("uefn.verify_script_missing", f"verification script not found: {VERIFY_SCRIPT}")

    sys.path.insert(0, os.path.dirname(REMOTE_EXECUTION_PATH))
    import remote_execution

    timeout_seconds = TIMEOUT_SECONDS if TIMEOUT_SECONDS > 0 else 1200
    fallback_seconds = min(120, max(45, timeout_seconds // 4))
    os.makedirs(os.path.dirname(UEFN_PROCESS_LOG_PATH), exist_ok=True)
    log_handle = open(UEFN_PROCESS_LOG_PATH, "w", encoding="utf-8", errors="replace")
    process = None
    remote_exec = None

    try:
        creationflags = 0
        if os.name == "nt":
            creationflags = getattr(subprocess, "CREATE_NO_WINDOW", 0)
        process = subprocess.Popen(
            [UEFN_EXE, UEFN_PROJECT, "-NoSplash", "-NoSound", "-unattended"],
            cwd=os.path.dirname(UEFN_PROJECT),
            stdout=log_handle,
            stderr=subprocess.STDOUT,
            creationflags=creationflags,
        )
        print(json.dumps({"status": "launching", "pid": process.pid, "uefn_log": UEFN_PROCESS_LOG_PATH}), flush=True)

        config = remote_execution.RemoteExecutionConfig()
        config.multicast_bind_address = "127.0.0.1"
        config.multicast_group_endpoint = ("239.0.0.1", 6766)
        config.command_endpoint = ("127.0.0.1", 6776)

        remote_exec = remote_execution.RemoteExecution(config)
        remote_exec.start()

        started = time.time()
        deadline = started + timeout_seconds
        selected = None
        last_nodes = []
        while time.time() < deadline:
            if process.poll() is not None:
                return fail(
                    "uefn.exited_before_verification",
                    f"UEFN exited before verification could run, exit code {process.returncode}",
                    {"uefn_process_log": UEFN_PROCESS_LOG_PATH, "nodes": last_nodes},
                )
            nodes = list(remote_exec.remote_nodes)
            if nodes:
                last_nodes = nodes
                selected = select_matching_node(nodes, process.pid)
                if selected is not None:
                    break
                if len(nodes) == 1 and (time.time() - started) >= fallback_seconds:
                    selected = nodes[0]
                    selected["_selection_reason"] = "single_node_after_launch"
                    break
            time.sleep(1.0)

        if selected is None:
            return fail(
                "uefn.remote_node_not_found",
                "UEFN Python remote execution node was not discovered for the target project",
                {"uefn_process_log": UEFN_PROCESS_LOG_PATH, "nodes": last_nodes},
            )

        print(json.dumps({"status": "node_selected", "node": selected}, sort_keys=True, default=str), flush=True)
        remote_exec.open_command_connection(selected["node_id"])
        command = VERIFY_SCRIPT.replace("\\", "/")
        result = remote_exec.run_command(command, unattended=True, exec_mode=remote_execution.MODE_EXEC_FILE, raise_on_failure=False)
        print(json.dumps({"status": "command_result", "result": result}, sort_keys=True, default=str), flush=True)

        report = read_report_status()
        if report is None:
            for _ in range(30):
                time.sleep(1.0)
                report = read_report_status()
                if report is not None:
                    break

        if report is None:
            return fail(
                "uefn.report_missing",
                "UEFN verification command finished without writing a report",
                {"uefn_process_log": UEFN_PROCESS_LOG_PATH, "remote_result": result, "node": selected},
            )

        if not result.get("success", False):
            return 1

        return 0 if str(report.get("status", "")).lower() == "passed" else 1
    except Exception as exc:
        return fail(
            "uefn.remote_verification_exception",
            str(exc),
            {"traceback": traceback.format_exc(), "uefn_process_log": UEFN_PROCESS_LOG_PATH},
        )
    finally:
        try:
            if remote_exec is not None:
                remote_exec.stop()
        except Exception:
            pass
        try:
            if process is not None and process.poll() is None:
                process.terminate()
                try:
                    process.wait(timeout=30)
                except Exception:
                    process.kill()
        except Exception:
            pass
        try:
            log_handle.close()
        except Exception:
            pass


sys.exit(main())
""".Replace("__UEFN_EXE__", JsonSerializer.Serialize(uefnExe))
            .Replace("__UEFN_PROJECT__", JsonSerializer.Serialize(uefnProject))
            .Replace("__REMOTE_EXECUTION_PATH__", JsonSerializer.Serialize(remoteExecutionPath))
            .Replace("__VERIFY_SCRIPT__", JsonSerializer.Serialize(verifierScriptPath))
            .Replace("__REPORT_PATH__", JsonSerializer.Serialize(reportPath))
            .Replace("__UEFN_PROCESS_LOG_PATH__", JsonSerializer.Serialize(uefnProcessLogPath))
            .Replace("__PROJECT_MARKERS__", JsonSerializer.Serialize(projectMarkers))
            .Replace("__TIMEOUT_SECONDS__", timeoutSeconds.ToString(CultureInfo.InvariantCulture));
    }

    private static string BuildUefnVerificationPython(string requestPath, string reportPath)
    {
        return """
import json
import hashlib
import os
import traceback

import unreal

REQUEST_PATH = __REQUEST_PATH__
REPORT_PATH = __REPORT_PATH__


def write_report(report):
    os.makedirs(os.path.dirname(REPORT_PATH), exist_ok=True)
    with open(REPORT_PATH, "w", encoding="utf-8") as handle:
        json.dump(report, handle, indent=2, sort_keys=True)


def normalize_asset_path(asset_path):
    if "." in asset_path.rsplit("/", 1)[-1]:
        return asset_path.rsplit(".", 1)[0]
    return asset_path


def unique(values):
    seen = set()
    result = []
    for value in values:
        if not value:
            continue
        key = value.lower()
        if key in seen:
            continue
        seen.add(key)
        result.append(value)
    return result


def normalize_mount(mount):
    return str(mount or "").strip().strip("/")


def expected_mounts_lower(request):
    return set(
        normalize_mount(mount).lower()
        for mount in request.get("uefn_project_mounts", [])
        if normalize_mount(mount)
    )


def safe_scan_directory(directory, request):
    normalized = "/" + str(directory or "").strip("/")
    parts = [part for part in normalized.strip("/").split("/") if part]
    if len(parts) < 2:
        return False, "refusing_broad_mount_root_scan"
    expected = expected_mounts_lower(request)
    if expected and parts[0].lower() not in expected:
        return False, "directory_not_under_expected_project_mount"
    return True, ""


def asset_path_candidates(asset_path, request):
    normalized = normalize_asset_path(asset_path)
    candidates = []
    if normalized.startswith("/Game/"):
        relative_path = normalized[len("/Game/"):]
        for mount in request.get("uefn_project_mounts", []):
            mount_name = normalize_mount(mount)
            if mount_name:
                candidates.append(f"/{mount_name}/{relative_path}")
    candidates.append(normalized)
    return unique(candidates)


def object_path_candidates(package_path):
    name = package_path.rsplit("/", 1)[-1]
    return unique([package_path, package_path + "." + name])


def scan_candidate_paths(candidates, request):
    directories = unique([candidate.rsplit("/", 1)[0] for candidate in candidates if "/" in candidate])
    results = []
    if not directories:
        return results
    for directory in directories:
        safe, reason = safe_scan_directory(directory, request)
        result = {
            "directory": directory,
            "safe": safe,
            "skipped": not safe,
            "reason": reason,
        }
        if safe:
            try:
                registry = unreal.AssetRegistryHelpers.get_asset_registry()
                registry.scan_paths_synchronous([directory], False)
                result["scan_succeeded"] = True
            except Exception as exc:
                result["scan_succeeded"] = False
                result["scan_error"] = str(exc)
        results.append(result)
    return results


def load_asset(candidates):
    for base_candidate in candidates:
        for candidate in object_path_candidates(base_candidate):
            try:
                loaded = unreal.load_asset(candidate)
                if loaded is not None:
                    return loaded, candidate
            except Exception:
                pass
            try:
                loaded = unreal.EditorAssetLibrary.load_asset(candidate)
                if loaded is not None:
                    return loaded, candidate
            except Exception:
                pass
    return None, candidates[0] if candidates else ""


def path_is_under(path, root):
    if not path or not root:
        return False
    try:
        return os.path.commonpath([os.path.abspath(path), os.path.abspath(root)]) == os.path.abspath(root)
    except Exception:
        return False


def sha256_file(path):
    digest = hashlib.sha256()
    with open(path, "rb") as handle:
        while True:
            chunk = handle.read(1024 * 1024)
            if not chunk:
                break
            digest.update(chunk)
    return digest.hexdigest()


def normalize_fs_path(path):
    if not path:
        return ""
    try:
        return os.path.normcase(os.path.abspath(os.path.normpath(path)))
    except Exception:
        return str(path).replace("\\", "/").rstrip("/").lower()


def paths_equal(left, right):
    return bool(left and right and normalize_fs_path(left) == normalize_fs_path(right))


def call_unreal_path(names):
    for name in names:
        try:
            func = getattr(unreal.Paths, name, None)
            if callable(func):
                value = func()
                if value:
                    return str(value)
        except Exception:
            pass
    return ""


def read_json_file(path):
    if not path or not os.path.exists(path):
        return None
    try:
        with open(path, "r", encoding="utf-8") as handle:
            return json.load(handle)
    except Exception:
        return None


def build_project_context(request):
    expected_project = request.get("uefn_project") or ""
    expected_content = request.get("uefn_content_path") or ""
    expected_mounts = [normalize_mount(mount) for mount in request.get("uefn_project_mounts", [])]
    expected_mounts = [mount for mount in expected_mounts if mount]
    requested_bridge = request.get("verification_bridge") or {}
    bridge_status_path = requested_bridge.get("http_bridge_status_path") or ""
    bridge_status = read_json_file(bridge_status_path)
    bridge_script = ""
    bridge_script_dir = ""
    if isinstance(bridge_status, dict):
        bridge_script = str(bridge_status.get("script") or "")
        bridge_script_dir = str(bridge_status.get("script_dir") or "")
    bridge_script_under_expected_content = False
    if expected_content and bridge_script_dir:
        bridge_script_under_expected_content = path_is_under(bridge_script_dir, expected_content)
    if expected_content and bridge_script and not bridge_script_under_expected_content:
        bridge_script_under_expected_content = path_is_under(bridge_script, expected_content)
    project_file = call_unreal_path(["project_file_path", "get_project_file_path"])
    project_dir = call_unreal_path(["project_dir", "get_project_dir"])
    project_content = call_unreal_path(["project_content_dir", "get_project_content_dir"])
    identity_verified = False
    identity_reason = ""
    mount_checks = []
    if expected_project and project_file and paths_equal(project_file, expected_project):
        identity_verified = True
        identity_reason = "project_file_path"
    elif expected_content and project_content and paths_equal(project_content, expected_content):
        identity_verified = True
        identity_reason = "project_content_dir"
    elif expected_project and project_dir and paths_equal(project_dir, os.path.dirname(expected_project)):
        identity_verified = True
        identity_reason = "project_dir"
    elif bridge_script_under_expected_content:
        identity_verified = True
        identity_reason = "http_bridge_script_under_expected_content"
    if not identity_verified:
        for mount_name in expected_mounts:
            root = "/" + mount_name
            check = {
                "mount": mount_name,
                "root": root,
                "probe_policy": "skipped",
                "reason": "broad UEFN mount Asset Registry and EditorAssetLibrary probes are disabled because they can freeze or crash pak-heavy UEFN projects",
            }
            mount_checks.append(check)

    return {
        "expected_project": expected_project,
        "expected_content_path": expected_content,
        "expected_content_path_exists": os.path.isdir(expected_content) if expected_content else False,
        "expected_project_file_exists": os.path.isfile(expected_project) if expected_project else False,
        "expected_mounts": expected_mounts,
        "bridge_status_path": bridge_status_path,
        "bridge_status_exists": bridge_status is not None,
        "bridge_script": bridge_script,
        "bridge_script_dir": bridge_script_dir,
        "bridge_script_under_expected_content": bridge_script_under_expected_content,
        "mount_probe_policy": "no_broad_mount_asset_registry_scans",
        "mount_checks": mount_checks,
        "project_file_path": project_file,
        "project_dir": project_dir,
        "project_content_dir": project_content,
        "identity_verified": identity_verified,
        "identity_reason": identity_reason,
    }


def check_asset_load(asset_path, request, role):
    candidates = asset_path_candidates(asset_path, request)
    scan_results = scan_candidate_paths(candidates, request)
    exists = False
    exists_path = ""
    for candidate in candidates:
        try:
            exists = bool(unreal.EditorAssetLibrary.does_asset_exist(candidate))
            if exists:
                exists_path = candidate
                break
        except Exception:
            exists = False
    loaded, loaded_path = load_asset(candidates)
    check = {
        "role": role,
        "asset": asset_path,
        "candidate_asset_paths": candidates,
        "scan_results": scan_results,
        "editor_asset_library_exists": exists,
        "editor_asset_library_path": exists_path,
        "load_path": loaded_path,
        "load_succeeded": loaded is not None,
    }
    if loaded is not None:
        check["class"] = loaded.get_class().get_name()
        try:
            check["package_name"] = loaded.get_outermost().get_name()
        except Exception:
            pass
    return check


def main():
    with open(REQUEST_PATH, "r", encoding="utf-8") as handle:
        request = json.load(handle)
    content_root = request.get("uefn_content_path") or ""
    requested_bridge = request.get("verification_bridge") or {}
    report = {
        "schemaVersion": "1.0.0",
        "tool": "CodexUefnTools.Cli",
        "runtime": os.environ.get("CODEX_UEFN_VERIFY_RUNTIME") or request.get("verification_runtime") or "uefn_python_script_commandlet",
        "request_path": REQUEST_PATH,
        "uefn_project": request.get("uefn_project"),
        "uefn_project_mounts": request.get("uefn_project_mounts", []),
        "bridge": {
            "mode": os.environ.get("CODEX_UEFN_VERIFY_BRIDGE") or requested_bridge.get("mode", ""),
            "selection": requested_bridge.get("selection", ""),
            "activation_source": os.environ.get("CODEX_UEFN_VERIFY_BRIDGE_ACTIVATION_SOURCE") or requested_bridge.get("activation_source", ""),
            "running_process_ids": requested_bridge.get("running_process_ids", []),
            "request_id": os.environ.get("CODEX_UEFN_VERIFY_ID", ""),
            "process_log": os.environ.get("CODEX_UEFN_VERIFY_PROCESS_LOG", ""),
            "pending_file": os.environ.get("CODEX_UEFN_VERIFY_PENDING_FILE", ""),
        },
        "status": "passed",
        "unknown_is_pass": False,
        "project_context": {},
        "asset_checks": [],
        "package_asset_checks": [],
        "file_checks": [],
        "issues": [],
    }
    try:
        report["project_context"] = build_project_context(request)
        if not report["project_context"].get("identity_verified"):
            report["status"] = "failed"
            report["issues"].append({
                "severity": "error",
                "code": "uefn.project_identity_unverified",
                "message": "UEFN Python did not prove that the running project matches the configured UEFN project.",
            })

        for file_entry in request.get("package_files", []):
            destination = file_entry.get("destination_file") or ""
            expected_sha256 = file_entry.get("expected_destination_sha256") or ""
            expected_size_bytes = file_entry.get("expected_destination_size_bytes")
            check = {
                "package": file_entry.get("package"),
                "destination_file": destination,
                "inside_uefn_content": path_is_under(destination, content_root),
                "exists": os.path.exists(destination),
                "expected_sha256": expected_sha256,
                "expected_size_bytes": expected_size_bytes,
                "expected_hash_source": file_entry.get("expected_destination_hash_source") or "",
            }
            if not expected_sha256:
                report["status"] = "failed"
                report["issues"].append({
                    "severity": "error",
                    "code": "uefn.expected_file_hash_missing",
                    "message": f"post-export expected file hash is missing for: {destination}",
                })
            if check["exists"]:
                check["size_bytes"] = os.path.getsize(destination)
                actual_sha256 = sha256_file(destination)
                check["sha256"] = actual_sha256
                if expected_sha256:
                    check["sha256_matches_expected"] = actual_sha256.lower() == str(expected_sha256).lower()
                    if not check["sha256_matches_expected"]:
                        report["status"] = "failed"
                        report["issues"].append({
                            "severity": "error",
                            "code": "uefn.file_hash_mismatch",
                            "message": f"migrated file hash does not match the post-export hash: {destination}",
                        })
                if expected_size_bytes is not None:
                    try:
                        check["size_matches_expected"] = int(check["size_bytes"]) == int(expected_size_bytes)
                    except Exception:
                        check["size_matches_expected"] = False
                    if not check["size_matches_expected"]:
                        report["status"] = "failed"
                        report["issues"].append({
                            "severity": "error",
                            "code": "uefn.file_size_mismatch",
                            "message": f"migrated file size does not match the post-export size: {destination}",
                        })
            else:
                report["status"] = "failed"
                report["issues"].append({
                    "severity": "error",
                    "code": "uefn.file_missing",
                    "message": f"expected migrated file missing: {destination}",
                })
            if not check["inside_uefn_content"]:
                report["status"] = "failed"
                report["issues"].append({
                    "severity": "error",
                    "code": "uefn.path_outside_content",
                    "message": f"destination is outside configured UEFN Content: {destination}",
                })
            report["file_checks"].append(check)

        for asset_path in request.get("assets", []):
            check = check_asset_load(asset_path, request, "requested_root_asset")
            if not check["load_succeeded"]:
                report["status"] = "failed"
                report["issues"].append({
                    "severity": "error",
                    "code": "uefn.asset_load_failed",
                    "message": f"asset was not loadable in UEFN: {asset_path}",
                })
            report["asset_checks"].append(check)

        seen_packages = set()
        for file_entry in request.get("package_files", []):
            package_path = file_entry.get("package") or ""
            package_key = package_path.lower()
            if not package_path or package_key in seen_packages:
                continue
            seen_packages.add(package_key)
            check = check_asset_load(package_path, request, "migrated_package_or_dependency")
            check["destination_file"] = file_entry.get("destination_file") or ""
            if not check["load_succeeded"]:
                report["status"] = "failed"
                report["issues"].append({
                    "severity": "error",
                    "code": "uefn.package_asset_load_failed",
                    "message": f"migrated package was not loadable in UEFN: {package_path}",
                })
            report["package_asset_checks"].append(check)

        write_report(report)
    except Exception as exc:
        report["status"] = "failed"
        report.setdefault("issues", []).append({
            "severity": "error",
            "code": "uefn.verification_exception",
            "message": str(exc),
            "traceback": traceback.format_exc(),
        })
        write_report(report)
        raise


main()
""".Replace("__REQUEST_PATH__", JsonSerializer.Serialize(requestPath))
            .Replace("__REPORT_PATH__", JsonSerializer.Serialize(reportPath));
    }

    private static int RunProcess(string executable, IReadOnlyList<string> args, string workingDirectory, int timeoutSeconds = 0)
    {
        var logPath = Path.Combine(StateRoot(), "logs", $"{Path.GetFileNameWithoutExtension(executable)}-{DateTimeOffset.UtcNow:yyyyMMddHHmmss}-{Guid.NewGuid():N}.log");
        var psi = new ProcessStartInfo(executable)
        {
            WorkingDirectory = workingDirectory,
            UseShellExecute = false,
            RedirectStandardOutput = true,
            RedirectStandardError = true
        };
        foreach (var arg in args)
        {
            psi.ArgumentList.Add(arg);
        }

        using var process = Process.Start(psi) ?? throw new InvalidOperationException($"Failed to start {executable}");
        var output = new StringBuilder();
        process.OutputDataReceived += (_, e) => { if (e.Data is not null) output.AppendLine(e.Data); };
        process.ErrorDataReceived += (_, e) => { if (e.Data is not null) output.AppendLine(e.Data); };
        process.BeginOutputReadLine();
        process.BeginErrorReadLine();
        if (timeoutSeconds > 0)
        {
            if (!process.WaitForExit(TimeSpan.FromSeconds(timeoutSeconds)))
            {
                try
                {
                    process.Kill(entireProcessTree: true);
                }
                catch
                {
                    // Best effort cleanup after an editor timeout.
                }
                output.AppendLine($"Process timed out after {timeoutSeconds} seconds.");
                File.WriteAllText(logPath, output.ToString());
                Console.WriteLine($"Log: {logPath}");
                return 124;
            }
            process.WaitForExit();
        }
        else
        {
            process.WaitForExit();
        }
        File.WriteAllText(logPath, output.ToString());
        Console.WriteLine($"Log: {logPath}");
        return process.ExitCode;
    }

    private static bool IsUnder(string path, string root)
    {
        if (string.IsNullOrWhiteSpace(path) || string.IsNullOrWhiteSpace(root))
        {
            return false;
        }
        var fullPath = Path.GetFullPath(path).TrimEnd(Path.DirectorySeparatorChar, Path.AltDirectorySeparatorChar) + Path.DirectorySeparatorChar;
        var fullRoot = Path.GetFullPath(root).TrimEnd(Path.DirectorySeparatorChar, Path.AltDirectorySeparatorChar) + Path.DirectorySeparatorChar;
        return fullPath.StartsWith(fullRoot, StringComparison.OrdinalIgnoreCase);
    }

    private static string NormalizeHostPathKey(string path)
    {
        if (string.IsNullOrWhiteSpace(path))
        {
            return "";
        }
        try
        {
            return Path.GetFullPath(path)
                .TrimEnd(Path.DirectorySeparatorChar, Path.AltDirectorySeparatorChar)
                .Replace(Path.AltDirectorySeparatorChar, Path.DirectorySeparatorChar)
                .ToLowerInvariant();
        }
        catch
        {
            return path.Replace('/', Path.DirectorySeparatorChar)
                .Replace('\\', Path.DirectorySeparatorChar)
                .TrimEnd(Path.DirectorySeparatorChar)
                .ToLowerInvariant();
        }
    }

    private static string HashPacketForApproval(JsonObject packet)
    {
        var clone = packet.DeepClone().AsObject();
        clone.Remove("approval");
        clone.Remove("export");
        clone.Remove("packetHash");
        return Sha256Text(clone.ToJsonString(new JsonSerializerOptions { WriteIndented = false }));
    }

    private static string Sha256File(string path)
    {
        using var stream = File.OpenRead(path);
        return Convert.ToHexString(SHA256.HashData(stream)).ToLowerInvariant();
    }

    private static string Sha256Text(string text)
    {
        return Convert.ToHexString(SHA256.HashData(Encoding.UTF8.GetBytes(text))).ToLowerInvariant();
    }
}
