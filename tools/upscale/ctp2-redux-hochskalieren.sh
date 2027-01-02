#!/usr/bin/env bash
# ctp2-redux: upscales the graphics of your own Call to Power II
# installation for the HD display (sharp scaling 2x to 4x). Linux
# counterpart of ctp2-redux-upscale.ps1; same files, same format.
#
#   tools/upscale/ctp2-redux-hochskalieren.sh [--install DIR] [--scale N] [--force]
#                                              [--no-images] [--no-videos] [--no-terrain]
#                                              [--no-sprites] [--terrain-model NAME]
#                                              [--sprite-model NAME] [--language en|de]
#                                              [--work-dir DIR]
#
# The scratch work (decode/upscale/encode of thousands of small pictures)
# happens in --work-dir (default: $TMPDIR or /tmp), not under the game
# folder: the game folder is commonly on a FUSE filesystem (e.g. ntfs-3g
# for a Windows partition seen from Linux), and that per-file overhead
# dominates real upscaling time there. Only the final HD files are written
# under the game folder's redux_hires.
#
# Reads the images of the game (packages pic565.zfs/pat565.zfs and loose
# .tga files in graphics/pictures and graphics/patterns), enlarges them with
# Real-ESRGAN (model realesr-animevideov3, downloaded once from the official
# GitHub release) and writes them to ctp2_data/redux_hires/<scale>x. The
# original files are not touched; deleting redux_hires undoes everything.
# The game takes the HD version of an image when the folder for its
# scaling exists.
#
# The videos (videos/*.avi) go the same way frame by frame and become
# redux_hires/<scale>x/videos/<name>.mkv (H.264, original sound); needs
# ffmpeg on the PATH (apt/dnf/pacman install ffmpeg).
#
# The terrain of the map (gtset565.til: tiles, transitions, hats, rivers,
# improvements) is upscaled the same way into one file in the format of the
# game, redux_hires/<scale>x/tiles/gtset565.hd (see TileSet::ScaleUp), with
# the photo model realesrgan-x4plus (--terrain-model picks another one); the
# x4 family only makes 4x, so the result is made smaller to the scale.
#
# The sprites of the map (units, cities, goods, effects) come from the game
# itself: ctp2 spriteexport:<folder> (before any window opens) writes every
# frame as a 32 bit Targa named after a hash of its data; the upscaled result
# goes into redux_hires/<scale>x/sprites/sprites.hd (see spriteutils_HDFrame),
# with the photo model realesrgan-x4plus (--sprite-model picks another one).
# A picture that comes out noisy is upscaled once more on its own; still
# noisy, it stays enlarged by the game instead (not upscaled by this script).
#
# The pixel work (ZFS/RIM/TGA decode, PNG, the upscaled image back into a
# Targa) is done by ctp2_assets.py, the terrain by ctp2_tiles.py, the sprites
# by ctp2_sprites.py, all three next to this script; needs python3 (numpy
# recommended, for a smooth mask edge and faster terrain/sprite resizing:
# pip install numpy).

set -euo pipefail

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
assets_py="$script_dir/ctp2_assets.py"
tiles_py="$script_dir/ctp2_tiles.py"
sprites_py="$script_dir/ctp2_sprites.py"
for py in "$assets_py" "$tiles_py" "$sprites_py"; do
    if [ ! -f "$py" ]; then
        echo "ERROR: $(basename "$py") not found next to this script in $script_dir." >&2
        echo "       Run it from tools/upscale/ in the repo; don't copy just this .sh file elsewhere." >&2
        exit 1
    fi
done
mask_suffix=$(python3 -c "import sys; sys.path.insert(0, '$script_dir'); import ctp2_assets as ca; print(ca.MASK_SUFFIX)")

install=""
scale=0
force=0
no_images=0
no_videos=0
no_terrain=0
no_sprites=0
language=""
work_dir=""

esrgan_url="https://github.com/xinntao/Real-ESRGAN/releases/download/v0.2.5.0/realesrgan-ncnn-vulkan-20220424-ubuntu.zip"
esrgan_exe="realesrgan-ncnn-vulkan"
model="realesr-animevideov3"
terrain_model="realesrgan-x4plus"   # terrain: photo model (2026-10-28 comparison)
sprite_model="realesrgan-x4plus"    # sprites: photo model, same comparison

