#!/bin/sh

# "kpm launch scrabble-dict" runs this hook from the package folder. Start Scrabble Dict the
# same way as the KUAL entry; extra arguments, such as --library, pass through.
exec sh "${SD_KPM_APP:-/mnt/us/scrabble-dict}/launcher/launch.sh" "$@"
