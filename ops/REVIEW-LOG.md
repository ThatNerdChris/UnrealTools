# Review Log

Fast-lane auto-landed fixes (Protocol v2). The overseer audits each post-hoc and sets `reviewed:`.
Backpressure cap = 3 outstanding `reviewed: no` entries; at the cap, Codex pauses the fast lane.

Entry format (newest first):
- commit `<hash>` | resolves `<report>` | reviewed: no
  - change: <what changed>
  - evidence: <green-gate result + regression test name>

---

(no fast-lane fixes yet)
