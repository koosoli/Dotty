# Preview23 settings guard verification dependency manifest

Source-only candidate: no live data/UI. Compiler slot not yet granted. Prior completed tests: 1,799 runtime preference/geometry/invalid scalar and actual synthetic store assertions (92 runtime), 30 explicit own Brain legacy migration (same runtime), 46 app-owned ACL/static store baseline. New combined fixture and minimal live host patch unverified until run.

## Exact prior verified build inputs (test-owned scratch only; do not stage generated objects/runtime files)

| Input | SHA256 |
|---|---|
| agent-docs-runtime-preferences-build1/runtime-core.h | `2952123a08c8df0ec2e80965f152623a30b95fde1afe0f92e1126ba76053d920` |
| agent-docs-runtime-preferences-build1/runtime-core.dll | `d13bd7d45732a1d848b57f65fc84064860ba3b1625e9396566e7f83bb9aac0bb` |
| agent-docs-runtime-preferences-build1/runtime-core.lib | `b3c876525eec9daec057b91c61d52bbb049f619d56ba2dabdf7f1234346074db` |
| agent-docs-runtime-preferences-build1/private-settings-static.hpp | `42bda32bb4a8559b99d0891bde4cda253e3b08604cb7354dc1eeb72beeb2049c` |
| agent-docs-runtime-preferences-build1/preview-settings-store.hpp | `b66fba41d80c9ae19fc87f1aa42277744a1345a52b14d6b5573fa74673a017e7` |
| agent-docs-runtime-preferences-build1/settings-lifecycle.hpp | `08eb96ca7040b76f40ad2f50647d7c0885c01c4e1f88070da7ebafe31ca14f5e` |
| agent-docs-runtime-preferences-build1/native-settings.hpp | `289d8aff9073d38df01d199e4c1b107498192f46b2d132d798c696b3b5645679` |
| agent-docs-runtime-preferences-build1/settings-store.hpp | `285a0c9cbe391857e86afde0e8a9165da8260e2dc44cded7d8d05aaa885d1fea` |
| agent-docs-runtime-preferences-build1/bound-batch.hpp | `4cb0e47bedc6741b2c342125ccabd3ecc041f9e1d9b3f7690eee2e47dced253f` |
| agent-docs-runtime-preferences-build1/native-export-service.hpp | `4212c6221c2a8fd32fe288096ca5afd2c40ab4afdb3772e044d6d12c48f6f262` |
| agent-docs-runtime-preferences-build1/runtime-preferences.hpp | `570f2fa8c770b7dfbbfea99d5b024a1e4e4e9943a059379f1cf9070abebe96e7` |
| agent-docs-runtime-preferences-build1/runtime-geometry-shortcuts.hpp | `8082d7eb02353d83a12371e26c6723a8d2ff15896eda64b014a41a4e10bd8313` |
| agent-docs-runtime-preferences-build1/preview-placement.hpp | `09cb3e08a6c7f894d35e23608453dfdf7e338406d12bbf89a968bbc68af5b10d` |
| agent-docs-preview-settings-service-build2/preview-app-root.obj | `acf273056a80f6226c33fcf023bbf982f80300443fdcc1f7b0d14b592a23f164` |

## Candidate source hashes

