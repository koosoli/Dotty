# Release checklist

For every published version:

1. Update `app/package.json` version, README badge/feature notes, and `CHANGELOG.md` with the actual changes and known limitations.
2. Run `cd app && npm test`, and verify the Windows update where possible.
3. From the repository root, run `python3 build-windows.py`. The script verifies the official Electron ZIP and assembles the full portable Windows package, source archive, and small update archive.
4. Commit the source changes, push to GitHub, and create a versioned release (for example `v0.12.1`) containing the matching changelog entry, full Windows x64 ZIP, update ZIP and SHA-256 checksums. Mark experimental builds appropriately and never claim unsupported testing.
5. Keep account settings, Electron user data, local profiles, private chat content, credentials, and unrelated screenshots out of both source and binaries.

Dotty is unsigned; release archives contain only the application and its unmodified upstream runtime, not a configured account.
