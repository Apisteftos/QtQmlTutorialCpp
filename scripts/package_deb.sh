#!/usr/bin/env bash
# Builds the Debian package of the dashboard (lesson 22) and checks it in a
# clean folder. Needs a Qt 6.8.3 installation, dpkg-deb and xvfb-run:
#
#   CMAKE_PREFIX_PATH=/path/to/Qt/6.8.3/gcc_64 scripts/package_deb.sh
#
# The package is written to build/package. It is never added to git.
set -euo pipefail

root=$(cd "$(dirname "$0")/.." && pwd)
build=${BUILD_DIR:-$root/build/package}

if [[ -z "${CMAKE_PREFIX_PATH:-}" ]]; then
    echo "Set CMAKE_PREFIX_PATH to your Qt 6.8.3 installation." >&2
    exit 1
fi
for tool in dpkg-deb xvfb-run cpack; do
    command -v "$tool" >/dev/null || { echo "The tool $tool is missing." >&2; exit 1; }
done

step() { echo; echo "=== $* ==="; }

step "Build the dashboard (release)"
rm -rf "$build"
cmake -S "$root" -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$CMAKE_PREFIX_PATH"
cmake --build "$build" --target lesson_22_dashboard

step "Create the package"
(cd "$build" && cpack -G DEB)
package=$(ls "$build"/*.deb)
echo "$package"
dpkg-deb --info "$package"

step "Check the contents"
clean=$(mktemp -d)
trap 'rm -rf "$clean"' EXIT
dpkg-deb -x "$package" "$clean"
app=$clean/opt/qtqml-tutorial-dashboard
for file in bin/lesson_22_dashboard bin/qt.conf share/doc/qtqml-tutorial-dashboard/LICENSE.MIT \
            share/doc/qtqml-tutorial-dashboard/LICENSE.LGPL-3 share/doc/qtqml-tutorial-dashboard/LICENSE.GPL-3 \
            share/doc/qtqml-tutorial-dashboard/THIRD_PARTY_NOTICES.txt share/doc/qtqml-tutorial-dashboard/copyright; do
    [[ -e "$app/$file" ]] || { echo "Missing in the package: $file" >&2; exit 1; }
done
notices=$app/share/doc/qtqml-tutorial-dashboard/THIRD_PARTY_NOTICES.txt
for word in "HarfBuzz" "libpng" "PCRE2" "libjpeg-turbo" "libwebp" "ICU 4C version 73.2" "release-73-2"; do
    grep -q "$word" "$notices" || { echo "THIRD_PARTY_NOTICES.txt does not mention: $word" >&2; exit 1; }
done
if grep -rIl "$CMAKE_PREFIX_PATH" "$app/bin" "$app/qml" 2>/dev/null | grep -q .; then
    echo "The package contains the path of the Qt installation" >&2
    exit 1
fi

step "Check that the program uses the Qt of the package"
outside=$(env -i ldd "$app/bin/lesson_22_dashboard" | grep -E "libQt6|libicu" | grep -vc "$clean" || true)
if [[ "$outside" != "0" ]]; then
    echo "Some Qt libraries are not taken from the package" >&2
    exit 1
fi

step "Start it with an empty environment under Xvfb"
log=$(mktemp)
if ! env -i HOME="$clean" PATH=/usr/bin:/bin xvfb-run -a env TUTORIAL_QUIT_AFTER_MS=1500 TUTORIAL_DATA_DIR=:temporary: \
        "$app/bin/lesson_22_dashboard" >"$log" 2>&1; then
    cat "$log" >&2
    echo "The packaged program did not start or did not end cleanly" >&2
    exit 1
fi
if grep -qE "[Ww]arning|[Ee]rror|[Cc]annot|[Uu]nable|[Ff]ailed|module .* is not installed" "$log"; then
    cat "$log" >&2
    echo "The packaged program printed problems" >&2
    exit 1
fi
rm -f "$log"
echo
echo "Package: $package"
echo "OK"
