# 0002-export-stages-zero-files-defect
Origin report: seed (confirmed defect from the finish-line audit)
Intent: fix (or honestly fail) the export path that returns success while staging nothing.
Task: For a static-mesh + material-instance DEPENDENCY packet, `export` returned exit 0 /
status completed_with_warnings but staged 0 of 6 expected files (e.g. packet
20260530025413-d11202575; ExecuteExport report shows expected_file_count=6,
existing_after_export_count=0, migration_event_count=0). A static-only export works (1/1).
Investigate the UE migration/dependency path. Fix BOTH problems: (a) the dependency files
must actually stage, and (b) `export` must NOT return success when it stages fewer files
than expected â€” partial/zero staging must surface as failure, not exit 0.
Done when:
- The dependency packet stages all expected files; OR, if this is a genuine UE migration
  limitation, export fails clearly (non-zero, explicit issue) instead of returning success.
- A mutation-verified regression test covers it: a multi-dependency export asserting all
  expected files staged AND that zero/partial staging is reported as failure. Prove teeth
  (disabling the new guard turns the test red; record it).
- Full green-gate passes; the fix is isolated and documented.
Constraints: HALT-ON-AMBIGUITY â€” if the root cause needs a behavior-policy decision, STOP
and write a report with findings rather than guessing. Never weaken existing gates.

PASS: ExecuteExport now migrates dependency packages, incomplete staging returns non-zero with an explicit staged-count failure, and the regression test plus green-gate/plugin temp-build passed.
