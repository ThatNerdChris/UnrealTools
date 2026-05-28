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
        return PythonScriptTemplates.Render("uefn_editor_execute_python_script_wrapper.py").Replace("__VERIFIER_SCRIPT__", JsonSerializer.Serialize(verifierScriptPath))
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
        return PythonScriptTemplates.Render("uefn_python_activation_probe.py");
    }

    private static string BuildUefnStartupInitBlock()
    {
        return PythonScriptTemplates.Render("uefn_startup_init_block.py");
    }

    private static string BuildUefnBridgePackageInitPython()
    {
        return PythonScriptTemplates.Render("uefn_bridge_package_init.py");
    }

    private static string BuildUefnStartupScriptPython()
    {
        return PythonScriptTemplates.Render("uefn_startup_script.py");
    }

    private static string BuildUefnManualBridgeScriptPython()
    {
        return PythonScriptTemplates.Render("uefn_manual_bridge.py");
    }

    private static string BuildUefnHttpBridgePython()
    {
        return PythonScriptTemplates.Render("uefn_http_bridge.py").Replace("__DEFAULT_PORT__", UefnHttpVerificationBridgeDefaultPort.ToString(CultureInfo.InvariantCulture))
            .Replace("__MAX_PORT__", UefnHttpVerificationBridgeMaxPort.ToString(CultureInfo.InvariantCulture));
    }

    private static string BuildUefnStartupBridgeModulePython()
    {
        return PythonScriptTemplates.Render("uefn_startup_bridge_module.py");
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

}
