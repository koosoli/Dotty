#pragma once
#include "mic-os-policy.hpp"
#include "recognizer-actor.hpp"
namespace dotty_win_dictation {
using namespace dotty_mic_host;
// Native read-only same-account catalogue proof + separately verified local
// provider identity. Vendor/display text alone cannot attest an offline engine.
struct ApprovedRecognizer {RecognizerSpec spec;uint64_t scope{},settings{},expires{};uint32_t language{};bool exact_catalog{},unique_token{},local_provider_verified{};};
inline bool approved(ApprovedRecognizer const& p,uint64_t now){return p.scope&&p.settings&&now&&now<p.expires&&p.language<=1&&p.exact_catalog&&p.unique_token&&p.local_provider_verified&&locale_ok(p.spec)&&p.spec.locale[0]==(p.language==1?100:101);}
// Pure wrapper around an injected physical port. Production chooses exact
// CRecognizerBackend (in-process SAPI MTA); fake tests inject counters only.
// This object NEVER owns an app/UI permission or auto-starts recognition.
class GuardedRecognizerBackend final:public RecognizerBackend {
 RecognizerBackend& physical_;StartLease& lease_;ApprovedRecognizer proof_;std::function<Os()> probe_;std::function<uint64_t()> clock_;std::function<bool(ApprovedRecognizer const&)> verify_provider_;uint64_t owner_{},last_probe_{};bool listening_{};
 uint64_t now()const{try{return clock_?clock_():0;}catch(...){return 0;}}
 Os fresh()const{try{return probe_?probe_():Os::unknown;}catch(...){return Os::unknown;}}
public:
 GuardedRecognizerBackend(RecognizerBackend& physical,StartLease& lease,ApprovedRecognizer proof,std::function<Os()> probe,std::function<uint64_t()> clock,std::function<bool(ApprovedRecognizer const&)> verify_provider):physical_(physical),lease_(lease),proof_(std::move(proof)),probe_(std::move(probe)),clock_(std::move(clock)),verify_provider_(std::move(verify_provider)){}
 int prepare(uint64_t owner,RecognizerSpec const& s)override{const auto t=now();if(!owner||owner_||physical_.owned()||!approved(proof_,t)||!s.locally_vetted||s.token!=proof_.spec.token||s.locale!=proof_.spec.locale)return DOTTY_REC_ERROR;try{if(!verify_provider_||!verify_provider_(proof_))return DOTTY_REC_ERROR;}catch(...){return DOTTY_REC_ERROR;}const auto r=physical_.prepare(owner,s);if(physical_.owned()==owner)owner_=owner;return r;}
 int start(uint64_t owner,unsigned remaining)override{const auto t=now();if(!owner||owner!=owner_||physical_.owned()!=owner||listening_||!approved(proof_,t)||!lease_.consume(owner,proof_.language,proof_.scope,proof_.settings,t,remaining,fresh())){lease_.revoke(owner);return DOTTY_REC_ERROR;}const auto r=physical_.start(owner,remaining);if(r!=DOTTY_REC_LISTENING){lease_.revoke(owner);return r;}listening_=true;last_probe_=t;return r;}
 int poll(uint64_t owner,U16& text)override{const auto t=now();if(!owner||owner!=owner_||!listening_||!lease_.active(owner,proof_.scope,proof_.settings)||!t||t<last_probe_||!approved(proof_,t))return DOTTY_REC_ERROR;
  // OS change events trigger STA revoke immediately; actor independently checks
  // consent at bounded 250ms intervals while actively listening, never idle.
  if(t-last_probe_>=250){last_probe_=t;if(fresh()!=Os::granted){lease_.revoke(owner);return DOTTY_REC_ERROR;}}return physical_.poll(owner,text);}
 int close(uint64_t owner)override{lease_.revoke(owner);if(!owner||owner!=owner_||physical_.owned()!=owner)return DOTTY_REC_QUARANTINE;const auto r=physical_.close(owner);if(r==DOTTY_REC_CLOSED&&!physical_.owned()){owner_=last_probe_=0;listening_=false;}return r;}
 uint64_t owned()const override{return physical_.owned();}
};
}
