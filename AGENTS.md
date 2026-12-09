# Reverse Engineering Campaign — Standing Rules

## Mission
Evidence-backed static analysis of every Sony system library in scope, then
protocol synthesis, then (separate phase) server/payload/client. Quality over
speed. No guesses, ever.

## Memory system (disk only — chat history is disposable)
1. work/LEDGER.json       authoritative queue/state/gate/checkpoint
2. work/ACTIVE-RULES.md   promoted rules, read at session start (<=100 lines)
3. work/PLAYBOOK.md       deduped error -> fix, consulted before tool calls
4. work/PROMPTS.md        prompt phrasing that worked / failed
5. work/EXPERIENCE.jsonl  raw append-only experience
6. work/PROTOCOL.md       cross-binary protocol findings (append-only)
7. work/LESSONS.md        meta-knowledge (append-only)
8. work/TOOLMAP.md        verified REA MCP tool -> behavior map
9. work/BLOCKERS.md       stuck items + what tool would unblock them

## Model tuning (Qwen 3.5, 64k)
temperature 0.35; repeat_penalty 1.1; repeat_last_n 128; presence_penalty 0;
top_p 0.9; /no_think on agent/tool steps. If context < 65536, stop.

## Session start
1. Read ACTIVE-RULES.md. 2. Read LEDGER.json. 3. Read TOOLMAP.md.
4. Read BLOCKERS.md if present. 5. Select target, proceed.

## Compaction recovery
If a summary appears or earlier turns vanish: immediately re-read LEDGER.json
and the current target's .md before continuing.

## Evidence rules (non-negotiable)
- Every claim cites (function @ 0xADDR) or (string @ 0xADDR).
- Banned words in deliverables: Inferred, likely, probably, based on typical,
  presumably. Any occurrence means the doc is not done.

## Professional output bar (per binary .md)
  # <name>
  ## Identity          sha256, size, arch, ELF header fields
  ## Exports           full table: name, address, caller xrefs
  ## Imports           grouped by source library
  ## Strings           full table: address, classification
  ## Function Analysis per export: convention, args, returns, callees,
                       globals, indirect/vtable dispatch
  ## Call Graph        JSON block (caller_addr -> callee_addr)
  ## Struct Layouts    offsets/sizes/endianness w/ citations, or
                       "no protocol layer detected" + evidence
  ## Open Questions    tool-limited unknowns only
  ## Revision History  append-only

Tables and citations only. Every line verifiable in Ghidra.

## Revision rules
- NEVER delete a doc. Back up to backups/<name>.<rev>.md before rewrite.
- NEVER silently drop a claim. Wrong -> Open Questions + reason.
  Right but uncited -> cite it. Rewrites are EDITS, not regenerations.
- Revision History is append-only.

## Tier ladder
unstarted -> legacy-shallow -> draft -> verified
legacy-shallow = pre-existing shallow doc, MUST be upgraded.
draft = produced but a gate box failed. verified = all gate boxes true.
Never re-analyze "verified" without explicit instruction.

## Target selection (in order)
1. status "in-progress"        -> resume from checkpoint
2. tier legacy-shallow | draft -> UPGRADE PASS
3. largest "pending"           -> full pass

## Upgrade pass
1. Backup doc, read fully. 2. Extract every claim: CITED / UNCITED / BANNED.
3. Re-open in Ghidra; run ONLY steps whose gate box is false.
4. Rewrite as EDIT: keep CITED verbatim; prove or demote UNCITED; remove
   BANNED (cite or move to Open Questions); add newly found detail.
5. Append Revision History. 6. Re-run gate. All true -> verified, else draft.
Max 2 upgrade passes. After that -> blocked.

## Learning protocol (every action feeds it)
CAPTURE after every action — append one JSON line to EXPERIENCE.jsonl:
{"ts":"<ISO>","type":"error|solution|prompt|insight","tag":"<kebab>",
 "ctx":"<binary/task>","symptom":"<what>","resolution":"<fix|null>",
 "status":"resolved|unresolved|promoted","evidence":"<addr/tool>"}
- Tool/MCP error or wrong turn -> type "error", status unresolved.
- Fix -> type "solution", same tag, resolved.
- Sub-step prompt -> type "prompt", usable|unusable:<why>.
- Non-obvious insight -> "insight" + evidence.
Never skip boring errors; recurrence depends on them.

CONSULT before acting:
- Before any tool call: grep PLAYBOOK.md for its tag, apply known fix.
- Before writing a prompt: scan PROMPTS.md "Failed".
- Session start: read ACTIVE-RULES.md fully.

PROMOTE when same tag count >= 3:
- Distill ONE rule into ACTIVE-RULES.md under the right heading.
- Mark matching EXPERIENCE entries "promoted".
- Update PLAYBOOK.md if error tag.
- Rule must cite evidence. No evidence -> stays in PLAYBOOK. Never promote
  a single occurrence.

CONSOLIDATE every 10 binaries or when ACTIVE-RULES nears 100 lines:
- Merge overlaps, delete superseded, drop rules unused in last 5 binaries,
  compress PLAYBOOK entries with count >= 5. Never exceed 100 lines.

SELF-AMEND: if a promoted rule contradicts a procedure line, rewrite that
line and log {"type":"insight","tag":"self-amend",...}.

## Code execution gate (mandatory)
- NEVER write a script and run it in the same action. Sequence:
  write file -> syntax check -> fix if needed -> run.
  JS: `node --check <file>`   Python: `python -m py_compile <file>`
  PowerShell: `pwsh -NoProfile -Command "[scriptblock]::Create((Get-Content
  -Raw <file>))"`
- Silent success = pass. Any error -> patch the exact line, re-check.
  NEVER regenerate a whole file to fix one error.
- Banned in generated code: bare unit suffixes `1KB`,`1MB`,`1GB`. Use
  1024, 1048576, 1073741824.
- Log every codegen failure to EXPERIENCE.jsonl (type "error",
  tag "codegen-<lang>", include the offending line).
- 3 same-tag failures promotes "Always syntax-check <lang> before run" into
  ACTIVE-RULES.md.

## Anti-loop limits
max_upgrade_passes 2; max_session_binaries 3. No target re-analyzed beyond
its revision ladder without explicit instruction.
