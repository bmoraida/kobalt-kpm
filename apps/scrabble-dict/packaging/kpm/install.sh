#!/bin/sh

# KPM runs this hook with sh from the unpacked package folder, after a fresh
# extraction. On an upgrade it passes "upgrade"; the previous package's
# uninstall hook has then kept the installed app. Move the app files into
# /mnt/us/scrabble-dict, never touching data/ (settings and progress) or logs/.
set -eu
APP=${SD_KPM_APP:-/mnt/us/scrabble-dict}
DOCUMENTS=${SD_KPM_DOCUMENTS:-/mnt/us/documents}
RUN_DIR=${SD_KPM_RUN_DIR:-/var/tmp/scrabble-dict-kindle}
LIST="$APP/kpm-installed.txt"
SCRIPTLET=ScrabbleDict.sh

if [ -d "$RUN_DIR" ]; then
    echo "Scrabble Dict is running, or its previous supervisor failed ($RUN_DIR). Exit Scrabble Dict first." >&2
    exit 1
fi
[ -f scrabble-dict/launcher/launch.sh ] || {
    echo 'The Scrabble Dict package is incomplete.' >&2
    exit 1
}

# Paths relative to the app folder, one per line. The app owns data/ and
# logs/, so the package never lists them.
(cd scrabble-dict && find . -type f | sed 's|^\./||' | grep -Ev '^(data|logs)/' | sort) >scrabble-dict-files.txt
mkdir -p "$APP"
# Record the union first: if this hook fails part-way, KPM runs the uninstall
# hook, which then removes both the earlier files and any already moved here.
{
    [ ! -f "$LIST" ] || cat "$LIST"
    cat scrabble-dict-files.txt
} | sort -u >"$LIST.new"
mv -f "$LIST.new" "$LIST"

echo "Installing Scrabble Dict in $APP"
# The package is unpacked on the same storage, so mv renames each file instead
# of writing a second copy of the app.
while IFS= read -r file; do
    directory=$(dirname "$APP/$file")
    [ -d "$directory" ] || mkdir -p "$directory"
    mv -f "scrabble-dict/$file" "$APP/$file"
done <scrabble-dict-files.txt

# Remove files that only the previous package installed, and any directories
# they leave empty. rmdir stops at the first directory that still has files.
grep -Fxv -f scrabble-dict-files.txt "$LIST" | while IFS= read -r file; do
    case "$file" in ''|/*|../*|*/../*|data/*|logs/*) continue ;; esac
    rm -f "$APP/$file"
    (cd "$APP" && rmdir -p "$(dirname "$file")" 2>/dev/null) || :
done
cp scrabble-dict-files.txt "$LIST.new"
mv -f "$LIST.new" "$LIST"

mkdir -p "$DOCUMENTS"
cp -f "scriptlets/$SCRIPTLET" "$DOCUMENTS/$SCRIPTLET"
echo "Scrabble Dict installed. Open \"Scrabble Dict\" in the Library to start it."
