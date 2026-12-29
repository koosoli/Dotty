# Experimental Blood migration

**Status:** proposed migration, implementation and benchmarks pending.
Baseline: working Dotty 0.13.0-dev.18 (495940ed6b1d47615cd7864067aea7e966944d4c). Main and stable-roadmap remain the working release line. Never install this branch as an upgrade to the stable app before parity is demonstrated.

## Toolchain and references

Pin [Blood 0.0.26](https://github.com/anomalyco/blood/releases/tag/v0.0.26) and matching package/standard-library revisions in an isolated toolchain. Verify downloaded archive checksums; do not overwrite other projects' compilers. Windows remains experimental. Review the [pinned skill](https://github.com/anomalyco/blood/blob/v0.0.26/skills/blood/SKILL.md), API diff, compiler guide and actual signatures before converting code. Learn from [Switchblade's architecture](https://github.com/anomalyco/switchblade/blob/dev/docs/ARCHITECTURE.md), [Crypt](https://github.com/anomalyco/crypt) and [Bloodshot](https://github.com/anomalyco/bloodshot); do not copy applications wholesale or assume cross-platform feature parity.

## Migration order

- [ ] Baseline: run stable tests, capture screenshot fixtures for all avatars/themes, measure idle and active RAM, CPU, startup, reply latency. Add golden geometry and behaviour fixtures. Record environment, versions and measurement method.
- [ ] Core 1: extend the existing prototype Blood/WASM module with deterministic bubble dimensions, window placement and clamping. Retain the current JavaScript reference and compare results across edge cases, screen edges, DPI, large text/images and avatar scales. No visual or host change.
- [ ] Core 2: port state transitions, unread/expiry logic, validation and settings defaults/migrations one function group at a time. Keep stable settings compatible. Preserve current behaviour and compare output automatically.
- [ ] Data: card/message validation, declarative 2D/3D scene parsing, project diff validation, recipe parsing and other pure processing. Validate bounds and malformed input; never execute arbitrary code from chat. Keep browser/DOM-specific logic on existing adapter.
- [ ] Local files: profile image conversion and document generation before using Blood image/zip/xml packages. Use one on-demand worker if native ABI is necessary. Validate against existing files and interoperability; no idle worker overhead.
- [ ] System: isolate platform services (windowing, notifications, audio, diagnostics/MCP, shortcuts) behind small contracts. Preserve persistent and revocable permissions, explicit approvals, safe storage and audited TLS. Retain system speech and microphone adapters until the replacements work in actual use.
- [ ] Desktop shell: only after core/data parity, prototype a separate native Blood shell plus system WebView where necessary. Keep existing pixel/manga assets, layouts, fonts, scale and themes exactly. Reuse UI where possible, then port individual panels when screenshots and interactive tests match. Preserve official ChatGPT connection, hidden latest-message handling, choices, attachment display, drafts, history, calls and voice. Do not equate thinner browser shell with full compatibility.
- [ ] Cross-platform: build and test independently on Windows, Linux and macOS; label untested platforms accurately.

## Rules and release gates

1. Small commits with one module and one verification step; use Blood test/check/lint/build and locked dependencies where available. Tests should include deterministic/property cases and ABI compatibility. Existing JS fallback until Blood parity is proven. Measure speed and resources rather than assume improvements from language choice.
2. Keep the stable application and user's real profile untouched; use a separate worktree and isolated smoke profile for experimental runs. Never replace the installed stable version automatically.
3. Preserve UI and feature parity: avatar scale across replies, dark/light themes, hover controls, compact bubble and compose, shortcuts and immediate input focus, unread label/badge, real reply and choice cards, image zoom, history, draft, dictation and TTS. Test actual keyboard focus and physical mic separately, not merely mocked APIs.
4. No automatic execution of model-generated shell/code or circumvention of service quotas. Maintain path boundaries and local action approvals. No private session or secret access through diagnostics.
5. Inspect parity screenshots, run the full stable regression suite, verify the packaged executable and measure actual memory/CPU/latency. Disclose remaining differences before merging. Revert one module without discarding unrelated fixes. Never force-push main.

The largest likely memory saving is removing Electron's host overhead, not merely replacing pure JavaScript functions. Preserve working features first.
