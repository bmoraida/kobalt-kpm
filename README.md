# Kobalt for Kindle

This feed contains the latest personal build of Kobalt based on current upstream
Kobalt. The reader source lives in the [personal Kindle branch](https://github.com/bmoraida/kobalt/tree/kindle).
The [Kindle base branch](https://github.com/bmoraida/kobalt/tree/kindle-base)
contains the platform and build work for upstream review.

## Compatibility

This preview targets the first-generation Kindle Colorsoft. Firmware 5.20.1
passed ARM userspace testing. A first-generation Colorsoft on 5.20.2 with
the Vera jailbreak was reported working on hardware. These versions record
test coverage and are not a firmware requirement.

| Device | Status for this package |
| --- | --- |
| First-generation Colorsoft | Preview target. Firmware 5.20.1 passed emulation; 5.20.2 was reported working on hardware. |
| Standard PW5, PW4 and the 2019 and 2022 Basics | The code has model adapters and an independent upstream ZIP path. This Colorsoft package has no validation on these devices. |
| PW5 Signature Edition, PW6, newer Basics, Scribe and later color models | No support claim for this package. Check the exact model and firmware before adding support. |
| Paperwhite 3 on soft-float firmware | The package carries a soft-float runtime and is offered to KPM's `kindlepw2` platform. It passed emulation against stock PW3 libraries; installing it through KPM is untested. |

KPM's `kindlehf` and `kindlepw2` platform tags select a binary ABI. KPM can offer
the package to other Kindles with either ABI. Check the table before installing.
See the [KPM package documentation](https://kindlemodding.org/kindle-dev/kpm/creating-a-package.html)
for platform labels.

## Install with KPM 0.2.4

You’ll need a jailbroken Kindle with KPM installed. The Kindle Home search
bar can strip punctuation from URLs, including the colon in `https://`.
Use SSH to register the feed once. The GitHub manifest and package must be
publicly readable before these steps work. [KPM issue #5](https://github.com/KindleModding/KPM/issues/5)

1. If you don’t have Jobman, run `;kpm install jobman` from Kindle Home
   search. Open **Jobman → SSH & USB Networking → Enable Wi-Fi SSH** and
   connect your computer and Kindle to the same trusted Wi-Fi network.
   [Jobman setup](https://kindlemodding.org/jailbreaking/whats-next/jailbreaking-manager/)
2. On your computer, open PowerShell or Terminal. Replace `KINDLE_IP` with
   the address Jobman shows. Enter the password shown in Jobman when asked.
   The stock defaults are port `22` and password `kindle`.
   [Jobman defaults](https://github.com/KindleTweaks/jobman/blob/main/companion/dist/jobman/ssh/etc/config.toml)

   ```sh
   ssh -p 22 root@KINDLE_IP
   ```

3. In the Kindle’s SSH shell, add the GitHub feed and check that
   **Kobalt home builds** appears in the repository list.

   ```sh
   /var/local/kmc/bin/kpm add-repo 'https://raw.githubusercontent.com/bmoraida/kobalt-kpm/main/manifest.v2.json'
   /var/local/kmc/bin/kpm list-repo
   ```

4. Refresh the package index and install Kobalt.

   ```sh
   /var/local/kmc/bin/kpm update
   /var/local/kmc/bin/kpm install kobalt
   exit
   ```

5. In Jobman, tap **Disable Wi-Fi SSH**, then open Kobalt from the Kindle
   Library.

For later updates, exit Kobalt to Kindle Home. Run `;kpm update`, then
`;kpm upgrade` in the Home search bar. This upgrades all installed KPM
packages. To update only Kobalt, run `;kpm install kobalt` after refreshing
the package index.

## Scrabble Dict

The feed also carries [Scrabble Dict](apps/scrabble-dict/README.md), a separate
offline prefix word finder that forks Kobalt's Kindle platform code. It has not
yet been tried on a physical Kindle. Install it after `kpm update`:

```sh
/var/local/kmc/bin/kpm install scrabble-dict
```

## Package source

Manifest v2 lists one artifact, KPM version `1.0.211787`. It is build 1786 of
the [personal Kindle branch](https://github.com/bmoraida/kobalt/tree/kindle),
commit `02988525`, which carries the personal Kindle features forward onto
current upstream Kobalt. The About page reports it as an
**Unofficial Kindle build**. Verify the package against
[SHA256SUMS](SHA256SUMS).

The [dependency pins](https://github.com/bmoraida/kobalt/tree/kindle/dependencies)
and [Kindle build instructions](https://github.com/bmoraida/kobalt/blob/kindle/doc/building.md#kindle)
live in the same branch.

The Kobalt package is downloaded from
[GitHub Releases](https://github.com/bmoraida/kobalt-kpm/releases). The
`SHA256SUMS` line for it names the release file.

The feed needs a device check and an install-time model guard before general
distribution.
