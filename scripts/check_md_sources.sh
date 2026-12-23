#!/usr/bin/env bash
# Checks that the source code in every lessons/*/*_example.md matches the files.
#
#   scripts/check_md_sources.sh            check, exit 1 on any difference
#   scripts/check_md_sources.sh --update   rewrite the code blocks from the files
#
# A source block is a heading of the form  #### `path/relative/to/the/md/file`
# followed by a fenced code block. Every file next to the md file, or in a folder
# below it, must have such a block. A folder that has an *_example.md file of its
# own is covered by that file instead (lesson 18 has one for each problem).
set -euo pipefail

root=$(cd "$(dirname "$0")/.." && pwd)
update=false
[[ "${1:-}" == "--update" ]] && update=true

status=0

while IFS= read -r md; do
    lesson_dir=$(dirname "$md")
    lesson=${lesson_dir#"$root"/lessons/}
    expected=$(mktemp)

    if ! awk -v dir="$lesson_dir" '
        function emit_file(path,    full, line) {
            full = dir "/" path
            if (system("test -f \"" full "\"") != 0) {
                print "missing file: " path > "/dev/stderr"; failed = 1
                return
            }
            while ((getline line < full) > 0) { print line }
            close(full)
        }
        state == 0 && match($0, /^#### `[^`]+`$/) {
            path = substr($0, 7, length($0) - 7)
            print; state = 1; next
        }
        state == 1 && $0 == "" { print; next }
        state == 1 && /^```/ { print; emit_file(path); state = 2; next }
        state == 2 { if ($0 == "```") { print; state = 0 } ; next }
        { print }
        END { exit failed }
    ' "$md" > "$expected"; then
        echo "FAIL $lesson: a file named in the md file does not exist"
        status=1
    fi

    if $update; then
        cp "$expected" "$md"
        echo "updated $lesson"
    elif ! diff -u "$md" "$expected" > /dev/null; then
        echo "FAIL $lesson: the source in $(basename "$md") differs from the files"
        diff -u "$md" "$expected" | head -20 || true
        status=1
    fi
    rm -f "$expected"

    # Every source file must be shown in the md file. Folders with their own md file are skipped.
    prune=()
    while IFS= read -r other; do
        [[ "$other" == "$md" ]] || prune+=(-path "$(dirname "$other")" -prune -o)
    done < <(find "$lesson_dir" -name '*_example.md' | sort)
    while IFS= read -r file; do
        file=${file#"$lesson_dir"/}
        if ! grep -qxF "#### \`$file\`" "$md"; then
            echo "FAIL $lesson: $file is not shown in $(basename "$md")"
            status=1
        fi
    done < <(find "$lesson_dir" "${prune[@]}" -type f ! -name '*.md' -print | sort)
done < <(find "$root/lessons" -name '*_example.md' | sort)

if [[ $status -eq 0 ]]; then
    echo "md source check passed"
fi
exit $status
