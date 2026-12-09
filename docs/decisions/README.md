# Decision records

Add one short Markdown file per durable architectural decision (suggested name: `NNNN-short-title.md`). Record date, status (proposed/accepted/superseded), context, decision, alternatives, consequences, and evidence. Do not record transient task notes here; use `docs/PROGRESS.md`.

Accepted records:

- `0001-hook-installation-fail-closed.md` - exact-match firmware selection, prologue verification, checked memory operations, and rebuilt trampolines for hook installation.
- `0002-probe-target-classification.md` - probe targets declare `Hook` / `Call` / `Data` so only genuine hook failures affect the verdict.