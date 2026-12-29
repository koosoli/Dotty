# Synthetic startup preference verification

Actual C++ fake policy fixture compiled and ran on OliTower in ignored scratch, no real OS registration, startup folder, registry, user profile, actual launch or live app. Output: PASS 18 synthetic startup owner/receipt policy checks, no OS registration.

Tests cover exact current owner+manual scope, missing gesture, wrong owner/target, foreign thread, stale revision, no-op, known enable/remove, conflicts, changed installed target, disabled-by-user/policy, refused change, mismatched known receipt and uncertainty latch. This verifies policy only; actual `canStartup` remains false until an owner-authorized fixed OS adapter and actual readback are proven. No automatic startup/remembered-route navigation implicitly enabled. Source-only staged; exclude executable/object/test output.
