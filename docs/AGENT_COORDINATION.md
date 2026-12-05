# Agent coordination

Use the [factory board](https://github.com/ekhve/Doinua/issues/1) and the story PR as the shared record.
Before starting, check open PRs, branch heads, and the work already claimed on the board. Each agent updates
only its own row. Use the story and decision number blocks on the board and the current release order in
[D-126](https://github.com/ekhve/Doinua/issues/29). Record one implementer per story and one story branch per PR.
If a change touches a shared interface or another story's files, coordinate the order on the PR before editing.

| Role | Responsibility |
| --- | --- |
| Implementer | Own the story branch, preserve approved scope, and post the commit, tests, screenshots, and documentation changes for review. |
| Independent reviewer, when available | Review the exact PR head. Check the change against the story and approvals, inspect regressions and test coverage, and record findings or a clear review result on the PR. The implementer addresses findings. |
| Factory lead | Keep the issue and PR current, verify the applicable gates and owner approvals, and merge in dependency order. |
| Product owner | Decide scope, review screens that need approval, and validate the physical FM-1 at handoff. |

When both agents are available, each can implement a separate story and review the other's changes.
When only one is available, that agent continues and records a separate self-review pass against the same
checklist. Mark that review as self-review. The normal tests, documentation, and owner gates apply in both cases.

At handoff, record the branch and exact commit, completed and pending checks, relevant approvals, and the next
action or blocker on the PR. A reviewer checks the new head again when a fix changes the reviewed behavior.
Use the [prototype check guidance](../CLAUDE.md#prototype-checks-and-final-gates) to choose focused
checks during development and identify the final gates for the candidate.

## Retrospectives

The implementer (Claude or Codex) posts a short retrospective on each merged PR. The reviewer
can add their perspective. For a story spanning several PRs, summarize story cycle time once on
the story issue after the last required PR merges. Apply this to open PRs as they finish.

- **Cycle time:** First commit to merge for the PR. First recorded claim to last required merge
  for the story. Use linked GitHub timestamps where available and mark missing times as unknown.
- **Bottlenecks:** Record material time in CI queue and execution, review or owner approval,
  and dependency waits. Count full Factory reruns and note why. Include time to first useful
  failure when it explains a delay. Waits can overlap, so avoid adding them as if they were
  distinct. Track the artifact handoff and physical FM-1 validation separately from merge time.
- **Lessons:** Name one thing to repeat, the main bottleneck, and one concrete improvement to
  try or keep. Link the evidence where available.

After the next five completed PRs, review the notes together. Propose shared factory rules for
recurring findings and check whether experiments improved the next comparable change. Follow the
existing owner decision process for changes to gates and approvals.