while [ $# -gt 0 ]; do
    case "$1" in
        --install) install="$2"; shift 2 ;;
        --scale)
            case "$2" in
                ''|*[!0-9]*) echo "ERROR: --scale needs a number (2, 3 or 4), not '$2'." >&2; exit 1 ;;
            esac
            scale="$2"; shift 2 ;;
        --force) force=1; shift ;;
        --no-images) no_images=1; shift ;;
        --no-videos) no_videos=1; shift ;;
        --no-terrain) no_terrain=1; shift ;;
        --no-sprites) no_sprites=1; shift ;;
        --terrain-model) terrain_model="$2"; shift 2 ;;
        --sprite-model) sprite_model="$2"; shift 2 ;;
        --language) language="$2"; shift 2 ;;
        --work-dir) work_dir="$2"; shift 2 ;;
        -h|--help) sed -n '2,49p' "$0"; exit 0 ;;
        *) echo "unknown argument: $1" >&2; exit 1 ;;
    esac
done

say() { echo "$@"; }
fail() { echo; echo "ERROR: $*" >&2; exit 1; }

command -v python3 >/dev/null 2>&1 || fail "python3 not found."

# --- the installation ---------------------------------------------------------
[ -n "$install" ] || install="$script_dir"
install="$(cd "$install" && pwd)"
data="$install/ctp2_data"
[ -f "$data/default/graphics/pictures/pic565.zfs" ] || \
    fail "No game data found in '$data'. The script belongs in the game folder (where ctp2_data is)."

# the program folder (working copy: ctp2_code/ctp, GOG: ctp2_program/ctp; a
# working copy with no built binary falls back to a GOG install next to it)
program=""
for p in ctp2_code/ctp ctp2_program/ctp; do
    if [ -f "$install/$p/ctp2" ]; then program="$install/$p"; break; fi
done
program_file() {
    [ -n "$program" ] || return 1
    [ -f "$program/$1" ] && echo "$program/$1" || return 1
}

# --- the scaling --------------------------------------------------------------
get_profile_scale() {
    local path line
    path=$(program_file userprofile-utf8.txt) || return 1
    line=$(grep -m1 '^DisplayScale=' "$path" 2>/dev/null || true)
    [ -n "$line" ] || return 1
    echo "${line#DisplayScale=}"
}

get_auto_scale() {
    # the same rule as the game: the largest factor that leaves 1024 x 768
    local res w h s=1
    res=$(command -v xrandr >/dev/null 2>&1 && xrandr --current 2>/dev/null | grep -m1 '\*' | awk '{print $1}' || true)
    if [ -z "$res" ]; then echo 1; return; fi
    w="${res%x*}"; h="${res#*x}"
    while [ "$s" -lt 4 ] && [ $((w / (s + 1))) -ge 1024 ] && [ $((h / (s + 1))) -ge 768 ]; do
        s=$((s + 1))
    done
    echo "$s"
}

if [ "$scale" -le 0 ]; then
    if profile_scale=$(get_profile_scale); then
        if [ "$profile_scale" -lt 0 ]; then
            fail "Scaling is off in the game (Options -> Graphics). Turn it on or start the script with --scale 2, 3 or 4."
        elif [ "$profile_scale" -eq 0 ]; then
            scale=$(get_auto_scale)
            say "Scaling: automatic -> ${scale}x"
        else
            scale="$profile_scale"
            say "Scaling from the game profile: ${scale}x"
        fi
    else
        scale=$(get_auto_scale)
        say "Scaling: automatic -> ${scale}x"
    fi
fi
if [ "$scale" -lt 2 ] || [ "$scale" -gt 4 ]; then
    say "Nothing to upscale at ${scale}x (possible: 2, 3, 4)."
    exit 0
fi

# --- the language folder (localized images override default ones) -----------
# like the game: LanguageDirectory of the profile, else the 4th line of civpaths
game_language="english"
if path=$(program_file civpaths.txt); then
    line=$(awk 'NF{c++; if (c==4) {print; exit}}' "$path")
    [ -n "$line" ] && game_language="$(echo "$line" | tr -d '[:space:]')"
fi
if path=$(program_file userprofile-utf8.txt); then
    line=$(grep -m1 '^LanguageDirectory=' "$path" 2>/dev/null || true)
    [ -n "$line" ] && game_language="${line#LanguageDirectory=}"
