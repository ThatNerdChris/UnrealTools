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
    private static JsonObject BuildUefnPackagedAutomationSurfaceDiagnostics(JsonObject config, JsonObject? hostRuntimeDiagnostics = null)
    {
        var result = new JsonObject
        {
            ["purpose"] = "summarize installed packaged UEFN automation surfaces and classify whether any currently prove package-load verification",
            ["runtime_mode_others_use"] = "live_loaded_editor_python_bridge",
            ["ue_authoring_export_runtime_is_wrong"] = false,
            ["verification_bridge_scope"] = "verification_only_no_uefn_publish",
            ["package_load_verification_runtime_proven"] = false,
            ["unknown_surfaces_are_pass"] = false
        };

        try
        {
            var installRoot = ResolveUefnInstallRoot(config);
            result["uefn_install_root"] = installRoot;
            result["packaged_plugin_directories"] = BuildUefnPackagedPluginDirectoryEvidence(installRoot);
            result["known_uplugin_descriptors"] = BuildKnownUefnPluginDescriptorEvidence(installRoot);
            result["binary_string_evidence"] = BuildUefnPackagedAutomationBinaryEvidence(installRoot);

            if (hostRuntimeDiagnostics?["live_uefn_endpoint_surface"] is JsonObject liveEndpointSurface)
            {
                result["live_endpoint_surface"] = liveEndpointSurface.DeepClone();
            }
            else if (hostRuntimeDiagnostics is not null)
            {
                result["live_endpoint_surface"] = BuildUefnLiveAutomationEndpointSurfaceDiagnostics(
                    hostRuntimeDiagnostics["running_uefn_processes"] as JsonArray ?? new JsonArray(),
                    hostRuntimeDiagnostics["python_remote_execution_socket"] as JsonObject ?? new JsonObject(),
                    hostRuntimeDiagnostics["verse_message_server"] as JsonObject ?? new JsonObject());
            }

            var liveSurface = result["live_endpoint_surface"] as JsonObject;
            var pythonRemoteSocketBound = (bool?)liveSurface?["python_remote_execution_socket_bound_by_uefn"] == true;
            var verseOnly = string.Equals((string?)liveSurface?["status"], "verse_live_edit_only_python_remote_missing", StringComparison.OrdinalIgnoreCase);
            result["status"] = pythonRemoteSocketBound
                ? "python_remote_execution_candidate_present"
                : verseOnly
                    ? "verse_live_edit_only_python_remote_missing"
                    : "packaged_surfaces_present_runtime_not_proven";
            result["package_load_verification_runtime_proven"] = false;
            result["pass_condition"] = "Only a completed in-UEFN load probe, a reachable Codex HTTP verifier started by UEFN Python, or a proven UEFN Python remote-execution command that actually loads packages can pass package-load verification.";
            result["conclusion"] = pythonRemoteSocketBound
                ? "A UEFN-owned Python remote-execution socket would be a candidate verifier path, but it still must run a real package-load probe before marking UEFN ingestion passed."
                : "Packaged UEFN contains Python, messaging, trace, and live-edit symbols/directories, but the current live session does not expose an initialized Python verifier runtime. Treat these as evidence targets, not as pass conditions.";
        }
        catch (Exception ex)
        {
            result["status"] = "failed";
            result["error"] = $"{ex.GetType().Name}: {ex.Message}";
        }

        return result;
    }

    private static JsonArray BuildUefnPackagedPluginDirectoryEvidence(string installRoot)
    {
        var entries = new[]
        {
            new
            {
                Name = "PythonScriptPlugin",
                RelativePath = Path.Combine("Engine", "Plugins", "Experimental", "PythonScriptPlugin"),
                Classification = "python_runtime_helpers_candidate_verifier_only_after_interpreter_initializes"
            },
            new
            {
                Name = "PythonFoundationPackages",
                RelativePath = Path.Combine("Engine", "Plugins", "Experimental", "PythonFoundationPackages"),
                Classification = "python_dependency_packages_not_activation_surface"
            },
            new
            {
                Name = "PythonMLPackages",
                RelativePath = Path.Combine("Engine", "Plugins", "Experimental", "PythonMLPackages"),
                Classification = "python_dependency_packages_not_activation_surface"
            },
            new
            {
                Name = "RemoteSession",
                RelativePath = Path.Combine("Engine", "Plugins", "Experimental", "RemoteSession"),
                Classification = "remote_session_transport_not_package_load_verifier"
            },
            new
            {
                Name = "UnPipe",
                RelativePath = Path.Combine("Engine", "Plugins", "Experimental", "UnPipe"),
                Classification = "pipe_transport_not_package_load_verifier"
            },
            new
            {
                Name = "PythonDependenciesPackaged",
                RelativePath = Path.Combine("FortniteGame", "Plugins", "PythonDependenciesPackaged"),
                Classification = "uefn_python_dependency_pack_not_activation_surface"
            },
            new
            {
                Name = "UEFN",
                RelativePath = Path.Combine("FortniteGame", "Plugins", "UEFN"),
                Classification = "uefn_editor_plugin_host_not_python_package_load_verifier_by_itself"
            }
        };

        var result = new JsonArray();
        foreach (var entry in entries)
        {
            var path = Path.Combine(installRoot, entry.RelativePath);
            var evidence = BuildDirectoryPresenceCheck(path);
            evidence["name"] = entry.Name;
            evidence["relative_path"] = entry.RelativePath;
            evidence["classification"] = entry.Classification;
            evidence["package_load_verification_runtime"] = false;
            result.Add(evidence);
        }

        return result;
    }

    private static JsonObject BuildKnownUefnPluginDescriptorEvidence(string installRoot)
    {
        var descriptors = new[]
        {
            Path.Combine(installRoot, "Engine", "Plugins", "Experimental", "PythonScriptPlugin", "PythonScriptPlugin.uplugin"),
            Path.Combine(installRoot, "Engine", "Plugins", "Experimental", "RemoteSession", "RemoteSession.uplugin"),
            Path.Combine(installRoot, "Engine", "Plugins", "Experimental", "UnPipe", "UnPipe.uplugin"),
            Path.Combine(installRoot, "FortniteGame", "Plugins", "PythonDependenciesPackaged", "PythonDependenciesPackaged.uplugin"),
            Path.Combine(installRoot, "FortniteGame", "Plugins", "UEFN", "UEFN.uplugin")
        };

        var files = new JsonArray();
        var existingCount = 0;
        foreach (var descriptor in descriptors)
        {
            var file = BuildFilePresenceCheck(descriptor);
            if ((bool?)file["exists"] == true)
            {
                existingCount++;
            }
            files.Add(file);
        }

        return new JsonObject
        {
            ["files"] = files,
            ["known_descriptor_count"] = descriptors.Length,
            ["existing_descriptor_count"] = existingCount,
            ["engine_experimental_descriptors_missing_in_packaged_install"] = existingCount < descriptors.Length - 1,
            ["assessment"] = "The packaged Fortnite/UEFN install can mount many engine plugins without shipping normal .uplugin descriptors for each plugin directory; descriptor presence is useful evidence but not a runtime activation proof."
        };
    }

    private static JsonObject BuildUefnPackagedAutomationBinaryEvidence(string installRoot)
    {
        var binaryRoot = Path.Combine(installRoot, "FortniteGame", "Binaries", "Win64");
        var result = new JsonObject
        {
            ["binary_root"] = binaryRoot,
            ["binary_root_exists"] = Directory.Exists(binaryRoot),
            ["classification"] = "packaged_binary_string_evidence_only",
            ["package_load_verification_runtime_proven"] = false
        };
        if (!Directory.Exists(binaryRoot))
        {
            result["status"] = "missing_binary_root";
            return result;
        }

        var patterns = new[]
        {
            "UnrealEditorFortnite-Common-*.dll",
            "UnrealEditorFortnite-Engine-*.dll",
            "UnrealEditorFortnite-PythonScriptPlugin-*.dll",
            "UnrealEditorFortnite-Valkyrie*.dll",
            "UnrealEditorFortnite-FortniteExternalRpcHooks-*.dll",
            "UnrealEditorFortnite-CmdLinkServer-*.dll",
            "UnrealEditorFortnite-RemoteSession-*.dll",
            "UnrealEditorFortnite-UnPipe-*.dll",
            "UnrealEditorFortnite-BackChannel-*.dll",
            "UnrealEditorFortnite-TcpMessaging-*.dll",
            "UnrealEditorFortnite-UdpMessaging-*.dll",
            "UnrealEditorFortnite-FNTraceBasedDebuggers-*.dll",
            "UnrealEditorFortnite-SecureTraceTransport-*.dll"
        };
        var candidates = new SortedSet<string>(StringComparer.OrdinalIgnoreCase);
        foreach (var pattern in patterns)
        {
            foreach (var file in Directory.EnumerateFiles(binaryRoot, pattern, SearchOption.TopDirectoryOnly).Take(5))
            {
                candidates.Add(file);
            }
        }

        var needles = new[]
        {
            "PythonScriptPlugin",
            "ForceEnablePythonAtRuntime",
            "IsPythonInitialized",
            "PythonRemoteExecutionBroadcastSocket",
            "Execute Python Script",
            "OutputLog.ConsoleInputBox.CmdExecMenu",
            "init_unreal.py",
            "ValkyrieExperimentalPythonSetting.cpp",
            "EnablePythonLocallyPerProject",
            "bValkyrieRestrictiveMode",
            "CmdLinkServer",
            "FortniteExternalRpcHooks",
            "RemoteSession",
            "UnPIpe",
            "UnPipe",
            "BackChannel",
            "TcpMessaging",
            "UdpMessaging",
            "SecureTraceTransport",
            "FNTraceBasedDebuggers",
            "LiveTrace",
            "RemoteControl",
            "EPythonCommandExecutionMode",
            "Python Console"
        };

        var files = new JsonArray();
        var matchedNeedles = new SortedSet<string>(StringComparer.OrdinalIgnoreCase);
        foreach (var candidate in candidates)
        {
            var evidence = BuildBinaryNeedleGroupCheck(candidate, needles);
            foreach (var value in (evidence["matched_needles"] as JsonArray ?? new JsonArray()).OfType<JsonValue>())
            {
                if (value.TryGetValue<string>(out var matched) && !string.IsNullOrWhiteSpace(matched))
                {
                    matchedNeedles.Add(matched);
                }
            }
            files.Add(evidence);
        }

        var pythonRuntimeSymbolsPresent = matchedNeedles.Contains("PythonScriptPlugin")
            || matchedNeedles.Contains("ForceEnablePythonAtRuntime")
            || matchedNeedles.Contains("IsPythonInitialized")
            || matchedNeedles.Contains("PythonRemoteExecutionBroadcastSocket");
        var alternateIpcSymbolsPresent = matchedNeedles.Contains("CmdLinkServer")
            || matchedNeedles.Contains("FortniteExternalRpcHooks")
            || matchedNeedles.Contains("RemoteSession")
            || matchedNeedles.Contains("UnPIpe")
            || matchedNeedles.Contains("UnPipe")
            || matchedNeedles.Contains("BackChannel")
            || matchedNeedles.Contains("SecureTraceTransport")
            || matchedNeedles.Contains("FNTraceBasedDebuggers");

        result["status"] = candidates.Count == 0 ? "no_candidate_binaries" : "checked";
        result["candidate_binary_count"] = candidates.Count;
        result["files"] = files;
        var matchedArray = new JsonArray();
        foreach (var needle in matchedNeedles)
        {
            matchedArray.Add(needle);
        }
        result["matched_needles"] = matchedArray;
        result["python_runtime_symbols_present"] = pythonRuntimeSymbolsPresent;
        result["alternate_ipc_symbols_present"] = alternateIpcSymbolsPresent;
        result["assessment"] = "Binary strings can identify installed UEFN capabilities worth probing, but they do not prove that a live editor initialized Python, exposed the Python remote-execution socket, or loaded exported packages.";
        return result;
    }

    private static JsonObject BuildBinaryNeedleGroupCheck(string path, IReadOnlyList<string> needles)
    {
        var result = new JsonObject
        {
            ["path"] = path,
            ["exists"] = !string.IsNullOrWhiteSpace(path) && File.Exists(path),
            ["checks"] = new JsonObject(),
            ["matched_needles"] = new JsonArray()
        };
        if ((bool?)result["exists"] != true)
        {
            return result;
        }

        try
        {
            var info = new FileInfo(path);
            result["size_bytes"] = info.Length;
            result["last_write_utc"] = info.LastWriteTimeUtc.ToString("O");
            var bytes = File.ReadAllBytes(path);
            var checks = (JsonObject)result["checks"]!;
            var matched = (JsonArray)result["matched_needles"]!;
            foreach (var needle in needles)
            {
                var check = BuildBinaryStringNeedleCheck(bytes, needle);
                checks[NormalizeJsonPropertyKey(needle)] = check;
                if ((bool?)check["present"] == true)
                {
                    matched.Add(needle);
                }
            }
            result["matched_count"] = matched.Count;
        }
        catch (Exception ex)
        {
            result["read_error"] = $"{ex.GetType().Name}: {ex.Message}";
        }

        return result;
    }

    private static JsonObject BuildUefnLiveAutomationEndpointSurfaceDiagnostics(
        JsonArray runningProcesses,
        JsonObject pythonRemoteExecutionSocket,
        JsonObject verseMessageServer)
    {
        var tcpEndpoints = new JsonArray();
        var udpEndpoints = new JsonArray();
        foreach (var process in runningProcesses.OfType<JsonObject>())
        {
            var processId = (int?)process["process_id"];
            foreach (var endpoint in (process["tcp_endpoints"] as JsonArray ?? new JsonArray()).OfType<JsonObject>())
            {
                var clone = (JsonObject)endpoint.DeepClone();
                if (processId.HasValue)
                {
                    clone["process_id"] = processId.Value;
                }
                tcpEndpoints.Add(clone);
            }
            foreach (var endpoint in (process["udp_endpoints"] as JsonArray ?? new JsonArray()).OfType<JsonObject>())
            {
                var clone = (JsonObject)endpoint.DeepClone();
                if (processId.HasValue)
                {
                    clone["process_id"] = processId.Value;
                }
                udpEndpoints.Add(clone);
            }
        }

        var versePorts = new HashSet<int>(
            (verseMessageServer["logged_ports"] as JsonArray ?? new JsonArray())
            .OfType<JsonValue>()
            .Select(value => value.TryGetValue<int>(out var port) ? port : 0)
            .Where(port => port > 0));
        var verseProtocolProbesByPort = new Dictionary<int, JsonObject>();
        foreach (var probe in (verseMessageServer["probes"] as JsonArray ?? new JsonArray()).OfType<JsonObject>())
        {
            var port = (int?)probe["port"] ?? 0;
            if (port > 0 && !verseProtocolProbesByPort.ContainsKey(port))
            {
                verseProtocolProbesByPort[port] = probe;
            }
        }
        var localTcpListeners = new JsonArray();
        var classifiedLocalTcpListeners = new JsonArray();
        foreach (var endpoint in tcpEndpoints.OfType<JsonObject>())
        {
            if (!IsLocalTcpListener(endpoint))
            {
                continue;
            }

            localTcpListeners.Add(endpoint.DeepClone());
            var port = (int?)endpoint["local_port"] ?? 0;
            var protocolProbe = verseProtocolProbesByPort.TryGetValue(port, out var existingProbe)
                ? (JsonObject)existingProbe.DeepClone()
                : ProbeUefnVerseMessageServerPort(port, TimeSpan.FromMilliseconds(800));
            var probeStatus = ((string?)protocolProbe["status"] ?? "").Trim();
            var looksLikeVerseMessageServer = (bool?)protocolProbe["looks_like_verse_message_server"] == true;
            var classification = "unknown_local_tcp_listener_not_package_load_proof";
            if (versePorts.Contains(port))
            {
                classification = "verse_message_server_live_edit_not_package_load_verifier";
            }
            else if (looksLikeVerseMessageServer)
            {
                classification = "unlogged_verse_message_server_live_edit_not_package_load_verifier";
            }
            else if (probeStatus.Equals("connection_reset", StringComparison.OrdinalIgnoreCase))
            {
                classification = "tcp_listener_resets_protocol_probe_not_package_load_proof";
            }
            else if (probeStatus.Equals("connected_no_banner", StringComparison.OrdinalIgnoreCase))
            {
                classification = "tcp_listener_accepts_connection_no_banner_not_package_load_proof";
            }
            else if (probeStatus.Equals("peer_closed_no_banner", StringComparison.OrdinalIgnoreCase))
            {
                classification = "tcp_listener_closes_connection_no_banner_not_package_load_proof";
            }
            else if (probeStatus.Equals("read_timeout_no_banner", StringComparison.OrdinalIgnoreCase))
            {
                classification = "tcp_listener_read_timeout_no_banner_not_package_load_proof";
            }
            else if (probeStatus.Equals("responded_unidentified", StringComparison.OrdinalIgnoreCase))
            {
                classification = "tcp_listener_responded_unidentified_not_package_load_proof";
            }
            else if (probeStatus.Equals("connect_timeout", StringComparison.OrdinalIgnoreCase))
            {
                classification = "tcp_listener_connect_timeout_not_package_load_proof";
            }
            var classified = (JsonObject)endpoint.DeepClone();
            classified["classification"] = classification;
            classified["package_load_verification_runtime"] = false;
            classified["proves_package_load_ingestion"] = false;
            classified["unknown_is_pass"] = false;
            classified["protocol_probe"] = protocolProbe;
            classifiedLocalTcpListeners.Add(classified);
        }

        var localTcpListenerConnectionResetCount = classifiedLocalTcpListeners
            .OfType<JsonObject>()
            .Count(listener => string.Equals(
                (string?)(listener["protocol_probe"] as JsonObject)?["status"],
                "connection_reset",
                StringComparison.OrdinalIgnoreCase));
        var localTcpListenerUnidentifiedResponseCount = classifiedLocalTcpListeners
            .OfType<JsonObject>()
            .Count(listener => string.Equals(
                (string?)(listener["protocol_probe"] as JsonObject)?["status"],
                "responded_unidentified",
                StringComparison.OrdinalIgnoreCase));
        var localTcpListenerNoBannerCount = classifiedLocalTcpListeners
            .OfType<JsonObject>()
            .Count(listener =>
            {
                var status = ((string?)(listener["protocol_probe"] as JsonObject)?["status"] ?? "").Trim();
                return status.Equals("connected_no_banner", StringComparison.OrdinalIgnoreCase)
                    || status.Equals("peer_closed_no_banner", StringComparison.OrdinalIgnoreCase)
                    || status.Equals("read_timeout_no_banner", StringComparison.OrdinalIgnoreCase);
            });

        var udpPortClassifications = new JsonArray();
        foreach (var endpoint in udpEndpoints.OfType<JsonObject>()
            .OrderBy(endpoint => (int?)endpoint["local_port"] ?? 0)
            .ThenBy(endpoint => (string?)endpoint["local_address"] ?? ""))
        {
            var port = (int?)endpoint["local_port"] ?? 0;
            var classified = (JsonObject)endpoint.DeepClone();
            classified["classification"] = port == UefnPythonRemoteExecutionMulticastPort
                ? "python_remote_execution_candidate_socket"
                : port == 6666
                    ? "unreal_udp_message_bus_not_python_remote_execution"
                    : port == 5353
                        ? "mdns_or_service_discovery_not_package_load_verifier"
                        : "other_udp_endpoint_not_package_load_proof";
            classified["package_load_verification_runtime"] = port == UefnPythonRemoteExecutionMulticastPort;
            udpPortClassifications.Add(classified);
        }

        var pythonRemoteSocketBound = (bool?)pythonRemoteExecutionSocket["bound_by_configured_uefn_process"] == true;
        var verseActive = string.Equals((string?)verseMessageServer["status"], "verse_message_server_active", StringComparison.OrdinalIgnoreCase);
        var result = new JsonObject
        {
            ["purpose"] = "classify live UEFN-owned sockets without allowing unknown listeners to become verification passes",
            ["running_process_count"] = runningProcesses.Count,
            ["tcp_endpoint_count"] = tcpEndpoints.Count,
            ["udp_endpoint_count"] = udpEndpoints.Count,
            ["local_tcp_listener_count"] = localTcpListeners.Count,
            ["local_tcp_listener_protocol_probe_count"] = classifiedLocalTcpListeners.Count,
            ["local_tcp_listener_connection_reset_count"] = localTcpListenerConnectionResetCount,
            ["local_tcp_listener_unidentified_response_count"] = localTcpListenerUnidentifiedResponseCount,
            ["local_tcp_listener_no_banner_count"] = localTcpListenerNoBannerCount,
            ["python_remote_execution_socket_bound_by_uefn"] = pythonRemoteSocketBound,
            ["verse_message_server_active"] = verseActive,
            ["unknown_local_listeners_are_pass"] = false,
            ["tcp_endpoints"] = tcpEndpoints,
            ["udp_endpoints"] = udpEndpoints,
            ["local_tcp_listeners"] = localTcpListeners,
            ["classified_local_tcp_listeners"] = classifiedLocalTcpListeners,
            ["classified_udp_endpoints"] = udpPortClassifications
        };

        result["status"] = pythonRemoteSocketBound
            ? "python_remote_execution_socket_bound"
            : verseActive
                ? "verse_live_edit_only_python_remote_missing"
                : tcpEndpoints.Count > 0 || udpEndpoints.Count > 0
                    ? "live_endpoints_observed_python_remote_missing"
                    : runningProcesses.Count > 0
                        ? "running_editor_no_socket_evidence"
                        : "no_running_editor";
        result["conclusion"] = pythonRemoteSocketBound
            ? "UEFN owns the configured Python remote-execution socket; this is only a candidate verifier until a real package-load command succeeds."
            : verseActive
                ? "UEFN owns an active Verse/live-edit message server, but the configured Python remote-execution socket is missing. This proves a live UEFN session, not Python package-load verification."
                : "No live UEFN socket currently proves a Python verifier or package-load runtime.";
        return result;
    }

    private static bool IsLocalTcpListener(JsonObject endpoint)
    {
        var localAddress = ((string?)endpoint["local_address"] ?? "").Trim();
        var remoteAddress = ((string?)endpoint["remote_address"] ?? "").Trim();
        var state = ((string?)endpoint["state"] ?? "").Trim();
        var remotePort = (int?)endpoint["remote_port"] ?? 0;
        var local = localAddress is "127.0.0.1" or "::1" or "0.0.0.0" or "::";
        var listening = state.Equals("Listen", StringComparison.OrdinalIgnoreCase)
            || (string.IsNullOrWhiteSpace(state)
                && remotePort == 0
                && (string.IsNullOrWhiteSpace(remoteAddress) || remoteAddress == "0.0.0.0" || remoteAddress == "::"));
        return local && listening;
    }

    private static JsonObject BuildDirectoryPresenceCheck(string path)
    {
        var result = new JsonObject
        {
            ["path"] = path,
            ["exists"] = !string.IsNullOrWhiteSpace(path) && Directory.Exists(path)
        };
        if ((bool?)result["exists"] != true)
        {
            return result;
        }

        try
        {
            var info = new DirectoryInfo(path);
            result["last_write_utc"] = info.LastWriteTimeUtc.ToString("O");
            result["direct_file_count"] = Directory.EnumerateFiles(path, "*", SearchOption.TopDirectoryOnly).Count();
            result["direct_directory_count"] = Directory.EnumerateDirectories(path, "*", SearchOption.TopDirectoryOnly).Count();
        }
        catch (Exception ex)
        {
            result["read_error"] = $"{ex.GetType().Name}: {ex.Message}";
        }

        return result;
    }

    private static string NormalizeJsonPropertyKey(string value)
    {
        var key = Regex.Replace(value.ToLowerInvariant(), "[^a-z0-9]+", "_").Trim('_');
        return string.IsNullOrWhiteSpace(key) ? "value" : key;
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

    private static JsonObject BuildSourceNeedleAbsenceCheck(string path, string needle)
    {
        var result = BuildSourceNeedleCheck(path, needle);
        var exists = result["exists"]?.GetValue<bool>() == true;
        var present = result["present"]?.GetValue<bool>() == true;
        result["absent"] = exists && !present;
        result["status"] = !exists
            ? "source_missing"
            : present
                ? "unexpected_present"
                : "absent";
        return result;
    }

    private static JsonObject BuildSourceTreeNeedleCheck(string root, string needle)
    {
        var result = new JsonObject
        {
            ["path"] = root,
            ["needle"] = needle,
            ["exists"] = !string.IsNullOrWhiteSpace(root) && Directory.Exists(root),
            ["present"] = false
        };
        if ((bool?)result["exists"] != true)
        {
            return result;
        }

        try
        {
            foreach (var file in Directory.EnumerateFiles(root, "*.*", SearchOption.AllDirectories)
                         .Where(IsSourceTextFile))
            {
                if (!File.ReadAllText(file, Encoding.UTF8).Contains(needle, StringComparison.Ordinal))
                {
                    continue;
                }

                result["present"] = true;
                result["first_match"] = file;
                break;
            }
        }
        catch (Exception ex)
        {
            result["read_error"] = ex.Message;
        }
        return result;
    }

    private static JsonObject BuildSourceTreeNeedleAbsenceCheck(string root, string needle)
    {
        var result = BuildSourceTreeNeedleCheck(root, needle);
        var exists = result["exists"]?.GetValue<bool>() == true;
        var present = result["present"]?.GetValue<bool>() == true;
        result["absent"] = exists && !present;
        result["status"] = !exists
            ? "source_tree_missing"
            : present
                ? "unexpected_present"
                : "absent";
        return result;
    }

    private static bool IsSourceTextFile(string path)
    {
        var extension = Path.GetExtension(path);
        return extension.Equals(".h", StringComparison.OrdinalIgnoreCase)
            || extension.Equals(".hpp", StringComparison.OrdinalIgnoreCase)
            || extension.Equals(".cpp", StringComparison.OrdinalIgnoreCase)
            || extension.Equals(".inl", StringComparison.OrdinalIgnoreCase)
            || extension.Equals(".cs", StringComparison.OrdinalIgnoreCase)
            || extension.Equals(".uplugin", StringComparison.OrdinalIgnoreCase)
            || extension.Equals(".uproject", StringComparison.OrdinalIgnoreCase)
            || extension.Equals(".ini", StringComparison.OrdinalIgnoreCase);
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
        return haystack.IndexOf(needle) >= 0;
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
            "uefn-outputlog-console-cycle-activation-*.json",
            "uefn-ui-automation-discovery-*.json"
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
        var uiAutomationProbeCount = 0;
        var uiAutomationActivationControlMatchCount = 0;
        var uiAutomationNoActivationControlsCount = 0;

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
            if (string.Equals((string?)summary["method"], "windows_ui_automation_control_tree_discovery", StringComparison.OrdinalIgnoreCase))
            {
                uiAutomationProbeCount++;
                uiAutomationActivationControlMatchCount += (int?)summary["match_count"] ?? 0;
                if (string.Equals((string?)summary["outcome"], "ui_automation_no_activation_controls", StringComparison.OrdinalIgnoreCase))
                {
                    uiAutomationNoActivationControlsCount++;
                }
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
                        : uiAutomationNoActivationControlsCount > 0
                            ? "ui_automation_no_activation_controls"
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
            ["ui_automation_probe_count"] = uiAutomationProbeCount,
            ["ui_automation_activation_control_match_count"] = uiAutomationActivationControlMatchCount,
            ["ui_automation_no_activation_controls_count"] = uiAutomationNoActivationControlsCount,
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

            var fileName = Path.GetFileName(path);
            if (fileName.StartsWith("uefn-ui-automation-discovery-", StringComparison.OrdinalIgnoreCase))
            {
                return BuildUefnActivationUiAutomationProbeSummary(path, parsed);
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

    private static JsonObject BuildUefnActivationUiAutomationProbeSummary(string path, JsonObject parsed)
    {
        var matches = parsed["matches"] as JsonArray;
        var matchCount = ReadJsonInt(parsed, "match_count", "matchCount") ?? matches?.Count;
        var outcome = matchCount switch
        {
            0 => "ui_automation_no_activation_controls",
            > 0 => "ui_automation_activation_controls_found",
            _ => "ui_automation_not_conclusive"
        };

        return new JsonObject
        {
            ["path"] = path,
            ["file_name"] = Path.GetFileName(path),
            ["status"] = "parsed",
            ["generated_utc"] = ReadJsonString(parsed, "generated_utc", "generatedUtc") ?? "",
            ["method"] = "windows_ui_automation_control_tree_discovery",
            ["title"] = ReadJsonString(parsed, "title") ?? "",
            ["process_id"] = ReadJsonInt(parsed, "process_id", "processId"),
            ["match_count"] = matchCount,
            ["matches"] = matches is null ? null : matches.DeepClone(),
            ["outcome"] = outcome
        };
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
            "cmdlink-asset-registry" => "live_editor_cmdlink_asset_registry",
            "remote" => "existing_editor_remote_execution",
            "editor-script" => "editor_execute_python_script",
            "startup" => "project_startup_init_unreal_ue_pythonpath",
            "pending" => "project_startup_pending_json_init_unreal",
            "pending-status" => "project_startup_pending_status",
            _ => runtime
        };

    private static JsonArray CloneJsonArray(JsonArray source)
        => new(source.Select(value => value?.DeepClone()).ToArray());

}
