# Kobalt for Kindle

This feed contains the latest personal build of Kobalt based on upstream
v1.0-beta.11. The reader source lives in the [personal Kindle branch](https://github.com/bmoraida/kobalt/tree/kindle).
The [Kindle base branch](https://github.com/bmoraida/kobalt/tree/kindle-base)
contains the platform and build work for upstream review.

## Compatibility

This preview targets the first-generation Kindle Colorsoft and was audited
against stock firmware 5.20.1 under ARM userspace emulation. The RGBX layout
was measured on a physical Colorsoft and exercised by a framebuffer
regression test. A physical launch of this specific replacement package
still needs confirmation.

| Device | Status for this package |
| --- | --- |
| First-generation Colorsoft, firmware 5.20.1 | Preview target with stock-runtime smoke coverage. |
| Standard PW5, PW4 and the 2019 and 2022 Basics | The code has model adapters and an independent upstream ZIP path. This Colorsoft package has no validation on these devices. |
| PW5 Signature Edition, PW6, newer Basics, Scribe and later color models | No support claim for this package. Check the exact model and firmware before adding support. |
| PW3 on softfp firmware | Requires its separate softfp build and SDK. |

KPM's kindlehf platform tag selects a binary ABI. It can offer the package to
other hard-float Kindles. Check the table before installing.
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

For later updates, exit Kobalt. Run `;kpm update` and then
`;kpm install kobalt` from Kindle Home search.

## Package source

Manifest v2 lists one artifact, KPM version `1.0.211370`. This build shows
**Unofficial Kindle build** beneath the version in About. Verify the
package against [SHA256SUMS](SHA256SUMS). The embedded build metadata
identifies the source revision used for the package.

Release downloads, when available, are listed under
[GitHub Releases](https://github.com/bmoraida/kobalt-kpm/releases).

The feed needs a device check and an install-time model guard before general
distribution.
