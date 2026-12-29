#pragma once
#include "reply-audio.hpp"
namespace dotty_reply_audio {
// DPS1 typed snapshot produced only by accepted native settings owner. Core
// validates exact schema; never accept arbitrary renderer JSON as consent.
inline std::optional<Preferences> audio_settings(dotty_voice_host::Bytes b,uint64_t revision){if(!revision||revision>9007199254740991ULL)return {};auto voice=dotty_voice_host::settings(b,revision);if(!voice)return {};
 // DPS1 bool b[4+11] sound, b[4+12] clippySound; enum start43,
 // avatarStyle offset45 (clippy=5), soundStyle offset49; number replyVolume31.
 const unsigned volume=dotty_voice_host::le16(b,31),style=b[49];if(volume>100||style>2)return {};
 Preferences p;p.revision=revision;p.sound=b[15]==1;p.clippy=b[45]==5;p.clippySound=b[16]==1;p.preset=static_cast<Preset>(style);p.volume=volume;p.voice=std::move(*voice);return p;
}
}
