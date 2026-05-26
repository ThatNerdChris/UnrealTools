# audio

## Scope
Inspect, repair, validate, and export audio assets.

## Non-goals
Do not assume audio is valid from file extension or waveform appearance.

## Required tools
Use audio reports for duration, sample rate, channels, compression settings, loop flag, virtualization mode, SoundAttenuation/SoundConcurrency settings, imported-PCM waveform/spectrogram/level data, optional live editor playback-state probes, file hashes, dependency closure, and UE logs.

## Required observations
Listen to representative playback when subjective quality matters. Inspect commandlet waveform/spectrogram/level output, opt-in live `UAudioComponent` playback-state evidence, looping boundaries, clipping, dominant frequency, and loudness concerns if relevant.

## Required measurements
Duration, sample rate, channel count, compression type/quality, loop flag, virtualization mode, attenuation radius/falloff/spatialization, concurrency max count/resolution rule, imported PCM frame count, peak/RMS level, clipped sample count, optional live play/stop state transitions, estimated memory when available, source provenance, and package dependencies.

## Validators
Block on load failure, corrupt package, missing provenance for downloaded audio, invalid duration, or unknown critical memory/performance without waiver.

## Repair loop
Normalize sample rate/channels/compression/loop settings in sandbox, save, replay, rerun validation.

## UEFN compatibility notes
UEFN acceptance and memory behavior are separate from UE loadability. Treat unknown runtime memory as waiver-required unless proven elsewhere.

## Switch/current-gen practices
Use efficient compression, mono where appropriate, sensible duration, and clean loops for Switch while retaining quality where audible.

## LLM strengths
GPT can reason about usage and settings.

## LLM weaknesses
It cannot hear artifacts from a state probe alone; subjective listening still needs human or external captured-audio evidence.

## Failure modes
Wrong loop flag, stereo where mono is enough, oversized files, bad compression, clipping, bad provenance, and locked target files.

## Approval requirements
Audio export needs validation, provenance for external files, dependencies, rollback, and waivers for unknown runtime memory.

## Logs and regression tests
Keep audio validation and quarantine metadata. Regression test export, settings repair, and playback when feasible.

