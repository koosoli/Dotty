#pragma once
#include <string_view>
namespace dotty_route_feedback {
// UI status only. No account or authentication claim, no URL or route ID.
// A positive hint is independently verified immutable metadata, not an actual
// account session or a standalone authorization for hidden navigation.
inline bool return_after_setup(bool requested,bool draft,bool attachments,bool needsAttention){return requested&&!draft&&!attachments&&!needsAttention;}
enum class State {none,awaiting_selection,checking_on,checking_off,saved_on,saved_off,failed_on,failed_off};
class Feedback {
 State state_=State::none;
public:
 void loaded(bool known,bool hint){state_=!known?State::none:hint?State::saved_on:State::saved_off;}
 void pending(bool askedOn){state_=askedOn?State::checking_on:State::checking_off;}
 void awaiting_selection(){state_=State::awaiting_selection;}
 void settled(bool askedOn,bool knownExactReceipt){state_=askedOn?(knownExactReceipt?State::saved_on:State::failed_on):(knownExactReceipt?State::saved_off:State::failed_off);}
 State state()const{return state_;}
 bool needs_attention()const{return state_==State::failed_on||state_==State::failed_off;}
 // Only redacted UX text, independent from appearance-save warning and
 // connection status. Failed-off explicitly describes possible stale hint.
 std::wstring_view text(bool de)const{switch(state_){
  case State::none:return L"";
  case State::awaiting_selection:return de?L"W\u00e4hle zuerst deinen pers\u00f6nlichen Dot aus.":L"Choose your personal Dot first.";
  case State::checking_on:return de?L"Auswahl wird nach dem Verbinden gespeichert.":L"The selection will be saved after connection.";
  case State::checking_off:return de?L"Abwahl wird gepr\u00fcft.":L"Checking your request not to remember the selection.";
  case State::saved_on:return de?L"Dot-Auswahl gespeichert. Die offizielle Anmeldung ist davon getrennt.":L"Dot selection saved. Official sign-in is separate.";
  case State::saved_off:return de?L"Keine Dot-Auswahl f\u00fcr den n\u00e4chsten Start gespeichert.":L"No Dot selection saved for the next launch.";
  case State::failed_on:return de?L"Die Dot-Auswahl konnte nicht gespeichert werden.":L"The Dot selection could not be saved.";
  case State::failed_off:return de?L"Die Abwahl konnte nicht gespeichert werden. Beim n\u00e4chsten Start kann der bisherige Dot erneut ge\u00f6ffnet werden.":L"Your change could not be saved. The previous Dot may reopen on the next launch.";
 }return L"";}
};
}
