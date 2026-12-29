# Test-only OOXML template frame decision
Exact standalone PASS, 801 original JS frames +9 bound refusals +809 guards,
1875 exact C++ opaque frames +125 refused. Blood pinned check/test1/1/lint0/build
4.828s. Static plans9957B, standalone DLL83456B (includes runtime overhead);
10k C++→Blood XLSX128B 16.70→8.56ms, XLSX6k 22.16→9.03ms,
PPTX1×128 98.06→31.54ms, PPTX8×128 206.58→58.57ms.
This speeds isolated fixed frame assembly 1.95–3.53×, absolute ~0.8–14.8µs saved
per export. Current document backend is not active and old host code may be
dead-stripped, so DO NOT add export or activate now. Reconsider only after
actual safe owner-gated document endpoint, same-DLL exact ZIP reguards,
and measured net unified/host binary size and app resource effect. No claim
whole ZIP same DLL or app speed. No actual user file/picker/publication.