fi
[ -n "$language" ] || language="$game_language"

# --- folders --------------------------------------------------------------------
hires="$data/redux_hires"
target="$hires/${scale}x"
tools="$hires/_werkzeug"
# the scratch work, not under $install: a FUSE filesystem there (e.g. the
# game folder on an ntfs-3g mount) makes the many thousand small files of
# this step the bottleneck, with the GPU sitting idle
[ -n "$work_dir" ] || work_dir="${TMPDIR:-/tmp}"
work="$work_dir/ctp2-redux-arbeit${install//\//_}-${scale}x"
in_dir="$work/ein"
out_dir="$work/aus"
orig_dir="$work/original"
mkdir -p "$target" "$tools" "$in_dir" "$out_dir" "$orig_dir"

skipped_list="$target/_uebersprungen.txt"
touch "$skipped_list"

# the language the images and videos were made for: localized ones differ,
# so after a change of language a part counts as not done
made_for_other_language() {
    local file="$target/_sprache_$1.txt"
    [ -f "$file" ] || return 1
    [ "$(head -n1 "$file" 2>/dev/null)" != "$game_language" ]
}
mark_language() { echo "$game_language" > "$target/_sprache_$1.txt"; }
redo_images=$force
redo_videos=$force
made_for_other_language bilder && redo_images=1
made_for_other_language videos && redo_videos=1

cleanup() { rm -rf "$work"; }
trap cleanup EXIT

# --- Real-ESRGAN, once ----------------------------------------------------------
esrgan=$(find "$tools" -type f -name "$esrgan_exe" 2>/dev/null | head -n1 || true)
if [ -z "$esrgan" ]; then
    say "Downloading Real-ESRGAN (once, about 45 MB) from github.com/xinntao/Real-ESRGAN ..."
    zip="$tools/realesrgan.zip"
    if command -v curl >/dev/null 2>&1; then
        curl -fL "$esrgan_url" -o "$zip" || fail "Download failed."
    elif command -v wget >/dev/null 2>&1; then
        wget -q "$esrgan_url" -O "$zip" || fail "Download failed."
    else
        fail "Neither curl nor wget found."
    fi
    mkdir -p "$tools/realesrgan"
    unzip -oq "$zip" -d "$tools/realesrgan"
    rm -f "$zip"
    esrgan=$(find "$tools" -type f -name "$esrgan_exe" 2>/dev/null | head -n1 || true)
    [ -n "$esrgan" ] || fail "Real-ESRGAN was not found."
    chmod +x "$esrgan"
fi

say "Game folder: $install"
say "Language: $game_language, target: $target"

