#!/bin/sh
# PERIGEE EliteBook testing + screenshot harness.
# One command from repo root:
#   ./scripts/elitebook_harness.sh [--no-upload] [--quick] [--upload-full]
# Default upload is lean (1366x768 screenshots only, palette-quantized
# PNGs, ~3-4 MB) after a 13 MB push died with HTTP 408 on the EliteBook;
# 1024x600 shots stay in the local bundle unless --upload-full.
# Collects system info, build log, test results and screenshots of every
# client view into harness-results/<timestamp>-<hostname>/, bundles a
# .tar.gz, and (unless --no-upload) uploads ONLY those results to a new
# git branch playtest/<timestamp>-<hostname> on origin. Your save/config
# are never read, written, or uploaded: screenshots run in a temp sandbox.
set -u
cd "$(dirname "$0")/.." || exit 1
ROOT=$(pwd)
UPLOAD=1; QUICK=0; UPLOAD_FULL=0
for a in "$@"; do case "$a" in
  --no-upload) UPLOAD=0 ;;
  --quick) QUICK=1 ;;
  --upload-full) UPLOAD_FULL=1 ;;
  -h|--help) echo "Usage: $0 [--no-upload] [--quick] [--upload-full]"; exit 0 ;;
  *) echo "unknown option: $a (try --help)"; exit 2 ;;
esac; done

TS=$(date +%Y%m%d-%H%M%S)
HOST=$(hostname 2>/dev/null | tr -cd 'A-Za-z0-9._-' ); [ -n "$HOST" ] || HOST=unknown
RUN="$TS-$HOST"
OUT="harness-results/$RUN"
mkdir -p "$OUT/screenshots" "$OUT/logs" || exit 1
RESULTS="$OUT/results.tsv"; : > "$RESULTS"
SANDBOX=$(mktemp -d "${TMPDIR:-/tmp}/perigee-harness.XXXXXX") || exit 1
trap 'rm -rf "$SANDBOX"' EXIT INT TERM

say() { printf '%s\n' "$*"; }
# run_step NAME LOGFILE COMMAND...  (records exit code + seconds)
run_step() {
  _name=$1; _log=$2; shift 2
  _t0=$(date +%s)
  say "== $_name"
  if "$@" > "$_log" 2>&1; then _rc=0; else _rc=$?; fi
  _dur=$(( $(date +%s) - _t0 ))
  printf '%s\t%s\t%s\n' "$_name" "$_rc" "$_dur" >> "$RESULTS"
  if [ "$_rc" -eq 0 ]; then say "   PASS (${_dur}s)"; else say "   FAIL rc=$_rc (${_dur}s) - see $_log"; fi
  return 0
}
save_fingerprint() {
  for f in perigee_save.db perigee.cfg; do
    if [ -f "$f" ]; then
      if command -v sha256sum >/dev/null 2>&1; then sha256sum "$f"; else cksum "$f"; fi
    else echo "absent $f"; fi
  done
}
save_fingerprint > "$OUT/logs/save-before.txt"

# ---------- system info ----------
{
  echo "harness run: $RUN  quick=$QUICK upload=$UPLOAD"
  echo "date: $(date -Is 2>/dev/null || date)"
  echo "hostname: $HOST"; echo "user: $(id -un 2>/dev/null)"
  echo "--- uname"; uname -a 2>/dev/null
  echo "--- hostnamectl"; hostnamectl 2>/dev/null || echo "(hostnamectl unavailable)"
  echo "--- os-release"; cat /etc/os-release 2>/dev/null
  echo "--- cpu"; grep -m1 "model name" /proc/cpuinfo 2>/dev/null; echo "cores: $(nproc 2>/dev/null)"
  echo "--- memory"; free -h 2>/dev/null || grep MemTotal /proc/meminfo
  echo "--- gpu (lspci)"; lspci 2>/dev/null | grep -iE 'vga|3d|display' || echo "(lspci unavailable)"
  echo "--- glxinfo renderer"
  if command -v glxinfo >/dev/null 2>&1; then
    glxinfo 2>/dev/null | grep -iE 'OpenGL (vendor|renderer|version)|direct rendering' || echo "(glxinfo failed - no display?)"
  else echo "(glxinfo not installed; sudo apt install mesa-utils for renderer info)"; fi
  echo "--- display"; echo "DISPLAY=${DISPLAY:-<unset>} session=${XDG_SESSION_TYPE:-?}"
  if command -v xrandr >/dev/null 2>&1 && [ -n "${DISPLAY:-}" ]; then xrandr 2>/dev/null | grep '\*'; fi
  echo "--- tools"; g++ --version 2>/dev/null | head -1; cmake --version 2>/dev/null | head -1
  python3 --version 2>&1; git --version 2>/dev/null
  echo "--- git"; git rev-parse HEAD 2>/dev/null; git branch --show-current 2>/dev/null
  git status --short 2>/dev/null | head -20
  echo "--- disk"; df -h . 2>/dev/null | tail -1
} > "$OUT/system-info.txt" 2>&1
say "== system info collected ($OUT/system-info.txt)"

