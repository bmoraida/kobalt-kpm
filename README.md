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

## Package source

Manifest v2 lists one artifact, KPM version 1.0.211367. Verify the file
against SHA256SUMS. The embedded build metadata identifies the upstream
commit and source modifications used for the published replacement.

The public feed needs a device check and an install-time model guard before
general distribution. If you already installed from the Forgejo feed, keep
using it until the switch to this mirror has been tested with KPM.
