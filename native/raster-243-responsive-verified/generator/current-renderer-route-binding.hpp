#pragma once
#include <cstdint>
#include <optional>
#include <string_view>
namespace dotty_preview::connected_idle::current_source {
// This type binds the CURRENT independently proved WebView raster identity,
// separate from the existing schedule/transfer timing contract. No disabled
// state can be turned on by an environment variable or user preference.
inline constexpr uint64_t timingToken=17249245195359535899ull;
inline constexpr bool routeEnabled=false;
inline constexpr uint64_t pinnedVisualToken=0;
inline constexpr std::string_view pinnedRendererVersion="";
inline constexpr std::string_view pinnedVisualDigest="";
inline constexpr std::string_view pinnedSourceManifestSha="";
inline constexpr std::string_view pinnedComponentManifestSha="";
inline constexpr std::string_view pinnedProofReceiptSha="";
inline bool versionShape(std::string_view v)noexcept{
 if(v.size()<7||v.size()>64)return false;unsigned dots=0,digits=0;for(char c:v){if(c=='.'){if(!digits||dots==3)return false;digits=0;++dots;}else if(c>='0'&&c<='9'){if(++digits>10)return false;}else return false;}return dots==3&&digits;
}
inline bool shaShape(std::string_view v)noexcept{
 if(v.size()!=64)return false;for(char c:v)if(!((c>='0'&&c<='9')||(c>='a'&&c<='f')))return false;return true;
}
struct ProofFacts {
 // Host verifies exact actual source bytes from closed directory, no user
 // page/renderer request. Actual system WebView version from owned local
 // environment or API version query; no actual UI launch is needed.
 std::string_view rendererVersion,visualDigest,sourceManifestSha,componentManifestSha,proofReceiptSha;
 uint64_t visualToken{};
 bool exactClosedSource{},exactBootstrap{},exactRuntime{},exactAtlas{},exactIndependentReceipt{},sameRenderBackend{},actualSourceEquivalent{};
};
inline bool eligible(ProofFacts const& f)noexcept{
 return routeEnabled&&pinnedVisualToken&&pinnedVisualToken!=timingToken&&versionShape(pinnedRendererVersion)&&f.rendererVersion==pinnedRendererVersion&&shaShape(pinnedVisualDigest)&&f.visualDigest==pinnedVisualDigest&&shaShape(pinnedSourceManifestSha)&&f.sourceManifestSha==pinnedSourceManifestSha&&shaShape(pinnedComponentManifestSha)&&f.componentManifestSha==pinnedComponentManifestSha&&shaShape(pinnedProofReceiptSha)&&f.proofReceiptSha==pinnedProofReceiptSha&&f.visualToken==pinnedVisualToken&&f.exactClosedSource&&f.exactBootstrap&&f.exactRuntime&&f.exactAtlas&&f.exactIndependentReceipt&&f.sameRenderBackend&&f.actualSourceEquivalent;
}
struct BoundTokens {uint64_t visual{},timing{};};
inline std::optional<BoundTokens> bind(ProofFacts const& f)noexcept{if(!eligible(f))return {};return BoundTokens{f.visualToken,timingToken};}
// Do not use the visual token as a schedule ABI argument or use timingToken
// to select visual raster bytes. Any current renderer version/source change
// invalidates the visual route; keep the exact local DComp fallback.
}
