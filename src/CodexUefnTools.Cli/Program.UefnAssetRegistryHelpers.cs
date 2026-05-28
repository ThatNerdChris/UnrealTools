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

}