| Input | SHA256 |
|---|---|
| agent-docs-settings-host-uncertain/preview-cosmetic.hpp | `f68760735ab1324a7c701b819e41cad8d9d709d79578fb659e0a1ceaefdbf1b7` |
| agent-docs-settings-host-uncertain/preview-cosmetic.hpp.patch | `397fea36bf880ec3cf0d89d0955421a9f670251027cddfa403052d2489fe4af3` |
| agent-docs-settings-host-uncertain/preview-main.cpp.patch | `30189bd800a7838dd0aa82462afc37a6b28872f3ad1dac240d94ed58a5a0c425` |
| agent-docs-settings-host-uncertain/preview-settings-binding.hpp.patch | `b1b35a96caa882f158d9888f4a66f895afaf295332e47e08ba2a62dd61638685` |
| agent-docs-settings-host-uncertain/preview-settings-service.hpp | `febe1684ab86eb82b961cc993183da95965b8fe1b3c909b29c702aed9cb598a0` |
| agent-docs-settings-host-uncertain/preview-settings-service.patch | `dc7476cd33aa96755c1fc25ab0e5fed201b7568983a9878c77aafcc99703d8b6` |
| agent-docs-settings-host-uncertain/README.md | `ed9f44b288b5abdc4a091bf353c0bf4a528edd17698698df30cdeae86dbf1078` |
| agent-docs-settings-host-uncertain/run-tests.ps1 | `709eb83f308b33123b3f6cce114931b090340d710b9a6ddab3ccc46213108eea` |
| agent-docs-settings-host-uncertain/settings-host-uncertain-fixture.cpp | `372ab52b0f6f8c545a9f23cf7f5d79fba5b0c6808cdf01a3b49c63625d33c0f3` |
| agent-docs-settings-host-minimal23/preview-cosmetic.hpp | `841f3fabbd8eeb8d564af036065576df4cc65f7df65c57b3b0de97ee802de5ee` |
| agent-docs-settings-host-minimal23/preview-cosmetic.hpp.patch | `a5f4d3fda1289f42949b8ccbd4e23a95953d1e05caa5c51b3eb40ea86bb47759` |
| agent-docs-settings-host-minimal23/preview-main.cpp.patch | `30189bd800a7838dd0aa82462afc37a6b28872f3ad1dac240d94ed58a5a0c425` |
| agent-docs-settings-host-minimal23/preview-settings-binding.hpp.patch | `b1b35a96caa882f158d9888f4a66f895afaf295332e47e08ba2a62dd61638685` |
| agent-docs-settings-host-minimal23/preview-settings-service.hpp | `31096102b532c46969a7febb124dd7287182cd9437be7226897014bd90b86fd0` |
| agent-docs-settings-host-minimal23/preview-settings-service.hpp.patch | `f78b70957e97449e7e11f2610534fc71d35ace5193cc937761bcf9a1a6ebd8e3` |
| agent-docs-settings-host-minimal23/README.md | `ad5f20f8f69053d37608de49ca4eb25dd4708ee3a90070763f7f62c2a1863a2e` |
| agent-docs-settings-host-minimal23/settings-reviewed-scalar.hpp | `aa420d10e662737822ecfaa8404b1db17910fd41bacee75c8eebb50ce96803d2` |

## Hidden reproduction (single C++ compile after explicit root slot)

PowerShell commands (test-owned ignored fresh path; prior objects verified by manifest):

$r='C:\Users\mail\OneDrive\Documents\Dotty-blood-modular\dist'
& "$r\agent-docs-settings-host-uncertain\run-tests.ps1" -RuntimePrefsBuild "$r\agent-docs-runtime-preferences-build1" -SettingsServiceBuild "$r\agent-docs-preview-settings-service-build2" -BuildDirectory "$r\agent-docs-settings-host-uncertain-build1"

Compiler toolchain: clang-cl /std:c++20 /EHsc /utf-8 /O1 /MD; MSVC 14.44.35207, Windows SDK 10.0.26100.0 C++/WinRT, BLOOD_JOBS=1, no runtime rebuild. Static C root adapter object previously verified; no actual service UI. Test runner substitutes fixture_private_api only in ignored header; production patch no hook. Synthetic test-root ACL downgrade, actual publication receipt injection, independent owner checks and no auto retry/prune. Record exact result and release slot.

## Minimal actual host integration not covered by combined fixture

Use sibling minimal23 header/patch rather than full runtime geometry adapter. Validate separately in bridge hidden package: actual CosmeticSettings raw form and binding/main, no session fallback in uncertain state, native approval owner/visible generation and no focus/flash regression. Combine only after explicit root/bridge coordination. No actual user settings, remembered route, device, hotkey, or browser profile test. No automatic migration or startup behavior. Distinguish all test-only capability evidence from actual installed effect support.

## Actual result after allocated compiler slot

PASS: 84 combined actual Preview23 private settings service + strict forms, runtime geometry and all-route uncertainty latch checks. Build `agent-docs-settings-host-uncertain-build1`, exact preceding inputs, clang-cl /MD, hidden synthetic private roots only. Real test-only write with unknown status9 receipt, seed status9 and postcommit root ACL loss all latched; no further cosmetic/runtime/geometry/remember/repair/prune mutation, local context metadata still valid, explicit new instance reads exact immutable latest. Raw strict form tests before upstream normalization passed. This does not claim actual main/binding UI patch or real account/profile/device effects; bridge independently owns final 97-export package compile/test. Compiler released to platform.
