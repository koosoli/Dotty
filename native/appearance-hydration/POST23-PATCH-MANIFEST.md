# Exact post23 hydration source-only patch snapshot

Current source SHA256 at patch generation (bridge still separately editing; rebase required if changed):

- preview-main.cpp: `12e92e062f1cb4b864bdc444938d706f770de2a5721026d33085fa93008a5427`
- preview-settings-binding.hpp: `b50cbdf98c24b6f1675f8c4b686bf2e5ab7afc6e46ffceeaec6879b1efddd05b`
- preview_visual.hpp: `7e09e12ea2e602e1896b0d3dc442ebf8965c8db4f66d22c18d69b0ae2b676bd1`
- preview_visual.cpp: `6aea2f5a93f4367e276fa4def4cee04a3b74fd0646e0b291714581801e6d06af`

Add the two source headers `appearance-hydration.hpp`, `native-idle-readback.hpp` (reuse existing minimal `settings-reviewed-scalar.hpp`) and four reviewable `*.post23-hydration.patch` files. No copied main/profile/runtime binaries. Existing `SettingsBinding::verified_appearance` returns current verified immutable state only, no new file read, browser/login action, foreground, window creation or focus. `record_native_appearance_evidence` after actual successful native presentation and persisted resize only; invalidate before owner handoff, revision change or shutdown. No renderer/remote API or status claims. Pending pure fixture and host rebase/build; no live actual user settings or profile read.

Separate scene-coordinated badge count parity patch (exact old `applyPrefs` only unread=0; pending unaffected):
- reply-lifecycle.hpp.post23-badge.patch, base 8e97106189d0f5b17f7ebf08d2d2d9cf389d4308b4317b4259198bd88e8282d1
- local-panel.cpp.post23-badge.patch, base 70dda5ff838a5b94eedeb925c89d602051da697d7d45defe4932ffb12f839eb7
- reply-lifecycle-fixture.cpp.post23-badge.patch, base 1de2bbdbd95ba3f63497154c5e4318ef4e3c2cafda67f73380974f5a4f8bea93
No actual reply or profile data. Scene verified old behavior, source-only actual method and fixture still require merge/build. Do not combine mark_read (would incorrectly clear pending).
