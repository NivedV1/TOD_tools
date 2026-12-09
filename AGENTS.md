# AGENTS.md — instructions for AI agents working on this repo

## GitHub remotes: only work in the fork, never upstream

This checkout has two GitHub remotes:

- `origin` = `Michael0ne/TOD_tools` — the original/upstream repo. **Read-only
  for agents: never create pull requests, issues, or comments there.**
- `fork` = `NivedV1/TOD_tools` — the repo owner's fork. **All branches, PRs,
  and issues go here, and nowhere else.**

Default PR setup unless the owner says otherwise: `--repo NivedV1/TOD_tools`,
head = the working branch, base = `linux-port`. Push branches to `fork` only;
never push to `origin`.
