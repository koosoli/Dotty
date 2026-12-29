# Actual installed Preview 2.4.3: local idle and sign-in resource measurements (29 Dec 2026)

User explicitly authorized desktop testing while away. Exact installed corrected243 host SHA `c48adae854621073a04811eeb5cded0378136899bed7257b131b38ac5d6b3b2f`, runtime116. No credentials entered, no successful account connection. The real official sign-in form was opened; clicking Google produced immediate native unsupported-method guidance, Other method returned to enabled official login, and Back returned to the local visible companion. Native local transparent toolwindow omitted by CUA; no underlying desktop pixels or unrelated apps inspected. No input hook, actual mic or live message test.

| Actual condition | Owned process group count | Private commit | Aggregate working set |
|---|---:|---:|---:|
| After real official login attempt and Back, still disconnected | 13 | 546.68 MiB | 946.82 MiB |
| Graceful restart with `--preview`, no official controller, disconnected | 7 | 152.12 MiB | 349.92 MiB |
| Later same cold local idle, stable group for 8.05s | 7 | 151.60 MiB | not sampled |

Later actual idle CPU sample: total owned group CPU 0.0156s /8.05s, 0.194% of one logical CPU; 0.012% across 16 logical CPUs. These are single-run process-parent-descendant samples restricted to Dotty and its WebView2 descendants (private commit, not physical RAM; aggregate working set can double count shared pages). Same exact app but different state, not controlled cross-version benchmark, no authenticated connected performance claim. The warm official-login window/controller persists after Back; ~394.56 MiB private difference is an actionable observed opportunity, not proof every process is exclusively the official controller or guaranteed savings.

Next: explicit disconnected-only owner-visible release of official login controller (normal existing profile preserved, explicit warning unsent typed login form discarded, ordinary Back unchanged, connected route never retired). Verify graceful controller close result and repeat actual before/after measured owned group under same conditions. Separately, current exact source raster64 and warm-owner hidden transfer are verified, but production native idle route and local controller retirement remain gated until actual owner-visible/phase/interaction acceptance. See `resource-241-verified/proof/receipt.json` for isolated local WebView potential ~150.3MiB, not real live saving.
