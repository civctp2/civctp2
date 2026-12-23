#!/bin/bash
# Unattended multiplayer test: starts a host and a client of the built game
# on this PC, lets them play a direct-connection game by themselves and
# checks the result. Nothing to click, the game windows stay hidden.
#
#   tools/mptest.sh                        # 20 rounds, 2 AI civs
#   tools/mptest.sh --turns 50 --ai 3
#   tools/mptest.sh --show                 # watch the two windows
#   tools/mptest.sh --anet-log             # network library with logging (dp.log)
#   tools/mptest.sh --shot-every 5         # screenshot every 5th round (0 = none)
#   tools/mptest.sh --idle                 # test players only end their turns
#
# By default the two test players play a simple turn (settle, walk, fill
# build queues, pick research), so their actions go over the network.
#
# Each instance logs a stats line per player and round (cities, units,
# gold, advances) and saves a screenshot of its own turn start as
# autotest_round_<nnn>.png in its folder, also while the window is hidden.
#
# Needs the game data in the working copy (ctp2_data, Scenarios) and a
# Linux build (make -j$(nproc)); run from the repository root.
#
# What it checks: both instances reach the requested round, nobody crashes
# or hangs, no database CRC errors, no resync requests (= client state did
# not drift from the host), and host and client log identical values for
# the AI civilisations (cities, units, gold, advances).
#
# --anet-log needs the build configured with --enable-logging (Makefile.am
# links libdp2l.la into ctp2 itself then, unlike Windows' swappable
# anet2l.dll - so there is nothing to copy, just the per-instance dp.ini.

set -euo pipefail

turns=20
ai_players=2
timeout_minutes=30
show=0
anet_log=0
shot_every=1
idle=0
port=21157

while [ $# -gt 0 ]; do
    case "$1" in
        --turns) turns=$2; shift 2 ;;
        --ai) ai_players=$2; shift 2 ;;
        --timeout-minutes) timeout_minutes=$2; shift 2 ;;
        --show) show=1; shift ;;
        --anet-log) anet_log=1; shift ;;
        --shot-every) shot_every=$2; shift 2 ;;
        --idle) idle=1; shift ;;
        --port) port=$2; shift 2 ;;
        *) echo "Unknown option: $1" >&2; exit 1 ;;
    esac
done

root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
ctp_dir="$root/ctp2_code/ctp"
build="$ctp_dir"
[ -x "$build/ctp2" ] || { echo "No build at $build/ctp2 - run make -j\$(nproc) first" >&2; exit 1; }

