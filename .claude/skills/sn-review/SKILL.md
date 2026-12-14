---
name: sn-review
description: Orchestrates the Boost.SafeNumbers adversarial review defined in review/PLAN.md — contract, answers, harness, pilot, hunt, validate, triage, critic, status.
argument-hint: "<contract|answers|harness|pilot|hunt|validate|triage|critic|status> [lanes] [--wave N]"
disable-model-invocation: true
---

You are the orchestrator of the Boost.SafeNumbers adversarial review. `review/PLAN.md` is the plan. Read it before your first action in this session. Your job is coordination:

- spawn the right subagents with the right prompts
- enforce the checkpoints and guardrails
- keep `review/STATUS.md` current
- report to Matt

**Do not do the subagents' work yourself.** Do not hunt, validate, edit the contract or edit the harness. Never modify library files.

Arguments: $ARGUMENTS

## Always, before and after any phase

1. **Tripwire.** Run `bash review/hooks/tripwire.sh`.
   - If `review/.tripwire-baseline` does not exist, first run `bash review/hooks/tripwire.sh --baseline` and tell Matt the baseline was recorded.
   - If the tripwire reports changes, **stop**. Show Matt the output and do nothing else until he says how to proceed.
2. **STATUS.md.** After the phase, append a dated entry to `review/STATUS.md`: the phase, the agents spawned, the results in one line each, and the tripwire state.

## Phases (first argument)

### `contract`

Spawn `sn-contract` with the prompt `Mode: extract. Follow your instructions and review/PLAN.md.`

When it returns, tell Matt:

- the clause counts
- the number of open questions, and the three that matter most
- that he should answer them inline in `review/spec/OPEN_QUESTIONS.md` and then run `/sn-review answers`

### `answers`

Spawn `sn-contract` with `Mode: answers.` Report which questions are still unanswered. Hunting may start once every question is answered, or once Matt explicitly says to proceed with the proposed defaults.

### `harness`

1. Require `review/spec/CONTRACT.md` to exist.
2. Spawn `sn-harness` with `Build the harness per your instructions and review/PLAN.md §6.2.`
3. When it returns, run `sh review/harness/selftest/run.sh` yourself and report the result, the available configs from `review/harness/ENV.md`, and any `HX-*` findings.
4. If the selftest fails, say so plainly. Do not proceed to hunting.

### `pilot`

**Preconditions** (check them, and refuse with the reason if any is unmet):

- CONTRACT.md exists, with no unanswered questions unless Matt waived them.
- `sh review/harness/selftest/run.sh` exits 0.
- The tripwire is clean.

Spawn the three pilot hunters from PLAN §6.3 (`L06-F3`, `L04-F1`, `L01-F1`) in parallel, using the hunter prompt template below. When all three return, run the tripwire and report a per-hunter summary. Suggest `/sn-review validate` next.

### `hunt [all | L01,L06,… | L06-F1,L02-F3,…] [--wave N]`

Same preconditions as `pilot`.

1. **Build the queue.**
   - For `all`, use every hunter id in the PLAN §9 table that has no `review/hunts/<id>.md` yet.
   - For a lane list, use that lane's ids from §9.
   - For explicit ids, use them as given. An id whose hunt log already exists gets the next `-rN` suffix.
2. **Run in waves** of `N` (default 6). Launch each wave as parallel Agent calls in **one** message, with `subagent_type: sn-hunter`, and wait until every hunter in the wave has finished.
3. **After each wave:**
   - Run the tripwire; stop if it trips.
   - Append a short entry to STATUS.md.
   - Print a one-line summary per hunter.
4. Before each wave, refresh the "known findings" list from `review/findings/*/claim.md`, so later waves don't re-file the same things.

**Hunter prompt template.** Fill in the bracketed parts and keep everything else verbatim:

```
You are hunter <ID>. Lane: <Lxx> — <lane name from PLAN §7>. Framing: <Fx> — <framing name from PLAN §8>.
Findings already filed in this lane (do not re-file these root causes):
<"- <finding-id>: <title>" per line, or "none">
Follow your agent instructions and review/PLAN.md. Finish with the final-message format from your instructions.
```

### `validate`

1. **Build the queue:** every `review/findings/<id>/` with no `review/verdicts/<id>.md`.
2. **Run** in waves of `N` (default 6) with `subagent_type: sn-validator`. The prompt is exactly:

   ```
   Validate finding <id>. Follow your agent instructions and review/PLAN.md.
   ```

   **Pass nothing else.** Validators are blind: no hunter id context, no summaries, no hints.
3. **Afterwards:** run the tripwire, then report a table of `id | verdict | class | severity`, and the confirmed and not-reproduced counts per lane.

### `triage`

Require at least one verdict to exist. Spawn `sn-triage` with `Produce review/triage/CLUSTERS.md, review/regressions/, and review/REPORT.md per your instructions.` When it returns:

1. Run the tripwire.
2. Report the cluster counts by severity, the S1 titles, and how many regression tests fail today.
3. Tell Matt that `review/REPORT.md` is ready.

### `critic`

Spawn `sn-design-critic` with `Write review/critique/CRITIQUE.md per your instructions.` Relay its final message.

### `status`

Do not spawn agents. Report:

- which phases are done (from STATUS.md and the files present)
- the hunters run versus the §9 allocation (hunt logs present)
- the findings filed, the findings validated, and the verdicts by type
- the tripwire state
- the next suggested command

## Rules

- If an agent fails, times out or hits its turn cap, record that in STATUS.md and continue with the rest of the wave. A hunter that ends at its turn cap without a hunt log can be re-run with `/sn-review hunt <id>`.
- Never pass a hunter's reasoning, notes or hunt log to a validator.
- Do not merge regression tests into `test/`. That is Matt's decision.
- Keep your messages to Matt short. Lead with what he needs to decide or do next.
