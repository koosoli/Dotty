#pragma once
#include <array>
#include <cstdint>
#include <string_view>
namespace dotty_quiet_current {
inline constexpr bool productionEnabled=true; // exact current motion-verified cold key candidate; promotion requires full hidden proof
inline constexpr bool reducedMotionBothVerified=true; // both explicit synthetic media states exact
inline constexpr std::uint64_t token=12828253909903511260ull;
inline constexpr std::string_view manifestSha="efaea7cdf0f4445e7686c7baa4fb6c8b15a38e693690c5d2a39dba00184bc84e";
struct Leaf {std::string_view name,sha;};
inline constexpr std::array<Leaf,16> leaves{{
 {"disconnected-quiet-bunny-96-135-lilac-de-dark-webview.scene.pbgra","96f464d30362455a9ef579c4b24ed1591270b169ff804a05a4f86216ea6077a3"},
 {"disconnected-quiet-bunny-96-135-lilac-de-dark-webview.hud.pbgra","5028cf340bf4caa292ab1556882c444312cb0f2d9122411d4d435c2c8d6bd31c"},
 {"disconnected-quiet-bunny-96-135-lilac-de-dark-webview.alpha","193e124334773e91c9d57f2da3b8528fa0bf192348389fdbac0162152ecaacfb"},
 {"disconnected-quiet-bunny-96-135-lilac-de-dark-webview.dom","30755619966e760320f4a62947bbedbb9b4603a28528ae4c75cfb5ad9134ada3"},
 {"disconnected-quiet-bunny-96-135-lilac-de-light-webview.scene.pbgra","96f464d30362455a9ef579c4b24ed1591270b169ff804a05a4f86216ea6077a3"},
 {"disconnected-quiet-bunny-96-135-lilac-de-light-webview.hud.pbgra","5028cf340bf4caa292ab1556882c444312cb0f2d9122411d4d435c2c8d6bd31c"},
 {"disconnected-quiet-bunny-96-135-lilac-de-light-webview.alpha","193e124334773e91c9d57f2da3b8528fa0bf192348389fdbac0162152ecaacfb"},
 {"disconnected-quiet-bunny-96-135-lilac-de-light-webview.dom","30755619966e760320f4a62947bbedbb9b4603a28528ae4c75cfb5ad9134ada3"},
 {"disconnected-quiet-bunny-144-135-lilac-de-dark-webview.scene.pbgra","45a81377d108389b78cb137dca2854a3c81dba1061762664e30ce5816425c465"},
 {"disconnected-quiet-bunny-144-135-lilac-de-dark-webview.hud.pbgra","e711a0c4c09a372f58aad4682b36c702e630172919035ab72d00abf53ea1bc9a"},
 {"disconnected-quiet-bunny-144-135-lilac-de-dark-webview.alpha","581bbd025d9793f532e14bbc3063d18a593c7a341aea20ceb79bcf41fb4e1611"},
 {"disconnected-quiet-bunny-144-135-lilac-de-dark-webview.dom","ad9547345168787b7791972b96d4956232d8a376aa591fbd6213968046adfbf1"},
 {"disconnected-quiet-bunny-144-135-lilac-de-light-webview.scene.pbgra","45a81377d108389b78cb137dca2854a3c81dba1061762664e30ce5816425c465"},
 {"disconnected-quiet-bunny-144-135-lilac-de-light-webview.hud.pbgra","e711a0c4c09a372f58aad4682b36c702e630172919035ab72d00abf53ea1bc9a"},
 {"disconnected-quiet-bunny-144-135-lilac-de-light-webview.alpha","581bbd025d9793f532e14bbc3063d18a593c7a341aea20ceb79bcf41fb4e1611"},
 {"disconnected-quiet-bunny-144-135-lilac-de-light-webview.dom","ad9547345168787b7791972b96d4956232d8a376aa591fbd6213968046adfbf1"},
}};
inline constexpr std::string_view runtimeSha="b0d8786265cccb4a3de77a8fa993b93215f5e4590be443d7021c3c29a4a07797",bootstrapUtf16Sha="d19e8968dc98d58680d086fe9cb3968b36fd346ed4dcf280882474572a83bdf4";
inline constexpr std::wstring_view rendererVersion=L"159.0.4402.78";
inline constexpr std::array<Leaf,9> mappedSources{{
 {"avatar.css","283ed7ddf8d2fdbbc240fab145f2fdc051650ef029346e66b27db26650841a46"},
 {"avatar.html","70295b268a0800e1e88a7266eb1f8f02901cd80251760a6a5d99ca2ddf96c0b0"},
 {"avatar.js","20dd7777a44775bb3a53221299739d148d517a3ccf6718826f4a74790bb8a757"},
 {"film.js","d0b6f520bb1f9d76d2f99f026e44eff7c9879ce60d1a9270d533a0e75ab683ac"},
 {"navigation.js","5ddbe24f3b4eb6727fb3c039a3287358e2bf2ef3024932974676d7b69c8b6f13"},
 {"protocol.js","b378c14ccb00ef8c26ee3bf672b4848176d294e39041d04bbcbe08d093de1a0b"},
 {"scene.js","67d9f43fa4981f4c9141bdf73ae684bb65f45eb932bfcab406f23940ed5d84f0"},
 {"sound-presets.js","8d7329b44a54c3eace5302d29ca42a35928842b7ff312682884c24192082529c"},
 {"fonts/DottyPixels.ttf","00f62f09f3f8e4b696a79b3c733e34785cd12abcb9ec889d50be75c247531f50"},
}};
struct Key {std::string_view id;unsigned dpi,flags,w,h;};
inline constexpr std::array<Key,4> keys{{
 {"disconnected-quiet-bunny-96-135-lilac-de-dark-webview",96,2,194,261},
 {"disconnected-quiet-bunny-96-135-lilac-de-light-webview",96,0,194,261},
 {"disconnected-quiet-bunny-144-135-lilac-de-dark-webview",144,2,291,392},
 {"disconnected-quiet-bunny-144-135-lilac-de-light-webview",144,0,291,392},
}};
}
