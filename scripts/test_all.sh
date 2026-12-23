#!/usr/bin/env bash
# Clean configure, build, all tests, qmllint, md source check and an app start
# under Xvfb. Needs a Qt 6.8.3 installation:
#
#   CMAKE_PREFIX_PATH=/path/to/Qt/6.8.3/gcc_64 scripts/test_all.sh
#
# Optional: BUILD_DIR (default build/test_all), TUTORIAL_SANITIZER (none, address, thread).
set -euo pipefail

root=$(cd "$(dirname "$0")/.." && pwd)
build=${BUILD_DIR:-$root/build/test_all}
sanitizer=${TUTORIAL_SANITIZER:-none}

if [[ -z "${CMAKE_PREFIX_PATH:-}" ]]; then
    echo "Set CMAKE_PREFIX_PATH to your Qt 6.8.3 installation." >&2
    exit 1
fi

step() { echo; echo "=== $* ==="; }

step "Configure (clean)"
rm -rf "$build"
cmake -S "$root" -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Debug \
    -DTUTORIAL_WERROR=ON -DTUTORIAL_SANITIZER="$sanitizer" \
    -DCMAKE_PREFIX_PATH="$CMAKE_PREFIX_PATH"

step "Build"
cmake --build "$build"

step "Tests"
export QT_QPA_PLATFORM=offscreen
export QT_QUICK_BACKEND=software
ctest --test-dir "$build" --output-on-failure

step "qmllint"
lint_log=$(mktemp)
cmake --build "$build" --target all_qmllint 2>&1 | tee "$lint_log"
if grep -qiE "warning|error" "$lint_log"; then
    echo "qmllint reported problems" >&2
    exit 1
fi
rm -f "$lint_log"

step "Source in md files"
"$root/scripts/check_md_sources.sh"

step "Start every app under Xvfb"
unset QT_QPA_PLATFORM
# Apps that save data must not write to the real data folder of the user.
export TUTORIAL_DATA_DIR=:temporary:
if command -v xvfb-run > /dev/null; then
    for app in "$build"/bin/lesson_*; do
        log=$(mktemp)
        if ! TUTORIAL_QUIT_AFTER_MS=800 QT_QUICK_BACKEND=software \
                xvfb-run -a "$app" > "$log" 2>&1; then
            echo "FAIL $(basename "$app") did not close cleanly" >&2
            cat "$log" >&2
            exit 1
        fi
        # QML problems fail the run. Other messages from the Qt platform plugin
        # (for example about the device pixel ratio under Xvfb) are only shown.
        if grep -qE '\.qml|qml:|TypeError|ReferenceError|Unable to assign|is not a type|module .* is not installed|could not be loaded' "$log"; then
            echo "FAIL $(basename "$app") reported QML problems:" >&2
            cat "$log" >&2
            exit 1
        fi
        if [[ -s "$log" ]]; then
            echo "note $(basename "$app") printed: $(head -c 200 "$log")"
        fi
        echo "ok   $(basename "$app")"
        rm -f "$log"
    done
else
    echo "SKIPPED: xvfb-run is not installed (sudo apt install xvfb)"
fi

echo
echo "All steps passed."