# --- upscale (the work folder must hold only the pictures of this step) -------
# Real-ESRGAN over a folder, in batches of at most 2000 pictures, each in a
# process of its own: one process over many thousand pictures starts to give
# noise after a while (seen with 60000 sprite pictures on an RTX 5090)
esrgan_batch=2000
invoke_esrgan() {
    local from="$1" to="$2" format="$3" use_model="${4:-$model}" use_scale="${5:-$scale}"
    local count
    count=$(find "$from" -maxdepth 1 -type f | wc -l)
    local batches=("$from")
    if [ "$count" -gt "$esrgan_batch" ]; then
        batches=()
        local files=()
        mapfile -t files < <(find "$from" -maxdepth 1 -type f | sort)
        local i=0 n=${#files[@]}
        while [ "$i" -lt "$n" ]; do
            local dir="$from/_teil$((i / esrgan_batch))"
            mkdir -p "$dir"
            local j=$i
            while [ "$j" -lt "$n" ] && [ "$j" -lt $((i + esrgan_batch)) ]; do
                mv "${files[$j]}" "$dir/"
                j=$((j + 1))
            done
            batches+=("$dir")
            i=$((i + esrgan_batch))
        done
    fi
    # Real-ESRGAN sometimes hangs at the end of a batch (seen with one picture
    # left of 2000): without a new result for some minutes it is stopped, and
    # only the pictures without a result go again, on the graphics card once
    # more, then on a second one if there is one (Real-ESRGAN has no
    # processor mode: -g -1 is "invalid gpu device")
    local attempt_extra=("" "" "-g 1")
    local stall_seconds=180
    local batch
    for batch in "${batches[@]}"; do
        local rest="$batch/_rest"
        local batch_ok=0
        local a
        for a in 0 1 2 3; do
            local missing=() f base noext
            while IFS= read -r f; do
                base=$(basename "$f")
                noext="${base%.*}"
                [ -f "$to/$noext.$format" ] || missing+=("$f")
            done < <(find "$batch" -maxdepth 1 -type f)
            if [ "${#missing[@]}" -eq 0 ]; then batch_ok=1; break; fi
            [ "$a" -eq 3 ] && break
            local source="$batch"
            if [ "$a" -gt 0 ]; then
                if [ -n "${attempt_extra[$a]}" ]; then
                    say "The graphics card did not work, trying a second one ..."
                else
                    say "Real-ESRGAN got stuck, upscaling the missing pictures (${#missing[@]}) again ..."
                fi
                rm -rf "$rest"; mkdir -p "$rest"
                cp "${missing[@]}" "$rest/"
                source="$rest"
            fi
            # shellcheck disable=SC2086
            "$esrgan" -i "$source" -o "$to" -n "$use_model" -s "$use_scale" -f "$format" ${attempt_extra[$a]} \
                > "$work/esrgan-out.log" 2> "$work/esrgan.log" &
            local pid=$! last=-1 since
            since=$(date +%s)
            while kill -0 "$pid" 2>/dev/null; do
                sleep 1
                local done_count
                done_count=$(find "$to" -maxdepth 1 -type f | wc -l)
                if [ "$done_count" -ne "$last" ]; then last=$done_count; since=$(date +%s); fi
                if [ $(( $(date +%s) - since )) -ge "$stall_seconds" ]; then
                    kill "$pid" 2>/dev/null || true
                    sleep 1
                    kill -9 "$pid" 2>/dev/null || true
                fi
            done
            wait "$pid" 2>/dev/null || true
        done
        rm -rf "$rest"
        [ "$batch_ok" -eq 1 ] || return 1
    done
    return 0
}

ok=0
if [ "$no_images" -eq 0 ]; then
    declare -A src_type src_path src_black
    sources=()

    declare -A rim_zfs rim_name
    declare -A loose_path
    for dir in default "$game_language"; do
        for kindinfo in "pictures:pic565.zfs" "patterns:pat565.zfs"; do
            folder="${kindinfo%%:*}"; zfsname="${kindinfo#*:}"
            base="$data/$dir/graphics/$folder"
            zfs="$base/$zfsname"
            if [ -f "$zfs" ]; then
                while IFS=$'\t' read -r basekey origname; do
                    [ -n "$basekey" ] || continue
                    rim_zfs["$basekey"]="$zfs"
                    rim_name["$basekey"]="$origname"
                done < <(python3 "$assets_py" zfs-list "$zfs")
            fi
            if [ -d "$base" ]; then
                while IFS= read -r -d '' f; do
                    bn="$(basename "$f")"; bn="${bn%.*}"; bn="$(echo "$bn" | tr '[:upper:]' '[:lower:]')"
                    loose_path["$bn"]="$f"
                done < <(find "$base" -maxdepth 1 -iname '*.tga' -print0)
            fi
        done
    done
    # a loose .tga overrides the picture of the package; where both exist the
    # package version is kept as <name>_rim (the game's LoadHD takes it for
    # name.rim, used for the original title screen)
    for key in "${!rim_zfs[@]}"; do
        dest="$key"
        if [ -n "${loose_path[$key]+x}" ]; then dest="${key}_rim"; fi
        sources+=("$dest"); src_type["$dest"]="rim"; src_path["$dest"]="${rim_zfs[$key]}|${rim_name[$key]}"
    done
    for key in "${!loose_path[@]}"; do
        sources+=("$key"); src_type["$key"]="tga"; src_path["$key"]="${loose_path[$key]}"
    done
    # the mouse cursors (black is their transparent color)
    for dir in default "$game_language"; do
        base="$data/$dir/graphics/cursors"
        if [ -d "$base" ]; then
            while IFS= read -r -d '' f; do
                bn="$(basename "$f")"; bn="${bn%.*}"; bn="$(echo "$bn" | tr '[:upper:]' '[:lower:]')"
                sources+=("$bn"); src_type["$bn"]="tga"; src_path["$bn"]="$f"; src_black["$bn"]=1
            done < <(find "$base" -maxdepth 1 -iname '*.tga' -print0)
        fi
    done
    say "Images found: ${#sources[@]}"

    todo=()
    export_jobs="$work/export_jobs.txt"
    : > "$export_jobs"
    for name in "${sources[@]}"; do
        if [ "$redo_images" -eq 0 ] && { grep -qxF "$name" "$skipped_list" 2>/dev/null || [ -f "$target/$name.tga" ]; }; then
            continue
        fi
        blackflag=0
        [ -n "${src_black[$name]+x}" ] && blackflag=1
        printf '%s\t%s\t%s\t%s\n' "${src_type[$name]}" "$name" "${src_path[$name]}" "$blackflag" >> "$export_jobs"
    done
    if [ -s "$export_jobs" ]; then
        while IFS=$'\t' read -r status name; do
            if [ "$status" = "OK" ]; then
                todo+=("$name")
            else
                say "  skipped: $name"
                grep -qxF "$name" "$skipped_list" 2>/dev/null || echo "$name" >> "$skipped_list"
            fi
        done < <(python3 "$assets_py" export-batch "$export_jobs" "$in_dir" "$orig_dir" 2>"$work/export.log")
    fi

    if [ "${#todo[@]}" -eq 0 ]; then
        say "Images: all upscaled already. (--force makes them again.)"
    else
        say "To upscale: ${#todo[@]} images"
        say "Upscaling with Real-ESRGAN ($model, ${scale}x) ... depending on the graphics card this takes some minutes."
        invoke_esrgan "$in_dir" "$out_dir" png || true

        # a picture that comes out as noise (exit 2, see ctp2_assets.py
        # is_noise) is left out here, for the retry below
        noisy=()
        import_jobs="$work/import_jobs.txt"
        : > "$import_jobs"
        for name in "${todo[@]}"; do
            up="$out_dir/$name.png"
            if [ ! -f "$up" ]; then say "  missing: $name"; continue; fi
            blackflag=0
            [ -n "${src_black[$name]+x}" ] && blackflag=1
            printf '%s\t%s\t%s\t%s\t%s\t%s\n' "$name" "$up" "$orig_dir/$name.png" "$scale" "$target/$name.tga" "$blackflag" >> "$import_jobs"
        done
        if [ -s "$import_jobs" ]; then
            while IFS=$'\t' read -r status name msg; do
                case "$status" in
                    OK) ok=$((ok + 1)) ;;
                    NOISE) noisy+=("$name") ;;
                    *) say "  failed: $name ($msg)" ;;
                esac
            done < <(python3 "$assets_py" import-batch "$import_jobs" 2>"$work/import.log")
        fi
        if [ "${#noisy[@]}" -gt 0 ]; then
            say "Images: ${#noisy[@]} faulty (noise), upscaling them again ..."
            retry_in="$work/bilder_nochmal_ein"
            retry_out="$work/bilder_nochmal_aus"
            mkdir -p "$retry_in" "$retry_out"
            for name in "${noisy[@]}"; do
                for suffix in "" "$mask_suffix"; do
                    f="$in_dir/$name$suffix.png"
                    [ -f "$f" ] && cp "$f" "$retry_in/"
                done
            done
            invoke_esrgan "$retry_in" "$retry_out" png || true
            # still noise: no HD version, the game shows the original picture
            # (an HD file from an earlier run goes too, it may be that noise)
            for name in "${noisy[@]}"; do
                up="$retry_out/$name.png"
                blackflag=""
                [ -n "${src_black[$name]+x}" ] && blackflag="--black"
                if [ -f "$up" ]; then
                    set +e
                    python3 "$assets_py" import "$up" "$orig_dir/$name.png" "$scale" "$target/$name.tga" $blackflag 2>"$work/import.log"
                    rc=$?
                    set -e
                fi
                if [ -f "$up" ] && [ "$rc" -eq 0 ]; then
                    ok=$((ok + 1))
                else
                    rm -f "$target/$name.tga"
                    say "  stays original: $name"
                fi
            done
        fi
        say "Images: $ok of ${#todo[@]} done."
        [ "$ok" -eq "${#todo[@]}" ] && mark_language bilder
    fi
