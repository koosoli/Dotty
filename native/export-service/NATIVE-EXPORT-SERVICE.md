# Native typed export/media adapter (source-only)

Reuse the single generated Windows runtime-core.h from verified unified
Blood runtime containing both shared data kernels and pure service lifecycle;
no duplicate runtime or dynamic LoadLibrary. Generated runtime header/library,
DLL, executables and fixtures are test artifacts only. Source dependencies:
existing pinned combined runtime source and CNG bcrypt Windows SDK.
Recreate the earlier synthetic oracle with generate-data.cjs beside an isolated copy of the exact app/ source, using pinned hidden Electron nativeImage with no BrowserWindow. Then run generate-fixtures.cjs against the generated oracle JSON
to produce synthetic-fixtures.hpp, compile native-export-fixture.cpp with
clang-cl /std:c++20 /EHsc /utf-8 /O1 /MD and link runtime-core.lib bcrypt.lib.
Place verified runtime-core.dll beside test executable and run console fixture
only. No user folder, profile, browser or actual output opened.

The trusted host must consume local typed owner/gesture ServiceIntent for
selected source/image conversion/document export before preparing outputs.
image_recipe_plan and attachment_preview_plan are read-only source geometry
and digest projections; PNG/JPEG visual conversion remains the original
platform adapter. No WIC/Skia color/encoder substitution. PDF remains
original print backend. The document functions accept only bounded exact
frames from existing validated host parser/packer (not arbitrary IPC), and
office_frame verifies fixed OOXML part names/order and native dynamic content
exactly. Remaining fixed XML templates stay original host framing.

ApprovalService reuses docs pure Blood state machine; trusted owner and actual
current OS thread gate each call. CNG SHA256 binds ordered exact output bytes
and length-prefixed manifest (session/generation/reply, root/workspace/target
identity and presence, source hashes, host options/format and app-generated
filenames). prepare produces one one-use token for the whole batch; approve
reconstructs evidence from fresh trusted host facts, consumes token and returns
exact frozen Batch only on existing Blood grant. Context reset/revision,
expiry, wrong owner, changed source/target/manifest and replay reject. No
actual filesystem service is invoked. Production host must additionally use
docs trusted bound-directory descriptor service to validate the held root and
child identities immediately before publication and never auto-retry a commit
with uncertain result.

Synthetic fixture: 4 native document formats, 6 ABI frames, 20,418 exact
bytes; 36 exact image geometry/codec reference outputs, 18 two-image batch
approvals and recipe JSON; rejected stale/forged lifecycle evidence. Existing
codec outputs from generated fixture, not a new codec. Native approval
microbench includes immutable bytes/manifest/CNG and Blood lifecycle only.

Verified unified single-runtime fixture: 22.9626 microseconds median per small two-output prepare/approve pair, no codec/picker/UI/filesystem. The adapter does not load a second runtime. Source manifest excludes generated/compiled fixtures.
