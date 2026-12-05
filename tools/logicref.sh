#!/bin/bash
# Frame-by-frame logic reference: one input timeline (tools/replay.py play.json) drives smg-native (the original
# logic, its oracle) and the port; both log Mario a frame from their "Mario free" (g 0); logicdiff.py compares.
# Git Bash, one PCSX2 at a time (both sides take D:/smg-ps2-wt/pcsx2.lock and wait for no pcsx2-qt running).
#
#   tools/logicref.sh ps2    <name> <Galaxy/n>  <play.json> [seconds, 150]  build replay + MLOG, run, -> ps2.log
#   tools/logicref.sh native <name> <Stage:n>   <play.json>                  warp run of the ref ELF -> native.log
#   tools/logicref.sh diff   <name> [logicdiff.py options]
# PXF='-D...': more defines for the port's build; NEXTRA='NAME=V': one more variable for smg-native. Mario put at g with a
# player mode on both: NEXTRA=SMG_ORACLE_PUT=g:x,y,z:mode with PXF='-DMLOG_PUT_G=g -DMLOG_PUT_POS=x,y,z -DMLOG_PUT_MODE=mode'.
#
# Results: out/logicref/<name>/. The port's ELF reads packs from D:/smg-ps2/out (its host folder) and its pad from
# host:wt-lr-<name>.bin there (per name, so worktrees can run side by side). The native ELF: ~/smg-native/build-ref-ee (branch struct-ref of smg-native, its
# port/lean/oracle_mario.cpp, SMG_ORACLE_MARIO); NELF=<WSL path> for another.
S=$(cd "$(dirname "$0")/.." && pwd)
MODE=$1 NAME=$2
OUT=$S/out/logicref/$NAME
mkdir -p "$OUT"
NW=/c/Users/danie/AppData/Local/smg-native
lock() {
    while ! mkdir /d/smg-ps2-wt/pcsx2.lock 2>/dev/null; do sleep 10; done
    while tasklist //FI "IMAGENAME eq pcsx2-qt.exe" | grep -qi pcsx2-qt; do sleep 10; done
}
unlock() { rmdir /d/smg-ps2-wt/pcsx2.lock 2>/dev/null; }

case $MODE in
ps2)
    GAL=$3 PLAY=$4 SECS=${5:-150}
    python "$S/tools/replay.py" bin "$PLAY" /d/smg-ps2/out/wt-lr-$NAME.bin || exit 1
    LAST=$(python -c "import json,sys; print(max(e['g'] for e in json.load(open(sys.argv[1]))))" "$PLAY")
    WS=/mnt/${S:1:1}${S:2}
    MSYS_NO_PATHCONV=1 wsl.exe -e bash -c "cd $WS && XF='-DMLOG -DREPLAY_NAME=wt-lr-$NAME ${PXF:-}' bash engine/build.sh replay /mnt/d/smg-ps2/out/slice/hd2.bin $GAL > /tmp/logicref-build-$NAME.log 2>&1; tail -2 /tmp/logicref-build-$NAME.log"
    cp "$S/out/slice-packs-replay.elf" /d/smg-ps2/out/wt-lr-$NAME-replay.elf || exit 1
    lock
    LOG=$(cygpath -u "$USERPROFILE")/Documents/PCSX2/logs/emulog.txt
    rm -f "$LOG"
    (cd /d/smg-ps2/out && powershell.exe -NoProfile -File "$(cygpath -w "$S/tools/run_quiet.ps1")" -Elf "D:\smg-ps2\out\wt-lr-$NAME-replay.elf" -Wait 8) > /dev/null
    t=0
    while [ $t -lt "$SECS" ] && ! grep -a -q "\] m $LAST " "$LOG" 2>/dev/null; do sleep 5; t=$((t + 5)); done
    powershell.exe -NoProfile -Command "Get-Process pcsx2-qt -ErrorAction SilentlyContinue | Stop-Process -Force"
    unlock
    cp "$LOG" "$OUT/emulog.txt"
    sed -n "s/^\[[ 0-9.]*\] \(m [0-9]\)/\1/p" "$OUT/emulog.txt" > "$OUT/ps2.log"  # (emulog lines carry a time stamp)
    echo "ps2: $(wc -l < "$OUT/ps2.log") frames after $t s; TLB misses: $(grep -a -c 'TLB Miss' "$OUT/emulog.txt")"
    ;;
native)
    STAGE=$3 PLAY=$4
    python "$S/tools/replay.py" native "$PLAY" "$NW/scratch/logicref-$NAME.txt" || exit 1
    FR=$(python -c "import json,sys; print(max(e['g'] for e in json.load(open(sys.argv[1]))))" "$PLAY")
    EXTRA=$(printf 'SMG_WAVE_CACHE=2048\nSMG_HEAP_AramBlock=0\nSMG_ORACLE_BOOT_LIMIT=1800\nSMG_PAD_SCRIPT=0:;2:L3;4:\nSMG_ORACLE_MARIO=host:mario.log')
    [ -n "${NEXTRA:-}" ] && EXTRA="$EXTRA"$'\n'"$NEXTRA"
    lock
    rm -f "$NW/ee-root-int-stg/mario.log"
    (cd $NW && SLOT=stg ELF=${NELF:-/root/smg-native/build-ref-ee/smg-ee-int.elf} STAGE=$STAGE FRAMES=$FR \
        INPUT=/mnt/c/Users/danie/AppData/Local/smg-native/scratch/logicref-$NAME.txt EXTRA_ENV="$EXTRA" \
        bash tools/ee-int.sh logicref-$NAME ${TMO:-900} > "$OUT/native-run.txt" 2>&1)
    unlock
    cp "$NW/ee-root-int-stg/mario.log" "$OUT/native.log"
    cp "$NW/out/ee-integ/logicref-$NAME/run.log" "$OUT/native-run.log" 2>/dev/null
    grep "^log lines\|timeout\|ended by itself\|^stopped" "$OUT/native-run.txt" | cut -c1-120
    echo "native: $(wc -l < "$OUT/native.log") frames"
    ;;
diff)
    shift 2
    python "$S/tools/logicdiff.py" "$OUT/native.log" "$OUT/ps2.log" "$@" | tee "$OUT/diff.txt"
    ;;
*)
    sed -n 2,13p "$0"
    exit 1
    ;;
esac