fi

# --- the terrain of the map (base tiles, transitions, hats, rivers, roads) ------
# goes to one file in the format of the game, which reads it when the map
# is drawn in the pixels of the frame (TileSet::ScaleUp)
tile_source="$data/default/graphics/tiles/gtset565.til"
terrain_file="$target/tiles/gtset565.hd"
if [ "$no_terrain" -eq 0 ]; then
    if [ ! -f "$tile_source" ]; then
        say "Terrain: gtset565.til not found."
    elif [ -f "$terrain_file" ] && [ "$force" -eq 0 ]; then
        say "Terrain: upscaled already."
    else
        tiles_in="$work/gelaende_ein"
        tiles_out="$work/gelaende_aus"
        mkdir -p "$tiles_in" "$tiles_out" "$(dirname "$terrain_file")"
        count=$(python3 "$tiles_py" export "$tile_source" "$tiles_in")
        say "Terrain: $count parts (tiles, transitions, hills and forests, rivers, improvements)"
        # models of the realesrgan-x4 family only make 4x; their results are
        # made smaller to the scale
        terrain_factor="$scale"
        case "$terrain_model" in realesrgan-x4*) terrain_factor=4 ;; esac
        if invoke_esrgan "$tiles_in" "$tiles_out" png "$terrain_model" "$terrain_factor"; then
            if [ "$terrain_factor" -ne "$scale" ]; then
                python3 "$tiles_py" resize "$tiles_out" "$scale" "$terrain_factor"
            fi
            made=$(python3 "$tiles_py" import "$tile_source" "$tiles_out" "$scale" "$terrain_file")
            say "Terrain: $made parts done."
        else
            say "Terrain: upscaling failed."
        fi
    fi
