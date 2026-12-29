#pragma once
#include <array>
#include <cstdint>
#include <string_view>
namespace dotty_connected_current {
// Exact current fixture assets only. Production remains disabled.
inline constexpr bool productionEnabled=false;
inline constexpr std::string_view manifestSha="19713a160790790821594ff62ddd2e42d98f2dee5e3a3f030d7501cd053df4ff", bindingSha="1430d45c35f085688030d99271aee1108e4a7fae3b8521887675c77a265a9f74", visualDigest="05d5d5cd105c246aebf91a4068817c4fe6adf3e7954720f0dd16fc8176fa164f", rendererVersion="159.0.4402.78", runtimeSha="b0d8786265cccb4a3de77a8fa993b93215f5e4590be443d7021c3c29a4a07797", bootstrapSha="9d17217cf40d31b0326f6d97734c5a05a51c64c78dac12ff7bf23bf07282f524";
inline constexpr uint64_t timingToken=17249245195359535899ull,visualToken=420477216948495466ull;
struct File{std::string_view name,sha;};
struct Record{std::string_view id;unsigned dpi,ms,width,height;};
inline constexpr std::array<File,24> files{{
{"connected-idle-bunny-0-144-135-lilac-webview.alpha","07649547e273dc8252a2f49a20f60265755a8cd29fa7f8ca61376948101a159a"},
{"connected-idle-bunny-0-144-135-lilac-webview.dom","ad9547345168787b7791972b96d4956232d8a376aa591fbd6213968046adfbf1"},
{"connected-idle-bunny-0-144-135-lilac-webview.hud.pbgra","e711a0c4c09a372f58aad4682b36c702e630172919035ab72d00abf53ea1bc9a"},
{"connected-idle-bunny-0-144-135-lilac-webview.scene.pbgra","86c060dce3f6a44a1b66d6fb1857605b9d739cfd52e8d6fd7302dc5de8a53035"},
{"connected-idle-bunny-0-96-135-lilac-webview.alpha","a1f03afc691624a71bb9b839d9d46b2fa0204f58aba69cb878f87934b0efdb0c"},
{"connected-idle-bunny-0-96-135-lilac-webview.dom","30755619966e760320f4a62947bbedbb9b4603a28528ae4c75cfb5ad9134ada3"},
{"connected-idle-bunny-0-96-135-lilac-webview.hud.pbgra","5028cf340bf4caa292ab1556882c444312cb0f2d9122411d4d435c2c8d6bd31c"},
{"connected-idle-bunny-0-96-135-lilac-webview.scene.pbgra","b58abaaebd1e5f5aae8a9532e265d0dfee77ec00771d3e2a82f25f09d0101541"},
{"connected-idle-bunny-1400-144-135-lilac-webview.alpha","5bf294d31294ee386ccb31da28ed0551eeebb87fd0bae527981ff6afccab7425"},
{"connected-idle-bunny-1400-144-135-lilac-webview.dom","2bc9a344280d0da8fb07e88577038505a1bb8d10f4dbff58f38ac334122ac5af"},
{"connected-idle-bunny-1400-144-135-lilac-webview.hud.pbgra","e711a0c4c09a372f58aad4682b36c702e630172919035ab72d00abf53ea1bc9a"},
{"connected-idle-bunny-1400-144-135-lilac-webview.scene.pbgra","38713f34a2771ca36641ac7e412a90bcc84ab09e6f3b6c9694c23aa0c35c5187"},
{"connected-idle-bunny-1400-96-135-lilac-webview.alpha","c1f2332a996a1d19b96b34bb6047f9943a839da12c71565bf0d5fd678a841ee0"},
{"connected-idle-bunny-1400-96-135-lilac-webview.dom","d78917fe259f5d636b2210d4a0248c51ea3ebdb1652066acd427ee545d3c9c79"},
{"connected-idle-bunny-1400-96-135-lilac-webview.hud.pbgra","5028cf340bf4caa292ab1556882c444312cb0f2d9122411d4d435c2c8d6bd31c"},
{"connected-idle-bunny-1400-96-135-lilac-webview.scene.pbgra","238494f3144b7d60e504af60fea172b26447a8c6cb53cd0c0f29eb4b0ec26669"},
{"connected-idle-bunny-700-144-135-lilac-webview.alpha","ea9e737fe0ed2dc56eb56d762bd117154af05687bf596c33b29a61d1c6f62e96"},
{"connected-idle-bunny-700-144-135-lilac-webview.dom","546e6ad2f9a3a348212787955fea44335c5974868c5c99725c439be4018d7ca7"},
{"connected-idle-bunny-700-144-135-lilac-webview.hud.pbgra","e711a0c4c09a372f58aad4682b36c702e630172919035ab72d00abf53ea1bc9a"},
{"connected-idle-bunny-700-144-135-lilac-webview.scene.pbgra","80c93b82eb60fda7450b752a6d06dc7094f728349a5d2691777558565f77f00f"},
{"connected-idle-bunny-700-96-135-lilac-webview.alpha","1e98cb8dc28cccd07798f4deca49087d06b7f2401d8afaee3d1e880d7c2ebe33"},
{"connected-idle-bunny-700-96-135-lilac-webview.dom","becd4036f6f6d60f3e9ad3826d4f499e582c0c3a4e83fc9f15475d8e4b73c450"},
{"connected-idle-bunny-700-96-135-lilac-webview.hud.pbgra","5028cf340bf4caa292ab1556882c444312cb0f2d9122411d4d435c2c8d6bd31c"},
{"connected-idle-bunny-700-96-135-lilac-webview.scene.pbgra","716939136856b362c65bf8a31c587bea90b0fedcda438236a008ad2214fe7e78"},
}};
inline constexpr std::array<Record,6> records{{
{"connected-idle-bunny-0-144-135-lilac-webview",144,0,291,392},
{"connected-idle-bunny-0-96-135-lilac-webview",96,0,194,261},
{"connected-idle-bunny-1400-144-135-lilac-webview",144,1400,291,392},
{"connected-idle-bunny-1400-96-135-lilac-webview",96,1400,194,261},
{"connected-idle-bunny-700-144-135-lilac-webview",144,700,291,392},
{"connected-idle-bunny-700-96-135-lilac-webview",96,700,194,261},
}};
}
