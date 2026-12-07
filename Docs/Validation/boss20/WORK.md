# Boss20 implementation
- Baseline: Saved/Backups/Boss20Baseline, Docs/Validation/boss20/baseline.json
- [x] Dome batch damage and guard charge
- [x] Mixed healing, sourced holy controls and cleanse
- [x] Priest/farmer/fire skills, shared summon cap/director
- [x] Twenty distinct layouts and waves; save v6
- [x] Status UI, VFX, telemetry
- [x] Native basic tests, two 4500-budget short fixtures, screenshots/maps
- [x] Package, install current app preserving saves; retain one rollback

Native first basic run: all tests passed except dome expiry; fixed OpenDome engagement. Waiting final rebuilt checks. Material saved successfully; first wrapper flagged initial missing-asset log. setup script now checks existence before load.

All first native basics now pass. Budget A (4235 invested) lost core at 81.5s against guard/priest; budget B (4460 invested; corrected deep mud price 300) won at 39.8s against farmer/fire. Do not report these as equivalent balance or full-level wins. Final builds still need packaged proofs.

Packaged run initially exposed stale native class-layout objects after a header edit; forced all plugin translation units to rebuild. Boss basics, core/travel scan and staged holy/cleanse checks now pass in the rebuilt app. Added direct-hit dome counters and outlined vector status glyphs before final receipts.

Installed candidate-v5-boss20-1 as Build/PigstyPanic.app. All seven final packaged receipts match SHA 6459ddbd227fce6d7efbd0960c4100f24ae7c8a74e7ee8abf08d02226043acc2. Three-slot save hashes unchanged, one previous app retained, duplicate candidate removed. Report: Docs/Validation/boss20/report.html.