## Current tested automation
WAV, OGG, FLAC, and AIFF imports were exercised through real UE commandlets with Bink audio modules loaded. WAV evidence `.codexuefn/reports/ImportAssets-20260524160134-cdeded934.json` and `.codexuefn/reports/Observe-20260524160140-0a39cad4e.json` renders imported-PCM waveform and spectrogram PNGs. Broader audio-format evidence `.codexuefn/reports/ImportAssets-20260524160245-bccde7638.json` imported OGG, FLAC, and AIFF fixtures as real `SoundWave` packages through `UAssetImportTask`, and `.codexuefn/reports/Observe-20260524160251-4200e74b2.json` rendered waveform plus spectrogram PNGs for all three, with validation passed, `unknown_is_pass=false`, 22050 Hz, 1 channel, 0.249977 seconds, and 11024 imported PCM bytes per asset. Focused live playback evidence `.codexuefn/reports/ImportAssets-20260524230348-db7aa3092.json` and `.codexuefn/reports/LiveEditorObserve-20260524230355-4c2e92db5.json` launched `UnrealEditor.exe` with audio enabled, created a real `UAudioComponent` for the imported SoundWave, observed `Playing` after `Play` and after 0.10 seconds, observed `Stopped` after `Stop`, and wrote a `sound_live_playback_probe` PNG with imported PCM peak/RMS metadata. Focused settings evidence `.codexuefn/reports/RepairAssets-20260525001005-2fcb4f146.json`, `.codexuefn/reports/Validate-20260525001022-b68643886.json`, and `.codexuefn/reports/Observe-20260525001031-e9429b54b.json` proves `repair-audio` persists loop enabled, `PlayWhenSilent` virtualization, an attached `USoundAttenuation` asset with sphere radius `325`, falloff `1200`, spatialization enabled, and an attached `USoundConcurrency` asset with max count `2` and `StopOldest`. Packet `.codexuefn/packets/20260524160234-6ee657b73.json` proves the imported WAV SoundWave passed the host provenance gate. Packet `.codexuefn/packets/20260524161437-7ff321677.json` proves OGG, FLAC, and AIFF `SoundWave` packages passed validation/provenance planning, approval, and UE-side export; `.codexuefn/reports/ExecuteExport-20260524161437-7ff321677.json` recorded post-export UEFN Content files and SHA-256/size evidence. Packet `.codexuefn/packets/20260525001133-8c8f9a9ca.json`, export `.codexuefn/reports/ExecuteExport-20260525001133-8c8f9a9ca.json`, and verifier `.codexuefn/reports/VerifyUefn-20260525001212-7d417ca56.json` prove the SoundWave, SoundAttenuation, and SoundConcurrency settings packages were directly staged into UEFN Content with host hash/size preflight while correctly leaving in-UEFN ingestion failed/pending because the open UEFN editor predates the bridge config. Duplicate same-basename audio sources now fail before import: `.codexuefn/reports/ImportAssets-20260524160347-c5dce4c03.json` has `status=failed`, `imported_asset_count=0`, and issue `import.duplicate_destination_in_request`. Crash audit `.codexuefn/reports/RealSmokeCrashAudit-20260524190340.json` proves the fixed live-playback probe created no new/changed real crash dump directories after the earlier rooted-component cleanup crash. The first settings repair attempt created crash/ensure dump `UECC-Windows-B04F72B1482E6421DD8E319E212600DC_0000` because `USoundWave::PostEditChange` initialized compressed audio decoding in commandlet mode and hit missing `BINKA`; current metadata-only settings repair avoids `PostEditChange`, and crash audit `.codexuefn/reports/RealSmokeCrashAudit-20260524200950.json` plus crash status `.codexuefn/reports/CrashStatus-20260525002245-ca2dcfbc2.json` prove the rerun created no new/changed real crash dump. Subjective playback quality remains a human listening or captured-audio check.
Generated-reflection verifier `.codexuefn/reports/VerifyUefn-20260525090921-30b69d2fe.json` adds UEFN-side evidence for that staged audio-settings packet: the current UEFN session reflected `SW_CodexSmokeTone` as `:sound_wave`, but did not reflect `SoundAttenuation` or `SoundConcurrency`, so the report fails closed while retaining matching host hashes for all three files.

## Edge cases
Imported PCM analysis and `UAudioComponent` play/stop state prove source data and editor playback state transitions, not in-game mix quality or subjective artifacts. Short tones can have coarse spectrogram bin resolution. Looping, attenuation, concurrency, and spatialization are covered by the focused `-OnlyAudioSettings` smoke; subtitles, subjective mix, and platform output capture still require separate checks when those settings matter.

## Examples
Quarantine and import audio with `import --file .\test-assets\SW_CodexSmokeTone.wav --dest /Game/ImportedAudio`, then run `observe --asset /Game/ImportedAudio/SW_CodexSmokeTone`. For live playback state evidence, run `observe --asset /Game/ImportedAudio/SW_CodexSmokeTone --runtime editor --enable-audio-playback` and require `sound_live_playback_probe`. For settings repair, run `repair-audio --asset /Game/ImportedAudio/SW_CodexSmokeTone --looping true --attenuation-enabled true --attenuation-radius 325 --attenuation-falloff 1200 --spatialization true --concurrency-enabled true --max-concurrent 2 --resolution-rule stop-oldest --virtualization-mode play-when-silent`, then validate/observe before export. For OGG/FLAC/AIFF, use distinct basenames so Unreal package names do not collide. Require waveform, spectrogram, sample rate, channel count, duration, peak/RMS, clipping metrics, and relevant settings reports before export.

## Stop rules
Stop if source/license is unknown for downloaded audio or runtime memory cannot be bounded without waiver.
