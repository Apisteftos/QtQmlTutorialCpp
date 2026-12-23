#!/usr/bin/env bash
# Makes one PNG per lesson in docs/screenshots from the running app under Xvfb.
# Each app saves its own window, so no desktop is captured.
#
#   CMAKE_PREFIX_PATH=/path/to/Qt/6.8.3/gcc_64 scripts/take_screenshots.sh
#
# Optional: BUILD_DIR (default build/screenshots)
set -euo pipefail

root=$(cd "$(dirname "$0")/.." && pwd)
build=${BUILD_DIR:-$root/build/screenshots}
out="$root/docs/screenshots"

missing=()
command -v xvfb-run > /dev/null || missing+=(xvfb)
command -v convert > /dev/null || command -v magick > /dev/null || missing+=(imagemagick)
if [[ ${#missing[@]} -gt 0 ]]; then
    echo "Missing tools. Install them with:" >&2
    echo "  sudo apt install ${missing[*]}" >&2
    exit 1
fi
if [[ -z "${CMAKE_PREFIX_PATH:-}" ]]; then
    echo "Set CMAKE_PREFIX_PATH to your Qt 6.8.3 installation." >&2
    exit 1
fi

cmake -S "$root" -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_PREFIX_PATH="$CMAKE_PREFIX_PATH" > /dev/null
cmake --build "$build" > /dev/null

mkdir -p "$out"
export TUTORIAL_DATA_DIR=:temporary:
# A note of Qt about the virtual display is not part of the lessons. It would show up in the log of lesson 15.
export QT_LOGGING_RULES="default.warning=false"
# The software renderer of Qt Quick does not draw custom scene graph geometry
# (the chart of lesson 19, the sparklines of lesson 22) and not shapes. These
# lessons use the normal renderer, which runs on the software OpenGL of Mesa under Xvfb.
needs_opengl=" 06_custom_drawing 19_realtime_chart 22_dashboard "
for app in "$build"/bin/lesson_*; do
    name=$(basename "$app")
    name=${name#lesson_}
    raw=$(mktemp --suffix=.png)
    backend=software
    if [[ "$needs_opengl" == *" $name "* ]]; then
        backend=
    fi
    theme=Light
    if [[ "$name" == "23_themes" ]]; then
        theme=Dracula
    fi
    TUTORIAL_THEME="$theme" TUTORIAL_SCREENSHOT="$raw" QT_QUICK_BACKEND="$backend" \
        xvfb-run -a -s "-screen 0 1280x800x24" "$app"
    # Remove all metadata from the image.
    if command -v magick > /dev/null; then
        magick "$raw" -strip "$out/$name.png"
    else
        convert "$raw" -strip "$out/$name.png"
    fi
    rm -f "$raw"
    echo "wrote docs/screenshots/$name.png"
done

# Lesson 23: one picture with every theme.
if [[ -x "$build/bin/lesson_23_themes" ]] && command -v magick > /dev/null; then
    theme_dir=$(mktemp -d)
    montage_args=()
    index=0
    for theme in "Light" "Dark" "Violet" "Green" "Dracula" "Nord" "Solarized Light" "Solarized Dark" \
                 "Monokai" "Ocean" "Sunset" "Rose" "Amber" "Mint" "High contrast"; do
        file="$theme_dir/$index.png"
        index=$((index + 1))
        TUTORIAL_THEME="$theme" TUTORIAL_SCREENSHOT="$file" QT_QUICK_BACKEND=software \
            xvfb-run -a -s "-screen 0 1280x800x24" "$build/bin/lesson_23_themes"
        montage_args+=(-label "$theme" "$file")
    done
    magick montage -background '#f6f8fa' -fill '#24292f' -pointsize 15 -tile 4x \
        -geometry 330x250+10+10 "${montage_args[@]}" -depth 8 -strip "$out/themes_gallery.png"
    rm -rf "$theme_dir"
    echo "wrote docs/screenshots/themes_gallery.png"
fi

# One picture with all lessons for the README.
if command -v magick > /dev/null; then
    (cd "$out" && magick montage -background '#f6f8fa' -fill '#24292f' -pointsize 15 -tile 4x \
        -geometry 330x250+10+10 -label '%t' [0-9][0-9]_*.png -depth 8 -strip overview.png)
    echo "wrote docs/screenshots/overview.png"
fi