fi

# --- the sprites of the map (units, cities, goods, effects) ---------------------
# the game exports every frame (ctp2 spriteexport:<folder>, no window); they
# go to one file with an index by the hash of each frame (spriteutils_HDFrame)
sprite_file="$target/sprites/sprites.hd"
game_exe=$(program_file ctp2) || game_exe=""
if [ "$no_sprites" -eq 0 ]; then
    if [ -f "$sprite_file" ] && [ "$force" -eq 0 ]; then
        say "Units and cities: upscaled already."
    elif [ -z "$game_exe" ]; then
        say "Units and cities: ctp2 not found."
    else
        sprite_tga="$work/sprites_tga"
        sprite_in="$work/sprites_ein"
        sprite_out="$work/sprites_aus"
        mkdir -p "$sprite_tga" "$sprite_in" "$sprite_out" "$(dirname "$sprite_file")"
        say "Units and cities: the game writes out the frames ..."
        ( cd "$(dirname "$game_exe")" && exec "./$(basename "$game_exe")" "spriteexport:$sprite_tga" )
        if [ ! -f "$sprite_tga/_export.txt" ]; then
            say "Units and cities: the export of the game failed."
        else
            count=$(python3 "$sprites_py" export "$sprite_tga" "$sprite_in")
            say "Units and cities: $count frames"
            # models of the realesrgan-x4 family only make 4x; their results are
            # made smaller to the scale
            sprite_factor="$scale"
            case "$sprite_model" in realesrgan-x4*) sprite_factor=4 ;; esac
            if invoke_esrgan "$sprite_in" "$sprite_out" png "$sprite_model" "$sprite_factor"; then
                if [ "$sprite_factor" -ne "$scale" ]; then
                    python3 "$tiles_py" resize "$sprite_out" "$scale" "$sprite_factor"
                fi
                sprite_state="$work/sprites_state.pkl"
                rm -f "$sprite_state"
                mapfile -t failed < <(python3 "$sprites_py" collect "$sprite_tga" "$sprite_out" "$scale" "$sprite_state" | tail -n +2)
                # pictures with noise once more on their own (else they stay enlarged)
                if [ "${#failed[@]}" -gt 0 ]; then
                    say "Units and cities: ${#failed[@]} pictures faulty, upscaling them again ..."
                    retry_in="$work/sprites_nochmal_ein"
                    retry_out="$work/sprites_nochmal_aus"
                    mkdir -p "$retry_in" "$retry_out"
                    for name in "${failed[@]}"; do
                        find "$sprite_in" -name "${name}.*" -exec cp {} "$retry_in/" \;
                    done
                    if invoke_esrgan "$retry_in" "$retry_out" png "$sprite_model" "$sprite_factor"; then
                        if [ "$sprite_factor" -ne "$scale" ]; then
                            python3 "$tiles_py" resize "$retry_out" "$scale" "$sprite_factor"
                        fi
                        python3 "$sprites_py" collect "$sprite_tga" "$retry_out" "$scale" "$sprite_state" > /dev/null
                    fi
                fi
                made=$(python3 "$sprites_py" write "$scale" "$sprite_state" "$sprite_file")
                say "Units and cities: $made of $count frames done (too large ones stay enlarged)."
            else
                say "Units and cities: upscaling failed."
            fi
        fi
    fi