# ---------- build ----------
JOBS=$(nproc 2>/dev/null || echo 2); [ "$JOBS" -gt 4 ] && JOBS=4
run_step build-configure "$OUT/logs/build-configure.log" \
  cmake -S . -B harness-build -DCMAKE_BUILD_TYPE=Release
run_step build "$OUT/logs/build.log" cmake --build harness-build -j"$JOBS"
WARNINGS=$(grep -ci 'warning:' "$OUT/logs/build.log" 2>/dev/null || true); WARNINGS=${WARNINGS:-0}
say "   compiler warnings: $WARNINGS"

# ---------- tests ----------
if [ -x harness-build/flight_test ]; then
  run_step flight_test "$OUT/logs/flight_test.log" ./harness-build/flight_test
  if [ -z "${DISPLAY:-}" ] && command -v xvfb-run >/dev/null 2>&1; then
    run_step client-smoke "$OUT/logs/client-smoke.log" xvfb-run -a -s "-screen 0 1400x900x24" ./harness-build/perigee --smoke --no-audio
  else
    run_step client-smoke "$OUT/logs/client-smoke.log" ./harness-build/perigee --smoke --no-audio
  fi
else
  say "== build failed; skipping tests and screenshots (see $OUT/logs/build.log)"
fi

# ---------- screenshots ----------
# Every --screenshot-view the client supports (src/client/main.cpp).
ALL_VIEWS="cockpit hud station mailslot pad external docked help settings galaxymap supercruise combat systemmap title"
KEY_VIEWS="cockpit mailslot external help"
if [ "$QUICK" -eq 1 ]; then VIEWS=$KEY_VIEWS; SIZES="1366 768"; else VIEWS=$ALL_VIEWS; SIZES="1366 768
1024 600"; fi

# Display handling: real display on the EliteBook; xvfb headless here.
XVFB=""
if [ -z "${DISPLAY:-}" ]; then
  if command -v xvfb-run >/dev/null 2>&1; then
    XVFB="xvfb-run -a -s -screen\ 0\ 1400x900x24"
    say "== no DISPLAY: using xvfb-run (software rendering; FPS not representative)"
  else
    say "== no DISPLAY and no xvfb-run: screenshots will likely fail; install xvfb or run from desktop"
  fi
fi
CLIENT="$ROOT/harness-build/perigee"
SHOT_OK=0; SHOT_FAIL=0
if [ -x "$CLIENT" ]; then
  say "== screenshots (sandbox cwd: your save/config untouched)"
  echo "$SIZES" | while IFS= read -r size; do
    set -- $size; W=$1; H=$2
    for view in $VIEWS; do
      ppm="$ROOT/$OUT/screenshots/${view}-${W}x${H}.ppm"
      log="$ROOT/$OUT/logs/shot-${view}-${W}x${H}.log"
      t0=$(date +%s)
      # Run inside the empty sandbox so no save/config can be touched.
      if [ -n "$XVFB" ]; then
        ( cd "$SANDBOX" && LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -a -s "-screen 0 1400x900x24" \
            "$CLIENT" --width "$W" --height "$H" --screenshot "$ppm" \
            --screenshot-view "$view" ) > "$log" 2>&1
      else
        ( cd "$SANDBOX" && "$CLIENT" --width "$W" --height "$H" \
            --screenshot "$ppm" --screenshot-view "$view" ) > "$log" 2>&1
      fi
      rc=$?; dur=$(( $(date +%s) - t0 ))
      if [ "$rc" -eq 0 ] && [ -s "$ppm" ]; then st=PASS; else st=FAIL; fi
      printf 'shot:%s-%sx%s\t%s\t%s\n' "$view" "$W" "$H" "$rc" "$dur" >> "$RESULTS"
      echo "$st $view ${W}x${H} rc=$rc ${dur}s"
    done
  done > "$OUT/logs/screenshots.log" 2>&1
  SHOT_OK=$(grep -c '^PASS' "$OUT/logs/screenshots.log" || true)
  SHOT_FAIL=$(grep -c '^FAIL' "$OUT/logs/screenshots.log" || true)
  say "   screenshots: $SHOT_OK ok, $SHOT_FAIL failed"

  # PPM -> PNG via python3 PIL if available; else keep PPM + note.
  if python3 -c 'import PIL' 2>/dev/null; then
    python3 - "$OUT/screenshots" <<'PY' > "$OUT/logs/png-convert.log" 2>&1
