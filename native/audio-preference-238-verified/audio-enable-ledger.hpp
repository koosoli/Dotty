#pragma once
// Native-only, pure control evidence for audio settings. No renderer boolean,
// persistence, device or account. The host calls record only after consuming an
// actual HWND/verified local hit-plan pointer lease for the exact typed control.
#include "audio-preference-transaction.hpp"
#include <array>
namespace dotty_audio_preferences {
class EnableLedger {
 static constexpr uint64_t MaxSafe=9007199254740991ULL;
 struct Mark{ControlScope scope;uint64_t gesture{},at{};};
 std::array<std::optional<Mark>,3> marks_{};
 uint64_t high_{};
 static size_t index(Enable e){switch(e){case normal_sound:return 0;case clippy_sound:return 1;case auto_read:return 2;}return 3;}
 bool next(uint64_t serial){if(!serial||serial<=high_||serial>MaxSafe)return false;high_=serial;return true;}
 void discard(){for(auto& x:marks_)x.reset();}
public:
 // The native host calls clear on local controller replacement, focus/layout
 // epoch change, panel close, modality, or shutdown. Monotone gesture highwater
 // is retained across that invalidation, never reset to an old lease.
 void clear(){discard();}
 bool record(ControlScope const& scope,Enable control,bool exact_enabled,uint64_t native_control_gesture,uint64_t now){
  if(!next(native_control_gesture))return false;
  const auto i=index(control);if(i==3||!eligible(scope)||!now){discard();return false;}
  // Opposite physical gesture clears this bit; no old enable can be replayed.
  if(!exact_enabled){marks_[i].reset();return true;}
  marks_[i]=Mark{scope,native_control_gesture,now};return true;
 }
 std::optional<Intent> consume_save(ControlScope const& exact_scope,uint64_t native_save_gesture,uint32_t requested_enabled,uint64_t now){
  if(!next(native_save_gesture)||!eligible(exact_scope)||!now||(requested_enabled&~7u)){discard();return {};}
  uint32_t bits=0;for(size_t i=0;i<marks_.size();++i){auto const& x=marks_[i];const auto b=1u<<i;if(x&&x->scope==exact_scope&&x->gesture<native_save_gesture&&now>=x->at&&now-x->at<=300000&&(requested_enabled&b))bits|=b;}
  // Every save attempt consumes all evidence. Failed save must never retry old
  // enable intent automatically. Existing enabled flags need no fresh mark,
  // but Gate checks every false->true bit independently.
  discard();return Intent{exact_scope,native_save_gesture,bits};
 }
};
}
