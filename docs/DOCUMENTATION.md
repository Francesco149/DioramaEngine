# Documentation ownership and staleness policy

> **Status:** authoritative repository convention  \
> **Checked 2026-12-23** (adopted 2026-10-14 from openrecet)

Every document belongs to one class.

| Class | Paths | Rule |
|---|---|---|
| Entry/policy | `CLAUDE.md`, `AGENT-WORKFLOW.md`, this file | describes current practice; updated with the practice |
| Current front | `FRONT.md` | only open/forward work; the one hand-edited status source |
| Derived status | `STATUS.md`, `port-ledger*.md`, `port-debt.md` (`tools/gen_port_ledger.py`; decisions by hand: `port-debt-notes.md`) | generated; never hand-edit |
| Active plans | `plans/*.md`, `ysf-port/*.md` (Felghana porting notes) | stable IDs, status header, acceptance, dependencies |
| Reference | `reference/` | identity / toolchain facts with a verification date |
| Formats | `formats/` | file-format specs; every field cites the retail VA that reads it |
| Durable findings | `findings/` | evidence and conclusions; no live priority |
| Game guides | `game/`, `game-ysf/` | for the agents that play; each fact with its source tag |
| Narrative history | `PROGRESS.md` | append-only chronology |

## Rules
- **No duplicated live truth.** Counts come from generated status; the current target lives
  in `FRONT.md`; one operational guide owns each tool's commands.
- A superseded file goes: its story to `PROGRESS.md`, or it gets a dated banner + pointer.
- Historical conclusions stay dated; don't silently "freshen" old measurements.
- No double-bracket private auto-memory references in repo docs: link a real file/heading.
- Distinguish **lead** (external/unverified: ys6-decomp names, ys-rendering specs, community
  docs) from **verified** (read in the exe, or measured on retail) in every finding.
- Avoid "current"/"today" without a date.
