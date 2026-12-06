#!/bin/bash
# Screenshot swish running on the Arch box, from this Mac. Run with --help for every option.
set -euo pipefail
HOST=${ARCH_HOST:-arch@archnyc}

usage() { cat <<'EOF'
shot.sh: screenshot swish on the Arch machine (Hyprland), copy the PNG(s) back to this Mac.

Usage: scripts/arch/shot.sh [options]

  -d, --delay SECS     wait before the first shot (default 3)
  -n, --count N        take N shots (default 1)
  -i, --interval SECS  seconds between shots when N > 1 (default 2)
  -m, --monitor        shoot the whole monitor instead of just the swish window
      --mon NAME       monitor for --monitor and --launch (default DP-1)
  -w, --workspace N    workspace --launch puts swish on (default 1)
  -c, --cursor         include the mouse cursor (off by default)
  -o, --out DIR        where the PNGs land on this Mac (default ~/Pictures/swish-shots)
      --name TEXT      file name prefix (default swish)
      --open           open the shot(s) in Preview afterwards
      --no-focus       do not bring the swish window to the front first
  -l, --launch [debug|release]
                       start swish (~/Current_Projects/swish build) if it is not running,
                       put it on the workspace above, then shoot. Default build: debug
  -f, --fullscreen     with --launch: make the swish window fullscreen
  -e, --env VAR=VALUE  with --launch: pass a setting to swish (repeatable), e.g.
                       -e SWISH_TOD=5  -e SWISH_CAMERA=chase  -e SWISH_SPAWN=bqe,1200,1,0
      --wait SECS      with --launch: extra seconds for the world to load (default 15)
      --list           list monitors, workspaces and windows on Arch, then exit
  -h, --help           this text

Examples:
  scripts/arch/shot.sh                         # swish window, after 3 s
  scripts/arch/shot.sh -d 10                   # wait 10 s (time to get into position)
  scripts/arch/shot.sh -n 5 -i 3 --open        # 5 shots, 3 s apart, open them
  scripts/arch/shot.sh -m                      # the whole DP-1 monitor
  scripts/arch/shot.sh -l -f -e SWISH_TOD=5    # start swish at midnight, fullscreen, shoot

Settings for -e: SWISH_TOD=0-5 (0 dawn, 2 noon, 5 midnight), SWISH_CAMERA=chase|hood|bumper|roof|side|
helicopter|free-fly, SWISH_SPAWN=road,metres,dir,lane (road: lie bqe gcp vanwyck clearview cip).
Env: ARCH_HOST (default arch@archnyc).
EOF
}

DELAY=3 COUNT=1 INTERVAL=2 MODE=window MON=DP-1 WS=1 CURSOR=0 OUT="$HOME/Pictures/swish-shots"
NAME=swish OPEN=0 FOCUS=1 LAUNCH="" FULL=0 WAIT=15 LIST=0 ENVS=()
num() { [[ "$2" =~ ^[0-9]+([.][0-9]+)?$ ]] || { echo "$1 needs a number, got '$2'" >&2; exit 2; }; }
while [ $# -gt 0 ]; do
  case "$1" in
    -d|--delay) num "$1" "${2:-}"; DELAY=$2; shift 2 ;;
    -n|--count) [[ "${2:-}" =~ ^[1-9][0-9]*$ ]] || { echo "$1 needs a whole number" >&2; exit 2; }; COUNT=$2; shift 2 ;;
    -i|--interval) num "$1" "${2:-}"; INTERVAL=$2; shift 2 ;;
    -m|--monitor) MODE=monitor; shift ;;
    --mon) MON=${2:?--mon needs a name}; shift 2 ;;
    -w|--workspace) [[ "${2:-}" =~ ^[0-9]+$ ]] || { echo "$1 needs a number" >&2; exit 2; }; WS=$2; shift 2 ;;
    -c|--cursor) CURSOR=1; shift ;;
    -o|--out) OUT=${2:?--out needs a folder}; shift 2 ;;
    --name) NAME=${2:?--name needs text}; shift 2 ;;
    --open) OPEN=1; shift ;;
    --no-focus) FOCUS=0; shift ;;
    -l|--launch) LAUNCH=debug; case "${2:-}" in debug|release) LAUNCH=$2; shift ;; esac; shift ;;
    -f|--fullscreen) FULL=1; shift ;;
    -e|--env) [[ "${2:-}" =~ ^SWISH_[A-Z_]+=[A-Za-z0-9_.,:-]*$ ]] || { echo "$1 wants SWISH_NAME=value, got '${2:-}'" >&2; exit 2; }; ENVS+=("$2"); shift 2 ;;
    --wait) num "$1" "${2:-}"; WAIT=$2; shift 2 ;;
    --list) LIST=1; shift ;;
    -h|--help) usage; exit 0 ;;
    *) echo "unknown option: $1 (see --help)" >&2; exit 2 ;;
  esac
