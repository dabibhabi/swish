#!/bin/bash
# Sync the hand-work workbook, the audit READMEs and docs/project-ambition (pages, PDFs, papers) between this Mac and
# the Arch Obsidian vault.
#   scripts/arch/sync_workbook.sh push [-n]   Mac -> Arch
#   scripts/arch/sync_workbook.sh pull [-n]   Arch -> Mac
#   scripts/arch/sync_workbook.sh both [-n]   pull, then push (use this if you edit on both machines)
# -n = dry run (lists what would change). Newer file wins (rsync --update): a file edited more recently on the
# receiving side is never overwritten. Nothing is deleted on either side. No git involved.
# Env: ARCH_HOST (default arch@archnyc), ARCH_VAULT (default Current_Projects/swish, relative to the remote home).
set -euo pipefail
HOST=${ARCH_HOST:-arch@archnyc}
VAULT=${ARCH_VAULT:-Current_Projects/swish}
MODE=${1:?usage: sync_workbook.sh push|pull|both [-n]}
DRY=""; [ "${2:-}" = "-n" ] && DRY=--dry-run
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$ROOT"

# The paths that travel: the workbook, the audit READMEs (main + one per topic), all of docs/project-ambition.
LIST=$(mktemp); trap 'rm -f "$LIST"' EXIT
{ find workbook -type f -name '*.md'; echo docs/audit/README.md; ls docs/audit/*/README.md; find docs/project-ambition -type f; } | sort >"$LIST"

# --update: keep the newer copy; -t: keep mtimes so --update keeps working next time; -R via --files-from.
OPTS=(-rt --update --itemize-changes $DRY --files-from="$LIST")

push() { ssh "$HOST" "mkdir -p '$VAULT'" && rsync "${OPTS[@]}" ./ "$HOST:$VAULT/"; }
# Pull lists what exists on Arch (so pages made only there come back too, and Mac-only files are not asked for).
pull() {
  local rl; rl=$(mktemp)  # its own list: `both` must not lose the Mac list that push needs
  ssh "$HOST" "cd '$VAULT' && { find workbook -type f -name '*.md' 2>/dev/null; ls docs/audit/README.md docs/audit/*/README.md 2>/dev/null; find docs/project-ambition -type f 2>/dev/null; } | sort" >"$rl"
  rsync -rt --update --itemize-changes $DRY --files-from="$rl" "$HOST:$VAULT/" ./
  rm -f "$rl"
}

case "$MODE" in
  push) push ;;
  pull) pull ;;
  both) pull; push ;;
  *) echo "usage: sync_workbook.sh push|pull|both [-n]" >&2; exit 2 ;;
esac
echo "sync $MODE done (${DRY:-applied}): $HOST:$VAULT"
