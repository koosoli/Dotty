# Isolated motion and legacy integration verification (2026-12-29)

- Five serial fixture groups passed in 6.03 seconds using the pinned Blood 92 and 97 runtime manifests: motion presentation (baseline/arrival/work/call, move/joy, stale/ack), petting ownership gate, shortcut/wire/context/menu structure (4,096 key combinations), and original modifier helper self-test.
- The 3,584-byte helper was rebuilt from the exact Blood.16 source. Comparison with previous helper differs only in the PE COFF timestamp bytes 128/129. It was executed with `--self-test` only, not as a keyboard hook.
- The fixture does not establish that the current installed app hops, pets, shows menus, has global shortcuts or focuses its chat. Actual combined host integration and visual acceptance remain required. No foreground change, live hook or menu display occurred.
- The initial README candidate caveats and source SHA manifests are preserved; this file records subsequent test evidence. The source probe is an integration candidate, not an actual host proof.