done
[[ "$MON" =~ ^[A-Za-z0-9_.-]+$ ]] || { echo "bad monitor name: $MON" >&2; exit 2; }
[[ "$NAME" =~ ^[A-Za-z0-9_.-]+$ ]] || { echo "--name: letters, digits, . _ - only" >&2; exit 2; }

STAMP=$(date +%Y%m%d-%H%M%S)
# Remote side: plain bash on Arch; options arrive as env assignments (all validated above).
REMOTE=$(cat <<'EOF'
set -euo pipefail
export XDG_RUNTIME_DIR=/run/user/$(id -u) WAYLAND_DISPLAY=wayland-1 DISPLAY=:0
export HYPRLAND_INSTANCE_SIGNATURE=$(ls -t "$XDG_RUNTIME_DIR/hypr" | head -1)
dsp() { hyprctl dispatch "$1" >/dev/null; }
if [ "$LIST" = 1 ]; then
  echo "== monitors";   hyprctl monitors -j   | jq -r '.[] | "\(.name)  \(.width)x\(.height) at \(.x),\(.y)  workspace \(.activeWorkspace.id)"'
  echo "== workspaces"; hyprctl workspaces -j | jq -r 'sort_by(.id)[] | "\(.id) on \(.monitor)  (\(.windows) windows)"'
  echo "== windows";    hyprctl clients -j    | jq -r '.[] | "ws \(.workspace.id)  \(.size[0])x\(.size[1])  \(.title)"'
  exit 0
fi
win() { hyprctl clients -j | jq -r '[.[] | select(.title | startswith("swish  |"))][0] // empty | "\(.address) \(.at[0]),\(.at[1]) \(.size[0])x\(.size[1])"'; }
W=$(win)
if [ -z "$W" ] && [ -n "$LAUNCH" ]; then
  BIN=build-debug/swish; [ "$LAUNCH" = release ] && BIN=build/swish
  cd ~/Current_Projects/swish; [ -x "$BIN" ] || { echo "no $BIN on Arch: build it first (make debug / make build)" >&2; exit 1; }
  dsp "hl.dsp.workspace.move({ workspace = $WS, monitor = \"$MON\" })" || true
  dsp "hl.dsp.focus({ workspace = $WS })"
  env $SWENV setsid nohup "./$BIN" >/tmp/swish_run.log 2>&1 < /dev/null &
  for _ in $(seq 1 40); do W=$(win); [ -n "$W" ] && break; sleep 1; done
  [ -n "$W" ] || { echo "swish did not open a window; log:" >&2; tail -5 /tmp/swish_run.log >&2; exit 1; }
  dsp "hl.dsp.window.move({ workspace = $WS, window = \"address:${W%% *}\" })"
  [ "$FULL" = 1 ] && dsp "hl.dsp.window.fullscreen({ window = \"address:${W%% *}\" })"
  echo "launched $BIN on workspace $WS; loading for ${WAIT}s"; sleep "$WAIT"
fi
[ -n "$W" ] || [ "$MODE" = monitor ] || { echo "swish is not running on Arch (use --launch, or --monitor for the whole screen)" >&2; exit 1; }
[ -n "$W" ] && [ "$FOCUS" = 1 ] && dsp "hl.dsp.focus({ window = \"address:${W%% *}\" })"
sleep "$DELAY"
CUR=(); [ "$CURSOR" = 1 ] && CUR=(-c)
for k in $(seq 1 "$COUNT"); do
  f=/tmp/${NAME}-${STAMP}-$k.png
  if [ "$MODE" = monitor ]; then grim "${CUR[@]}" -o "$MON" "$f"
  else W=$(win); [ -n "$W" ] || { echo "swish window closed" >&2; exit 1; }; grim "${CUR[@]}" -g "${W#* }" "$f"; fi
  echo "$f"
  if [ "$k" -lt "$COUNT" ]; then sleep "$INTERVAL"; fi
done
EOF
)

SWENV=""; for e in ${ENVS[@]+"${ENVS[@]}"}; do SWENV+="$e "; done
VARS="LIST=$LIST LAUNCH=$LAUNCH WS=$WS MON=$MON FULL=$FULL WAIT=$WAIT MODE=$MODE FOCUS=$FOCUS DELAY=$DELAY \
COUNT=$COUNT INTERVAL=$INTERVAL CURSOR=$CURSOR NAME=$NAME STAMP=$STAMP SWENV='$SWENV'"
[ "$LIST" = 1 ] && { ssh "$HOST" "$VARS bash -s" <<<"$REMOTE"; exit 0; }

mkdir -p "$OUT"
FILES=$(ssh "$HOST" "$VARS bash -s" <<<"$REMOTE" | grep '^/tmp/' || true)
[ -n "$FILES" ] || { echo "no shots taken" >&2; exit 1; }
got=()
for f in $FILES; do
  scp -q "$HOST:$f" "$OUT/" && ssh "$HOST" "rm -f '$f'" && got+=("$OUT/$(basename "$f")")
done
printf 'saved %s\n' "${got[@]}"
[ "$OPEN" = 1 ] && open "${got[@]}"
exit 0