fi

# --- the videos -------------------------------------------------------------------
video_ok=0
if [ "$no_videos" -eq 0 ] && command -v ffmpeg >/dev/null 2>&1; then
    declare -A video_path
    for dir in default "$game_language"; do
        base="$data/$dir/videos"
        if [ -d "$base" ]; then
            while IFS= read -r -d '' f; do
                bn="$(basename "$f")"; bn="${bn%.*}"; bn="$(echo "$bn" | tr '[:upper:]' '[:lower:]')"
                video_path["$bn"]="$f"
            done < <(find "$base" -maxdepth 1 -iname '*.avi' -print0)
        fi
    done
    video_dir="$target/videos"
    video_todo=()
    for name in "${!video_path[@]}"; do
        if [ "$redo_videos" -eq 1 ] || [ ! -f "$video_dir/$name.mkv" ]; then video_todo+=("$name"); fi
    done

    if [ "${#video_path[@]}" -eq 0 ]; then
        :
    elif [ "${#video_todo[@]}" -eq 0 ]; then
        say "Videos: all upscaled already."
    else
        mkdir -p "$video_dir"
        say "Videos: ${#video_todo[@]} to upscale ..."
        frames="$work/video_ein"
        up_frames="$work/video_aus"
        bitrate="$((scale * scale * 500))k"
        n=0
        for name in "${video_todo[@]}"; do
            n=$((n + 1))
            say "  ($n/${#video_todo[@]}) $name"
            source="${video_path[$name]}"
            rm -rf "$frames" "$up_frames"; mkdir -p "$frames" "$up_frames"

            # the frame rate of the original (all of them have 15); captured
            # first and grepped from a variable, not piped straight into
            # grep -m1, because grep's early exit then SIGPIPEs ffmpeg and
            # pipefail (set above) turns that into a doubled match
            rate_info=$(ffmpeg -hide_banner -i "$source" 2>&1 || true)
            rate=$(grep -m1 -oP '[\d.]+(?= fps)' <<< "$rate_info" || echo 15)

            if ! ffmpeg -hide_banner -y -i "$source" -fps_mode passthrough "$frames/%05d.png" \
                > "$work/ffmpeg-out.log" 2> "$work/ffmpeg.log"; then
                say "    skipped: video not readable"; continue
            fi
            if ! invoke_esrgan "$frames" "$up_frames" webp; then
                say "    skipped: upscaling failed"; continue
            fi

            # H.264, MPEG-4 as fallback; the sound stays. Written under a
            # temporary name, so a cancelled run leaves no half video
            out="$video_dir/$name.tmp.mkv"
            encode_from=(-framerate "$rate" -i "$up_frames/%05d.webp" -i "$source" -map 0:v -map 1:a? -c:a copy)
            if ffmpeg -hide_banner -y "${encode_from[@]}" -c:v libx264 -b:v "$bitrate" -pix_fmt yuv420p "$out" \
                > "$work/ffmpeg-out.log" 2> "$work/ffmpeg.log" \
                || ffmpeg -hide_banner -y "${encode_from[@]}" -c:v mpeg4 -q:v 2 "$out" \
                    > "$work/ffmpeg-out.log" 2> "$work/ffmpeg.log"; then
                mv -f "$out" "$video_dir/$name.mkv"
                video_ok=$((video_ok + 1))
            else
                rm -f "$out"
                say "    failed (see ffmpeg)"
            fi
        done
        say "Videos: $video_ok of ${#video_todo[@]} done."
        [ "$video_ok" -eq "${#video_todo[@]}" ] && mark_language videos
    fi
elif [ "$no_videos" -eq 0 ]; then
    say "Videos: ffmpeg not found on the PATH, the videos stay original."
fi

say ""
say "Done. HD files in $target."
say "The HD files are for the chosen scaling. To undo: delete the folder redux_hires."
