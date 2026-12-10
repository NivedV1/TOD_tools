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

## Commit and PR descriptions: say what each function is for

When writing a commit message or PR description that mentions changed
functions, add a short section describing what each function is used for —
its role in the engine/game, when it runs, and what it operates on — not
just what changed in it. One or two sentences per function is enough.
For example:

```
Node::_88D230(a1)
  Purpose: recursively marks a subtree's nodes for quad-tree refresh
  (sets HasQuadTree/dirty bits, then re-runs AuxQuadTree::_8A3320).
  Called from Character::Instantiate for the character's children.
```

Apply the same habit to comments on newly added functions in code:
state the function's purpose, not only its provenance address.
