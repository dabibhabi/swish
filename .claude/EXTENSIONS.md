# Claude Code — more ways to power Swish

Beyond agents, skills, and hooks already in this folder. Prioritized for this repo.

## Use soon (high fit)

| Feature | Why for Swish | How |
|---------|---------------|-----|
| **`/verify` + `/run-skill-generator`** | Encodes make build/run + visual check so every agent follows the same recipe | In Claude Code: `/run-skill-generator` once; commit `.claude/skills/run-swish/` (or let `/verify` record) |
| **`.claude/rules/` path rules** | File-specific always-on rules without bloating CLAUDE.md (e.g. `shaders/**` → MoltenVK; `src/debug/**` → gating) | Add `.md` rules with `paths:` frontmatter — see [memory / rules](https://code.claude.com/docs/en/memory) |
| **Permissions deny list** | Hard-block tools without a hook script | In `settings.json`: `"permissions": { "deny": ["Bash(git push *)", "Edit(build/**)"] }` — complements hooks |
| **Bundled `/code-review`** | Diff review after a feature agent finishes | Invoke manually or from `product-orchestrator` |
| **MCP: GitHub (`gh`)** | PRs, issues, CI checks for Swish | `claude mcp add` / project `.mcp.json` if you want PR automation |
| **Plugin package** | Share this agents+skills+hooks pack across `swish` worktrees / bench repo | Add `.claude-plugin/plugin.json` at plugin root; see [plugins](https://code.claude.com/docs/en/plugins) |

## Use when the work gets big

| Feature | Why | Notes |
|---------|-----|-------|
| **Agent teams** | Parallel realism + physics + docs with shared task list | Experimental; `CLAUDE_CODE_EXPERIMENTAL_AGENT_TEAMS=1` — good for Phase B + clearcoat in parallel |
| **`isolation: worktree`** on agents | Risky experiments (HDRI, traffic) without dirtying main tree | Frontmatter on implementer agents |
| **`memory: project`** on specialists | Persist Chrono/tire learnings across sessions | e.g. `vehicle-dynamics-engineer` |
| **Headless `-p` + CI** | Nightly `make test` triage | Agent SDK / `claude -p` with build-verify-engineer |
| **Statusline** | Show branch + test status in the TUI | `/statusline` or `statusLine` in settings |

## Already covered here

- **CLAUDE.md** — always-on project law  
- **Agents** — 19 domain specialists  
- **Skills** — 27 preloadable playbooks  
- **Hooks** — Tier 1+2 policy in `settings.json`

## Skip / low priority for now

- Generic marketplace game-dev agents (yours are Swish-specific and better)  
- Extra MCP (Slack, browsers) unless you have a concrete loop  
- Heavy `Stop` hard-blocks (we use soft reminders to avoid stop-loops)

## Quick checks

```text
/hooks          # confirm Swish hooks loaded
/skills         # list project skills
/doctor         # config health + skill listing budget
/verify         # after a visual or build-sensitive change
```