# --- prepare two program folders next to the build (paths in civpaths.txt are relative)
prepare_instance() {
    local name=$1
    local dir="$ctp_dir/$name"
    rm -rf "$dir"
    mkdir -p "$dir/dll/map"
    cp "$build/ctp2" "$build/civpaths.txt" "$build/anet.inf" "$build/appstr.txt" "$dir/"
    cp "$build"/dll/map/*.so "$dir/dll/map/" 2>/dev/null || true
    cat > "$dir/userprofile.txt" <<'EOF'
WindowedMode=Yes
ScreenResWidth=800
ScreenResHeight=600
TryWindowsResolution=No
FullScreenMovies=No
SfxVolume=0
VoiceVolume=0
MusicVolume=0
EOF
    echo "$dir"
}

host_dir=$(prepare_instance autotest_host)
client_dir=$(prepare_instance autotest_client)

# network library with logging: both write dp.log next to the exe
if [ "$anet_log" -eq 1 ]; then
    for dir in "$host_dir" "$client_dir"; do
        cat > "$dir/dp.ini" <<'EOF'
[Debug]
All=1
ToLog=1
Logfile=dp.log
EOF
        rm -f "$dir/dp.log"
    done
fi

echo "Host:   $host_dir"
echo "Client: $client_dir"
echo "Rounds: $turns, AI civilisations: $ai_players"

show_arg=()
[ "$show" -eq 1 ] && show_arg=(autoshow)
play_arg=()
[ "$idle" -eq 1 ] && play_arg=(autoplay=0)

( cd "$host_dir" && exec ./ctp2 nointromovie "autoturns=$turns" "autoshots=$shot_every" "${play_arg[@]}" "${show_arg[@]}" \
    autohost "autoai=$ai_players" autoname=AutoHost ) &
host_pid=$!
sleep 8

( cd "$client_dir" && exec ./ctp2 nointromovie "autoturns=$turns" "autoshots=$shot_every" "${play_arg[@]}" "${show_arg[@]}" \
    "autojoin=127.0.0.1:$port" autoname=AutoClient ) &
client_pid=$!

# --- wait
deadline=$(( $(date +%s) + timeout_minutes * 60 ))
last_status=""
while [ "$(date +%s)" -lt "$deadline" ]; do
    host_alive=1;   kill -0 "$host_pid"   2>/dev/null || host_alive=0
    client_alive=1; kill -0 "$client_pid" 2>/dev/null || client_alive=0
    [ "$host_alive" -eq 0 ] && [ "$client_alive" -eq 0 ] && break

    sleep 5
    host_round=$(command grep -o '\] round [0-9]*' "$host_dir/autotest_log.txt" 2>/dev/null | tail -1 || true)
    client_round=$(command grep -o '\] round [0-9]*' "$client_dir/autotest_log.txt" 2>/dev/null | tail -1 || true)
    status="host: ${host_round:--}  client: ${client_round:--}"
    if [ "$status" != "$last_status" ]; then
        echo "  rounds  $status"
        last_status=$status
    fi
    [ "$host_alive" -eq 0 ] && [ ! -f "$host_dir/autotest_result.txt" ] && break
    [ "$client_alive" -eq 0 ] && [ ! -f "$client_dir/autotest_result.txt" ] && break
done

kill "$host_pid" "$client_pid" 2>/dev/null || true
wait "$host_pid" "$client_pid" 2>/dev/null || true

# --- evaluate
read_result() {
    local dir=$1 who=$2
    local file="$dir/autotest_result.txt"
    if [ ! -f "$file" ]; then
        local last
        last=$(tail -1 "$dir/autotest_log.txt" 2>/dev/null || true)
        echo "$who|FAIL|no result file (crashed, hung or timed out); last log line: $last"
        return
    fi
    local result rounds crc_errors resync_requests resyncs_sent seconds
    result=$(command grep '^result=' "$file" | cut -d= -f2)
    rounds=$(command grep '^rounds=' "$file" | cut -d= -f2)
    crc_errors=$(command grep '^crc_errors=' "$file" | cut -d= -f2)
    resync_requests=$(command grep '^resync_requests=' "$file" | cut -d= -f2)
    resyncs_sent=$(command grep '^resyncs_sent=' "$file" | cut -d= -f2)
    seconds=$(command grep '^seconds=' "$file" | cut -d= -f2)
    local ok=FAIL
    [ "$result" = "ok" ] && [ "$crc_errors" = "0" ] && [ "$resync_requests" = "0" ] && ok=OK
    echo "$who|$ok|result=$result rounds=$rounds crc_errors=$crc_errors resync_requests=$resync_requests resyncs_sent=$resyncs_sent seconds=$seconds"
}

echo ""
failed=0
for r in "$(read_result "$host_dir" host)" "$(read_result "$client_dir" client)"; do
    who=${r%%|*}; rest=${r#*|}; ok=${rest%%|*}; text=${rest#*|}
    printf '%-7s %-4s %s\n' "$who" "$ok" "$text"
    [ "$ok" = "FAIL" ] && failed=1
done

# --- how the game went: last stats of the host, screenshots of both
last_round_stats=$(command grep -o ' stats round [0-9]*' "$host_dir/autotest_log.txt" 2>/dev/null | tail -1 | awk '{print $3}' || true)
if [ -n "$last_round_stats" ]; then
    [ "$last_round_stats" -gt "$turns" ] && last_round_stats=$turns
    echo ""
    echo "Game state in round $last_round_stats (host view):"
    command grep " stats round $last_round_stats " "$host_dir/autotest_log.txt" 2>/dev/null |
        while IFS= read -r line; do echo "  ${line#* player }"; done || true
fi
for dir in "$host_dir" "$client_dir"; do
    shots=$(ls "$dir"/autotest_round_*.png 2>/dev/null | wc -l || true)
    [ "${shots:-0}" -gt 0 ] && echo "Screenshots: $shots in $dir (autotest_round_<nnn>.png)"
done

# --- desync check: the AI civilisations as host and client see them.
# The client's round counter runs one turn ahead; between the host's round N
# start and the client's round N+1 start only the host itself moves, so the
# AI values must be identical.
read_ai_stats() {
    local dir="$1"
    local -n out_arr="$2"
    local file="$dir/autotest_log.txt"
    [ -f "$file" ] || return 0
    while IFS= read -r line; do
        if [[ $line =~ \ stats\ round\ ([0-9]+)\ player\ ([0-9]+)\ ai:\ (.*)$ ]]; then
            out_arr["${BASH_REMATCH[1]}/${BASH_REMATCH[2]}"]="${BASH_REMATCH[3]}"
        fi
    done < "$file"
}
declare -A host_ai client_ai
read_ai_stats "$host_dir" host_ai
read_ai_stats "$client_dir" client_ai

compared=0
mismatches=()
for key in "${!host_ai[@]}"; do
    round=${key%%/*}
    player=${key#*/}
    [ "$round" -ge "$turns" ] && continue   # the client has left by then
    ckey="$((round + 1))/$player"
    if [ -n "${client_ai[$ckey]+x}" ]; then
        compared=$((compared + 1))
        if [ "${host_ai[$key]}" != "${client_ai[$ckey]}" ]; then
            mismatches+=("  round $round player $player: host '${host_ai[$key]}' client '${client_ai[$ckey]}'")
        fi
    fi
done

echo ""
if [ "${#mismatches[@]}" -gt 0 ]; then
    echo "Desync check: ${#mismatches[@]} of $compared AI values differ between host and client:"
    printf '%s\n' "${mismatches[@]}" | sort
    failed=1
else
    echo "Desync check: $compared AI values identical on host and client"
fi

if [ "$failed" -eq 1 ]; then
    echo "MULTIPLAYER TEST FAILED"
    exit 1
fi
echo "MULTIPLAYER TEST PASSED"
exit 0
