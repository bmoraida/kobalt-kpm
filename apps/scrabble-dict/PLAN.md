# Scrabble Dict for Kindle

## Goal

A personal, fully offline word finder for the Kindle Colorsoft. Type a prefix and see matching playable words from an embedded word list. This is a word finder, not an official Scrabble dictionary or tournament adjudicator.

## Word list and licensing

- Candidate: ENABLE master word list (Enhanced North American Benchmark LExicon), released into the public domain by its authors as an alternative to proprietary official lists.
- Source to inspect/pin: [Bart Massey's wordlists repository](https://github.com/BartMassey/wordlists), especially its ENABLE notes and master list. Use only the ENABLE master list initially; do not assume supplements or neighboring YAWL/UKACD material has the same terms.
- Preserve the upstream attribution/public-domain statement and exact source revision in `data/NOTICE.md`; keep the raw upstream file and a reproducible normalization step in the project. Verify the specific source file before redistribution.
- Do not bundle NASPA/NWL/Collins/CSW official word lists; those are proprietary. ENABLE coverage differs from current official lexicons.

## Search design

- Normalize input to ASCII A–Z uppercase; ignore empty input and cap query length at the maximum word length in the selected list.
- Prefix lookup over a sorted word array with lower_bound, then emit contiguous matches. This is simpler and smaller than a trie and plenty fast for an e-ink device; avoid scanning every word after each keystroke.
- Keep results bounded and show a result count / “more matches” cue. Clear button and tap-to-edit input; no network, accounts, storage writes, or background service.
- Potential later mode: rack/anagram search, only if wanted. Keep first release to prefix matching.

## Kobalt/KPM reuse findings

- Kobalt is already a Kindle Qt 6 app with a standalone reader/Library and KPM package hooks under `src/hosts/kindle/kpm/`.
- Useful UI references: `src/app/library/` for standalone screen composition; `src/ui/controls/query_edit.*`, `rows.*`, `buttons.*`, `paging.*`, and `page_heading.*` for existing input/list patterns. Kindle host sources are in `src/hosts/kindle/`; KPM manifest/install/uninstall/launch scripts illustrate the package contract.
- Kobalt is a large modular application and its reader engine, profiles, sync, and book library are unnecessary here. Prefer a small standalone Qt Widgets executable and a focused CMake build/package recipe, adapting only the proven Kindle runtime/QPA and KPM conventions. Avoid copying the full Kobalt source tree or creating a dependency on a moving Kobalt checkout.
- Colorsoft is a color e-ink device: default to restrained white/black UI with clear touch targets and avoid frequent full-screen refreshes while typing. Confirm the device's supported Kindle ABI/runtime and KPM launch contract before selecting package details.

## Suggested project shape

```
scrabble-dict/
  CMakeLists.txt
  app/                 # entry point, search window, result model
  data/                # pinned ENABLE source + NOTICE
  tools/               # simple CMake normalization/validation only
  packaging/kpm/       # manifest and hooks
  PLAN.md
```

Keep the app/data split simple. Ship a sorted word asset with the executable or package; no database is needed. Add focused tests for prefix boundaries, case normalization, no matches, and large result sets when implementation begins.

## Delivery steps

1. Confirm source file and license statement for the exact pinned ENABLE revision; record checksum and attribution.
2. Decide whether searching means strict prefix matching (current proposal) or tile/rack matching; confirm whether final implementation is KPM app-only or KPM plus KUAL launcher.
3. Build a small Qt Widgets screen: heading, search field, clear action, scrollable word results, empty state, and no network permissions.
4. Package with a unique KPM id such as `scrabble-dict`, app name `Scrabble Dict`, and a launcher hook. Include the word-list notice.
5. Validate on the Colorsoft for touch keyboard behavior, refresh quality, package install/upgrade/removal, and offline launch.

## Publication notes

The intended destination is the user's `bmoraida` GitHub profile; Kobalt's configured origin is `bmoraida/kobalt`. Before publishing a project derived from Kobalt code, follow the provided repository instructions: choose a name distinct from Kobalt and include a fork notice at the top of README linking to the original Kobalt repository, plus an explicit fork statement in an About screen. Reuse ideas/patterns where possible; if copying code, preserve applicable headers and notices. No repository was cloned, no remote was created, and nothing has been published.
