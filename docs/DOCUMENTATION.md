# Documentation ownership and staleness policy

> **Status:** authoritative repository convention  \
> **Last verified:** 2026-10-14 (adopted from openrecet)

Every document belongs to one class.

| Class | Paths | Rule |
|---|---|---|
| Entry/policy | `CLAUDE.md`, `AGENT-WORKFLOW.md`, this file | describes current practice; updated with the practice |
| Current front | `FRONT.md` | only open/forward work; the one hand-edited status source |
| Derived status | `STATUS.md`, `port-ledger.*`, `port-debt.*` (once generators exist) | generated; never hand-edit |
| Active plans | `plans/*.md`, `ysf-port/*.md` (Felghana porting notes) | stable IDs, status header, acceptance, dependencies |
| Reference | `reference/` | identity / toolchain facts with a verification date |
| Formats | `formats/` | file-format specs; every field cites the retail VA that reads it |
| Durable findings | `findings/` | evidence and conclusions; no live priority |
| Dated audits | `audits/` | decision snapshots; superseded by banner, never rewritten |
| Archive | `archive/` | provenance only, explicitly non-operational |
| Narrative history | `PROGRESS.md` | append-only chronology |

## Rules
- **No duplicated live truth.** Counts come from generated status; the current target lives
  in `FRONT.md`; one operational guide owns each tool's commands.
- A superseded file moves to `archive/` or gets a dated banner + pointer.
- Historical conclusions stay dated; don't silently "freshen" old measurements.
- No double-bracket private auto-memory references in repo docs: link a real file/heading.
- Distinguish **lead** (external/unverified: ys6-decomp names, ys-rendering specs, community
  docs) from **verified** (read in the exe, or measured on retail) in every finding.
- Avoid "current"/"today" without a date.