import glob, os, sys
from PIL import Image
d = sys.argv[1]; n = 0
total = 0
for ppm in sorted(glob.glob(os.path.join(d, "*.ppm"))):
    # Palette-quantize: cel-shaded UI survives 256 colors easily and the
    # upload shrinks ~55% (measured 7.6 MB -> 3.4 MB for 50 shots).
    im = Image.open(ppm).convert("RGB").quantize(colors=256, method=Image.MEDIANCUT)
    out = ppm[:-4] + ".png"; im.save(out, optimize=True); os.remove(ppm); n += 1
    total += os.path.getsize(out)
print(f"converted {n} PPM -> quantized PNG, {total} bytes total")
PY
    say "   converted screenshots to PNG"
  else
    echo "PIL not available; screenshots kept as PPM (pip install pillow, or Beacon converts)" \
      > "$OUT/logs/png-convert.log"
    say "   PIL unavailable: keeping PPM screenshots"
  fi
fi

# ---------- save untouched check ----------
save_fingerprint > "$OUT/logs/save-after.txt"
if cmp -s "$OUT/logs/save-before.txt" "$OUT/logs/save-after.txt"; then
  SAVE_OK="PASS (save/config fingerprints identical before/after)"
else
  SAVE_OK="FAIL (save/config changed during harness run - investigate)"
fi
say "== save safety: $SAVE_OK"

# ---------- summary ----------
python3 - "$OUT" "$RUN" "$WARNINGS" "$SAVE_OK" <<'PY'
import json, os, sys
out, run, warnings, save_ok = sys.argv[1:5]
steps = []
with open(os.path.join(out, "results.tsv")) as f:
    for line in f:
        name, rc, dur = line.rstrip("\n").split("\t")
        steps.append({"name": name, "exit_code": int(rc), "seconds": int(dur),
                      "pass": int(rc) == 0})
shots = [s for s in steps if s["name"].startswith("shot:")]
core = [s for s in steps if not s["name"].startswith("shot:")]
files = []
for dp, _, fns in os.walk(out):
    for fn in sorted(fns):
        p = os.path.join(dp, fn)
        files.append({"path": os.path.relpath(p, out), "bytes": os.path.getsize(p)})
summary = {"run": run, "compiler_warnings": int(warnings), "save_safety": save_ok,
           "core_steps": core, "screenshots_ok": sum(s["pass"] for s in shots),
           "screenshots_failed": sum(not s["pass"] for s in shots),
           "screenshot_steps": shots, "files": files,
           "overall_pass": all(s["pass"] for s in steps) and save_ok.startswith("PASS")}
with open(os.path.join(out, "summary.json"), "w") as f:
    json.dump(summary, f, indent=1)
lines = [f"PERIGEE harness run {run}",
         f"OVERALL: {'PASS' if summary['overall_pass'] else 'FAIL'}",
         f"compiler warnings: {warnings}", f"save safety: {save_ok}", ""]
for s in core:
    lines.append(f"{'PASS' if s['pass'] else 'FAIL'} {s['name']} rc={s['exit_code']} {s['seconds']}s")
lines.append(f"screenshots: {summary['screenshots_ok']} ok, {summary['screenshots_failed']} failed")
for s in shots:
    if not s["pass"]:
        lines.append(f"FAIL {s['name']} rc={s['exit_code']}")
lines += ["", "files:"]
lines += [f"  {f['bytes']:>9}  {f['path']}" for f in files]
with open(os.path.join(out, "summary.txt"), "w") as f:
    f.write("\n".join(lines) + "\n")
print("\n".join(lines[:6]))
PY

