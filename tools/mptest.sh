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
#   tools/mptest.sh --single               # single player comparison run instead
#   tools/mptest.sh --single --scale 3     # frame at 3x (HD path)
#   tools/mptest.sh --seed 12345           # fixed random seed (same map again)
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
# the AI civilisations (cities, units, gold, advances) and map terrain.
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
single=0
port=21157
scale=1
seed=0

while [ $# -gt 0 ]; do
    case "$1" in
        --turns) turns=$2; shift 2 ;;
        --ai) ai_players=$2; shift 2 ;;
        --timeout-minutes) timeout_minutes=$2; shift 2 ;;
        --show) show=1; shift ;;
        --anet-log) anet_log=1; shift ;;
        --shot-every) shot_every=$2; shift 2 ;;
        --idle) idle=1; shift ;;
        --single) single=1; shift ;;
        --port) port=$2; shift 2 ;;
        --scale) scale=$2; shift 2 ;;
        --seed) seed=$2; shift 2 ;;
        *) echo "Unknown option: $1" >&2; exit 1 ;;
    esac
done

# fixed random seed, so a run makes the same map again
if [ "$seed" -ne 0 ]; then export CTP2_TEST_SEED="$seed"; else unset CTP2_TEST_SEED; fi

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
    cp "$build/ctp2" "$build/anet.inf" "$build/appstr.txt" "$dir/"
    # Each instance is one directory further from ctp2_data and Scenarios.
    sed -E 's|^(\.\.[/\\])(\.\.[/\\])|\1\1\2|' "$build/civpaths.txt" > "$dir/civpaths.txt"
    cp "$build"/dll/map/*.so "$dir/dll/map/" 2>/dev/null || true
    # A partial profile would leave the map generator names empty.
    cat "$root/ctp2_data/default/gamedata/profile.txt" > "$dir/userprofile-utf8.txt"
    cat >> "$dir/userprofile-utf8.txt" <<EOF

WindowedMode=Yes
ScreenResWidth=800
ScreenResHeight=600
TryWindowsResolution=No
FullScreenMovies=No
SfxVolume=0
VoiceVolume=0
MusicVolume=0
DisplayScale=$scale
EOF
    echo "$dir"
}

# result file of one instance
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

play_arg=()
[ "$idle" -eq 1 ] && play_arg=(autoplay=0)
show_arg=()
[ "$show" -eq 1 ] && show_arg=(autoshow)

# --- single player comparison run: one instance, same profile, as many
# civilisations as the network game (the second human becomes an AI)
if [ "$single" -eq 1 ]; then
    dir=$(prepare_instance autotest_single)
    echo "Single player: $dir, rounds: $turns"
    ( cd "$dir" && exec ./ctp2 nointromovie "autoturns=$turns" "autoshots=$shot_every" \
        "autoai=$ai_players" autosingle "${play_arg[@]}" "${show_arg[@]}" ) &
    single_pid=$!
    deadline=$(( $(date +%s) + timeout_minutes * 60 ))
    while [ "$(date +%s)" -lt "$deadline" ] && kill -0 "$single_pid" 2>/dev/null; do sleep 5; done
    kill "$single_pid" 2>/dev/null || true
    wait "$single_pid" 2>/dev/null || true

    r=$(read_result "$dir" single)
    who=${r%%|*}; rest=${r#*|}; ok=${rest%%|*}; text=${rest#*|}
    printf '%-7s %-4s %s\n' "$who" "$ok" "$text"
    last_round_stats=$(command grep -o " stats round $turns " "$dir/autotest_log.txt" 2>/dev/null | tail -1 || true)
    if [ -n "$last_round_stats" ]; then
        echo "Game state in round $turns:"
        command grep " stats round $turns " "$dir/autotest_log.txt" 2>/dev/null |
            while IFS= read -r line; do echo "  ${line#* player }"; done || true
    fi
    [ "$ok" = "OK" ] && exit 0
    exit 1
fi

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

# terrain at the end (both write autotest_map_end.txt when they quit; the
# environment flags may differ by the AI moves in between, terrain may not)
map_text="end maps missing"
host_map="$host_dir/autotest_map_end.txt"
client_map="$client_dir/autotest_map_end.txt"
if [ -f "$host_map" ] && [ -f "$client_map" ]; then
    host_cells=$(wc -l < "$host_map")
    client_cells=$(wc -l < "$client_map")
    terrain_diff=$(paste "$host_map" "$client_map" 2>/dev/null | awk '{if ($3 != $7) d++} END {print d+0}')
    map_text="terrain of $host_cells map cells identical"
    if [ "$terrain_diff" -gt 0 ] || [ "$host_cells" != "$client_cells" ]; then
        mismatches+=("  map: $terrain_diff of $host_cells cells have a different terrain")
    fi
fi

echo ""
if [ "${#mismatches[@]}" -gt 0 ]; then
    echo "Desync check: ${#mismatches[@]} differences between host and client ($compared AI values compared):"
    printf '%s\n' "${mismatches[@]}" | sort
    failed=1
else
    echo "Desync check: $compared AI values identical on host and client, $map_text"
fi

if [ "$failed" -eq 1 ]; then
    echo "MULTIPLAYER TEST FAILED"
    exit 1
fi
echo "MULTIPLAYER TEST PASSED"
exit 0
