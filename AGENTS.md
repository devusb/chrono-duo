# Chrono Duo — Agent & Release Conventions

## Versioning & Releases (Required on Every Change)
- **Every code/UI change constitutes a version update** starting after `1.0` (build `3`).
- Update both fields in `ios/project.yml` and regenerate `ios/ChronoDuo.xcodeproj` (`cd ios && xcodegen generate`):
  - Bump `MARKETING_VERSION` by patch (`1.0` → `1.0.1` → `1.0.2`, …; use minor/major bumps only when explicitly requested).
  - Increment `CURRENT_PROJECT_VERSION` by `1` (`3` → `4` → `5`, …).
- **GitHub Releases & IPAs:** Build with `ios/tools/build-ipa.sh` (which reads `MARKETING_VERSION` from `ios/project.yml` to produce `ios/build/ChronoDuo-v<VERSION>.ipa`) and publish a **new** GitHub Release tag (`v<VERSION>`) instead of overwriting an earlier release tag.
- **Never commit or bundle ROM or save files** (`rom/ct.smc`, `rom/ct.srm` are gitignored; always verify the IPA contains no `.smc`/`.sfc`/`.srm`/`.st` files).

## Physical Device Target
- Shelby's Duo UDID: `00008160-000C11243440000A` (`ios/tools/device.sh 00008160-000C11243440000A`).
- Default branch on `shelbyklein/chrono-duo`: `chrono-duo`.
