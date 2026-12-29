#pragma once
#include <cstdint>
namespace dotty_local_selftest{
// This is ONLY a pure proposed host policy, not an actual command endpoint.
// A trusted local-owner launcher may arm ONE short test using a private
// inherited capability channel. An external MCP message, status mapping,
// window message, CLI argument or user text alone can never arm it.
// The host retains all actual authority, owner identity and operation stamps.
enum class Panel:uint8_t{none,settings,other};
enum class Stage:uint8_t{disabled,armed,opening,closing,completed,aborted};
enum class Action:uint8_t{none,openExistingSettingsNoActivate,closeSameSettingsNoActivate};
struct Facts{
 uint64_t owner{},localSession{},layout{},operation{};Panel panel=Panel::other;
 bool exactOwner{},readyExistingLocal{},visibleOwnedWindow{},settled{},foregroundUnchanged{};
 bool localDraft{},attachments{},modal{},remoteAction{},calling{},dictating{},speaking{},review{},busy{},officialVisible{},auth{},userIntervened{},newReplyPending{};
};
constexpr bool uncontested(Facts f){return f.owner&&f.localSession&&f.layout&&f.exactOwner&&f.readyExistingLocal&&f.foregroundUnchanged&&!f.localDraft&&!f.attachments&&!f.modal&&!f.remoteAction&&!f.calling&&!f.dictating&&!f.speaking&&!f.review&&!f.busy&&!f.officialVisible&&!f.auth&&!f.userIntervened&&!f.newReplyPending;}
constexpr bool clear(Facts f){return uncontested(f)&&f.visibleOwnedWindow&&f.settled;}
class Gate{
 Stage stage_=Stage::disabled;uint64_t owner_{},session_{},lease_{},deadline_{},operation_{},openedLayout_{};bool closeIssued_{};
 bool current(Facts f,uint64_t now)const{return f.owner==owner_&&f.localSession==session_&&now<=deadline_&&clear(f);}
 void abort(){stage_=Stage::aborted;lease_=0;}
public:
 Stage stage()const{return stage_;}
 bool arm(bool trustedPrivateOwnerGrant,uint64_t oneUseLease,uint64_t now,Facts f){
  if(stage_!=Stage::disabled||!trustedPrivateOwnerGrant||!oneUseLease||now>UINT64_MAX-60000||!clear(f)||f.panel!=Panel::none)return false;
  owner_=f.owner;session_=f.localSession;lease_=oneUseLease;deadline_=now+60000;stage_=Stage::armed;return true;
 }
 Action begin(uint64_t lease,uint64_t hostOperation,uint64_t now,Facts f){
  if(stage_!=Stage::armed||!lease||lease!=lease_)return Action::none;
  lease_=0;if(!current(f,now)||!hostOperation||f.panel!=Panel::none||now>UINT64_MAX-5000){abort();return Action::none;}
  deadline_=now+5000;operation_=hostOperation;stage_=Stage::opening;return Action::openExistingSettingsNoActivate;
 }
 Action opened(uint64_t now,Facts f){
  if(stage_!=Stage::opening)return Action::none;
  if(!current(f,now)||f.operation!=operation_||f.panel!=Panel::settings){abort();return Action::none;}
  openedLayout_=f.layout;stage_=Stage::closing;return Action::closeSameSettingsNoActivate;
 }
 // Recheck periodically while a requested layout is pending; transient
 // not-yet-settled geometry is not success or a reason to issue more actions.
 bool waiting(uint64_t now,Facts f){
  if(stage_!=Stage::opening&&stage_!=Stage::closing)return false;
  if(now>deadline_||f.owner!=owner_||f.localSession!=session_||!uncontested(f)){abort();return false;}return true;
 }
 bool claim_close(uint64_t now,Facts f){if(stage_!=Stage::closing||closeIssued_)return false;if(!current(f,now)||f.operation!=operation_||f.layout!=openedLayout_||f.panel!=Panel::settings){abort();return false;}closeIssued_=true;return true;}
 bool closed(uint64_t now,Facts f){if(stage_!=Stage::closing||!closeIssued_)return false;if(!current(f,now)||f.operation!=operation_||f.panel!=Panel::none){abort();return false;}stage_=Stage::completed;return true;}
 void cancel(){if(stage_!=Stage::completed)abort();}
};
}
