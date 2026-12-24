# Scrabble Dict for Kindle

> **Fork notice:** this app reuses and adapts the Kindle display, touch, power
> and launcher code of [Kobalt](https://github.com/nicoverbruggen/kobalt) by
> Nico Verbruggen (MIT, [LICENSE.kobalt](LICENSE.kobalt)), taken from commit
> `69eea88c`. It is a separate project with its own name, not part of Kobalt
> and not supported by its authors.

A personal, fully offline word finder for the Kindle Colorsoft. Type letters
and page through every word that starts with, contains or ends with them. Contains needs at least two letters.
Searches show 2 to 8 letter words, as the printed dictionary does; the **2–8**
button switches to all sizes.
Tap a word for its definition. **Help** pages through all 2 letter words, the 2 to
6 letter words that contain J, Q, X, Z, K or V, and those with Q and no U. It is not an official Scrabble
dictionary or tournament adjudicator, and is not affiliated with Hasbro or
Mattel.

The word list is ENABLE2K (public domain), see [data/NOTICE.md](data/NOTICE.md).

## Install

With the feed from the repository root added to KPM:

```sh
/var/local/kmc/bin/kpm update
/var/local/kmc/bin/kpm install scrabble-dict
```

Then open **Scrabble Dict** from the Kindle Library. **Exit** returns to Kindle
Home. Like Kobalt, it does not start when a Kindle passcode is enabled.
Logs are in `/mnt/us/scrabble-dict/logs/launcher.log`.

## Build and test

Docker is the only requirement. The SDK is the pinned
[kobuild](https://github.com/nicoverbruggen/kobuild) Kindle image (Qt 6.8.3,
hard-float).

```sh
bash tools/build.sh   # build/scrabble-dict_<version>_kindlehf.kpkg
docker run --rm -v "$PWD:/work:ro" -w /work ubuntu:24.04 sh -c \
    'sh tests/supervisor_test.sh /tmp/s && sh packaging/kpm/hooks-test.sh /tmp/h'
```

`build/kindle/words-test build/kindle/words.txt` is an ARM binary that checks
the search (run it on the device or under `qemu-arm`). The app renders a screen
without a Kindle with `scrabble-dict --screenshot out.png [QUERY [contains|ends|all] | --define WORD | --about |
--help-list N [PAGE]]`
under Qt's offscreen platform.

## Layout

| Path | Contents |
| --- | --- |
| `app/` | Search, the single drawn screen, framebuffer preflight |
| `kindle/` | Display and touch platform plugin and power bridge, from Kobalt |
| `launcher/` | Device check, stock UI handoff and restore, Library scriptlet |
| `packaging/kpm/` | KPM manifest and hooks |
| `data/` | Pinned word list and its notice |
| `tools/` | Build script, word list step and `cover.py`, which draws the Library cover |