# ---------- upload (bundle is packed AFTER, so upload.log is inside) ----------
BUNDLE="harness-results-$RUN.tar.gz"
pack_bundle() {
  tar -czf "$BUNDLE" "$OUT" 2>/dev/null && say "== bundle: $BUNDLE ($(wc -c < "$BUNDLE") bytes)"
}
if [ "$UPLOAD" -eq 0 ]; then
  say "== --no-upload: results stay local in $OUT"
  pack_bundle
  say "Done. Tell Beacon: harness ran locally, bundle $BUNDLE"
  exit 0
fi
BRANCH="playtest/$RUN"
say "== uploading results to branch $BRANCH (only $OUT; never your save/config)"
BAD=$(find "$OUT" -type f | grep -Ei '\.(db|cfg|pem|key)$|secret|token|perigee_save' || true)
if [ -n "$BAD" ]; then
  say "ABORT upload: forbidden files in results:"; say "$BAD"; pack_bundle; exit 1
fi
if grep -rIlE 'ghp_[A-Za-z0-9]{20,}|github_pat_|-----BEGIN [A-Z ]*PRIVATE KEY-----' "$OUT" >/dev/null 2>&1; then
  say "ABORT upload: possible secret found in results; bundle kept local."; pack_bundle; exit 1
fi
WT="$SANDBOX/worktree"
git worktree add --detach "$WT" HEAD > "$OUT/logs/upload.log" 2>&1 || {
  say "Upload failed (worktree)."; pack_bundle
  say "Retry later: ./scripts/elitebook_harness.sh   (or send Beacon the bundle)"; exit 1; }
mkdir -p "$WT/harness-results"
cp -R "$OUT" "$WT/harness-results/"
if [ "$UPLOAD_FULL" -eq 0 ]; then
  # Lean upload: 1024x600 shots stay in the local bundle only.
  rm -f "$WT/harness-results/$RUN/screenshots/"*-1024x600.png \
        "$WT/harness-results/$RUN/screenshots/"*-1024x600.ppm
  echo "lean upload: 1024x600 screenshots omitted (in local bundle; --upload-full to include)" \
    >> "$OUT/logs/upload.log"
fi
UPLOAD_BYTES=$(du -sb "$WT/harness-results/$RUN" 2>/dev/null | cut -f1)
say "   upload payload: ${UPLOAD_BYTES:-?} bytes"
(
  cd "$WT" || exit 1
  git checkout -b "$BRANCH" >> "$ROOT/$OUT/logs/upload.log" 2>&1
  git config user.name >/dev/null 2>&1 || git config user.name "PERIGEE Harness"
  git config user.email >/dev/null 2>&1 || git config user.email "harness@localhost"
  git add -f "harness-results/$RUN" >> "$ROOT/$OUT/logs/upload.log" 2>&1
  git commit -m "Playtest harness results $RUN" >> "$ROOT/$OUT/logs/upload.log" 2>&1 || exit 1
  # Robust push: big postBuffer + low-speed abort, 3 attempts w/ backoff.
  # (2026-12-22 EliteBook push of 13 MB died: HTTP 408, remote hung up.)
  attempt=1
  while [ "$attempt" -le 3 ]; do
    echo "push attempt $attempt/3" >> "$ROOT/$OUT/logs/upload.log"
    if git -c http.postBuffer=524288000 -c http.lowSpeedLimit=1000 \
         -c http.lowSpeedTime=120 push origin "$BRANCH" \
         >> "$ROOT/$OUT/logs/upload.log" 2>&1; then
      exit 0
    fi
    [ "$attempt" -lt 3 ] && sleep $((attempt * 10))
    attempt=$((attempt + 1))
  done
  exit 1
)
PUSH_RC=$?
git worktree remove --force "$WT" >> "$OUT/logs/upload.log" 2>&1
if [ "$PUSH_RC" -eq 0 ]; then
  git branch -D "$BRANCH" >> "$OUT/logs/upload.log" 2>&1
  say "== uploaded: branch $BRANCH on origin"
  pack_bundle
  say "Tell Beacon: harness uploaded $BRANCH"
else
  # Keep the local branch so the retry command actually works.
  say "Upload FAILED after 3 attempts (see $OUT/logs/upload.log)."
  pack_bundle
  say "Retry: git -c http.postBuffer=524288000 push origin $BRANCH"
  say "Or send Beacon the bundle file $BUNDLE"
  exit 1
fi
