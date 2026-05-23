# audio

## Scope
Inspect, repair, validate, and export audio assets.

## Non-goals
Do not assume audio is valid from file extension or waveform appearance.

## Required tools
Use audio reports for duration, sample rate, channels, compression settings, loop flag, file hashes, dependency closure, and UE logs.

## Required observations
Listen to representative playback when quality matters. Inspect looping boundaries and loudness concerns if relevant.

## Required measurements
Duration, sample rate, channel count, compression type/quality, loop flag, estimated memory when available, source provenance, and package dependencies.

## Validators
Block on load failure, corrupt package, missing provenance for downloaded audio, invalid duration, or unknown critical memory/performance without waiver.

## Repair loop
Normalize sample rate/channels/compression/loop settings in sandbox, save, replay, rerun validation.

## UEFN compatibility notes
UEFN acceptance and memory behavior are separate from UE loadability. Treat unknown runtime memory as waiver-required unless proven elsewhere.

## Switch/current-gen practices
Use efficient compression, mono where appropriate, sensible duration, and clean loops for Switch while retaining quality where audible.

## LLM strengths and weaknesses
GPT can reason about usage and settings. It cannot hear artifacts unless playback evidence is provided.

## Failure modes
Wrong loop flag, stereo where mono is enough, oversized files, bad compression, clipping, bad provenance, and locked target files.

## Approval requirements
Audio export needs validation, provenance for external files, dependencies, rollback, and waivers for unknown runtime memory.

## Logs and regression tests
Keep audio validation and quarantine metadata. Regression test export and playback when feasible.

## Stop rules
Stop if source/license is unknown for downloaded audio or runtime memory cannot be bounded without waiver.
