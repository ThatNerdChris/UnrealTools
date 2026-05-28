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
        => CodexPathRules.IsPathWithinDirectory(path, directory);

    private static bool IsUnsafeRelativePath(string relativePath)
        => CodexPathRules.IsUnsafeRelativePath(relativePath);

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

}
