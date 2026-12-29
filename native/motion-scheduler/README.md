# Native source timing scheduler (isolated candidate)

The exact original DE135 source frame generator froze all browser animation tracks at specified synthetic local times. Twenty dynamic full frames at 96/144 DPI matched native Blood composition and hit maps in two independent offline runs (separate atlas test-only). That does NOT establish a live common animation clock or complete raster interpolation.

The pure scheduler provides 14 source logical timing values matching original CSS/WAAPI:
- zero-offset joy hop: 220 ms linear offsets 0, .22, .55, .85, 1
- work: alternating 500 ms paw (right delay -250 ms), 1400 ms stepped line, 800 ms cursor, 3200 ms thinking eye/blink
- call: 1800 ms phone pulse, 150 ms voice button transition
- unread attention: 550 ms alternate wave, 2800 ms pixel breath
- 200 ms greeting alpha/translation
Independent clock origin and transition start are source-owned. This code does not reproduce compositor rounding, GPU filtering, nonzero displacement hops, intersecting CSS/WAAPI animations or complete art.

Routing is deliberately conservative: live active state always uses original DComp for the entire duration, including unknown/combined active states and animation-disabled active states. Never select frozen frame atlas in a live window; sample IDs require fixture=true and explicit validated timeline/profile/source/DPI. Exact native collapsed idle may be chosen only after host-confirmed source idle/settled, no panel/draft/gesture, and matching known visual profile. Start a new owner epoch only after actual source state changes; repeated status does not restart. Never trust arbitrary renderer-provided epoch or permission claims.

Host integration still necessary: PanelState must map actual accepted busy→activityMode=working and pose=3, and preserve verified call/reply/attention/hop state. A trusted local source settle probe confirms final CSS/WAAPI state before switching DComp→native. Startup exact key may use verified known synthetic idle profile. All live user-visible acceptance must separately verify no duplicate mascot, no focus stealing and smooth activity.

Proof: Blood 0.0.26 check/test/build PASS, 3 native tests. Direct ABI against both original source timing fixture matrices: 296 browser style/timing comparisons, 17,934 independent numerical continuity/step comparisons, 262,144 route checks, 56,056 exact-sample checks, 20,000 monotonic epoch checks, zero mismatches/traps. Browser CSS matrix values were rounded to six significant digits; comparison tolerance 2e-6 for logical values (angle 5e-5 degrees; hop 1e-5 CSS px). Continuous timing math checks are not raster parity. No Windows UI launch or user data.

Only 5 small pure exports need future runtime incorporation; do not package the new dynamic source frame atlas until actual exact visual scheduling is implemented and approved.

Canonical inclusion: add motion-scheduler.blood as a separate pure module namespace dotty_motion_scheduler (no main), register 5 dotty_motion_* exports through existing wildcard. Run python verify-motion.py PATH_TO_RUNTIME_CORE_DLL; compact timing-oracle.json is sufficient. No dynamic atlas, runtime binary, profiles, or source captures in this package.
