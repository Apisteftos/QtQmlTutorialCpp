#!/usr/bin/env bash
# Looks for private or forbidden content before a commit:
#   - files that are tracked or about to be added (not ignored)
#   - the whole commit history (messages, author lines and changes)
#   - image metadata
# Items: e-mail addresses (except no-reply), IP addresses other than 127.0.0.1,
# home paths, the current user, host name and home folder, tokens, passwords and
# keys, and forbidden words in files and commit messages.
# Exit status 1 means something was found.
set -uo pipefail

root=$(cd "$(dirname "$0")/.." && pwd)
cd "$root"
self="scripts/check_public.sh"
status=0

report() {
    echo "FOUND ($1):"
    sed 's/^/    /' <<< "$2" | head -20
    status=1
}

# --- patterns -------------------------------------------------------------
# Words are written in pieces so that this file does not match itself.
forbidden="cl""aude|anth""ropic|co-authored-by|generated with|\bA""I\b"
secrets="ghp_[A-Za-z0-9]{20,}|github_pat_|AKIA[0-9A-Z]{12,}|BEGIN [A-Z ]*PRIVATE KEY|(password|passwd|secret|api[_-]?key|token)[\"' ]*[:=]"
email='[A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\.[A-Za-z]{2,}'
ip='\b([0-9]{1,3}\.){3}[0-9]{1,3}\b'
paths='/home/[A-Za-z]|/Users/[A-Za-z]|[A-Za-z]:\\Users\\|/root/'

# Personal values of the current machine. They are never written to a file.
personal=()
add_personal() { [[ ${#1} -ge 3 ]] && personal+=("$1"); }
add_personal "${USER:-}"
add_personal "$(hostname 2> /dev/null || true)"
add_personal "${HOME:-}"
real_name=$(getent passwd "$(id -un)" 2> /dev/null | cut -d: -f5 | cut -d, -f1)
add_personal "$real_name"
add_personal "$(git config user.email 2> /dev/null || true)"

personal_regex=""
for item in "${personal[@]}"; do
    escaped=$(printf '%s' "$item" | sed 's/[][\.*^$/+?(){}|]/\\&/g')
    personal_regex+="${personal_regex:+|}$escaped"
done

# --- files ----------------------------------------------------------------
mapfile -t files < <(git ls-files -co --exclude-standard | grep -vxF "$self")
text_files=()
image_files=()
for f in "${files[@]}"; do
    [[ -f "$f" ]] || continue
    case "$f" in
        *.png | *.jpg | *.jpeg | *.gif | *.webp) image_files+=("$f") ;;
        *) text_files+=("$f") ;;
    esac
done

scan() {  # scan <label> <regex> <grep options...>
    local label=$1 regex=$2
    shift 2
    [[ -n "$regex" && ${#text_files[@]} -gt 0 ]] || return 0
    local hits
    hits=$(grep -InE "$@" -e "$regex" -- "${text_files[@]}" 2> /dev/null || true)
    [[ -z "$hits" ]] || report "$label in files" "$hits"
}

# The notices of third-party code keep the e-mail addresses of the original authors,
# because the licenses require the copyright notices to stay as they are. Only this
# one file is allowed to have them.
hits=$(grep -InE "$email" -- "${text_files[@]}" 2> /dev/null | grep -v "noreply" \
    | grep -v '^packaging/THIRD_PARTY_NOTICES\.txt:' || true)
[[ -z "$hits" ]] || report "e-mail address in files" "$hits"

hits=$(grep -InE "$ip" -- "${text_files[@]}" 2> /dev/null | grep -vE '(^|[^0-9.])127\.0\.0\.1(\.?([^0-9.]|$))' || true)
[[ -z "$hits" ]] || report "IP address in files" "$hits"

scan "home path" "$paths"
scan "token, password or key" "$secrets" -i
# The ICU license text in the notices file says "generated with" in a description of
# a word list. That is the text of the license and stays as it is. The other forbidden
# words are still checked in that file.
hits=$(grep -InEi -e "$forbidden" -- "${text_files[@]}" 2> /dev/null \
    | grep -vE '^packaging/THIRD_PARTY_NOTICES\.txt:[0-9]+:.*[Gg]enerated with an iterative' || true)
[[ -z "$hits" ]] || report "forbidden word in files" "$hits"
[[ -z "$personal_regex" ]] || scan "personal value of this machine" "$personal_regex" -i

# --- history ----------------------------------------------------------------
if git rev-parse --verify HEAD > /dev/null 2>&1; then
    identities=$(git log --all --format='%an <%ae>%n%cn <%ce>' | sort -u)
    hits=$(grep -E "$email" <<< "$identities" | grep -v "noreply" || true)
    [[ -z "$hits" ]] || report "non no-reply address in commit history" "$hits"
    if [[ -n "$real_name" ]]; then
        hits=$(grep -iF "$real_name" <<< "$identities" || true)
        [[ -z "$hits" ]] || report "real name in commit author or committer" "$hits"
    fi

    # Author and committer names must be the configured user name (a pseudonym)
    # or GitHub's web committer. Anything else may be a real name.
    configured=$(git config user.name 2> /dev/null || true)
    hits=$(git log --all --format='%an%n%cn' | sort -u | grep -vxF -e "$configured" -e "GitHub" || true)
    [[ -z "$hits" ]] || report "commit author name differs from git user.name (real name?)" "$hits"

    messages=$(git log --all --format='%B')
    hits=$(grep -iE "$forbidden" <<< "$messages" || true)
    [[ -z "$hits" ]] || report "forbidden word in commit messages" "$hits"

    added=$(git log --all -p --format= -- . ":(exclude)$self" | grep -E '^\+[^+]' || true)
    for regex in "$email" "$ip" "$paths" "$secrets" "$forbidden" "$personal_regex"; do
        [[ -n "$regex" ]] || continue
        hits=$(grep -iE "$regex" <<< "$added" | grep -v noreply | grep -vE '127\.0\.0\.1' || true)
        [[ -z "$hits" ]] || report "pattern '${regex:0:30}...' in commit history" "$hits"
    done
fi

# --- images -----------------------------------------------------------------
for img in "${image_files[@]}"; do
    if grep -qaE 'tEXt|iTXt|zTXt|eXIf|Exif|<x:xmpmeta' "$img"; then
        report "metadata chunk in image" "$img"
    fi
    # Long strings only: short ones appear by chance in compressed image data.
    # Forbidden words are checked in text, where they have a meaning.
    hits=$(strings -n 8 "$img" | grep -iE "$email|$paths${personal_regex:+|$personal_regex}" || true)
    [[ -z "$hits" ]] || report "private text in image $img" "$hits"
done

if [[ $status -eq 0 ]]; then
    echo "check_public: nothing found"
fi
exit $status
