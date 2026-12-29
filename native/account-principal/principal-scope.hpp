#pragma once
#include "mic-coordinator.hpp"
#include <functional>
#include <string_view>
namespace dotty_principal {
using namespace dotty_mic_host;
namespace official=dotty_official_permission;
// Native-only, not IPC. An actual account identity provider does not yet exist
// in the official DOM bridge. Never substitute selected Dot ID, profile label,
// username/email display, cookie, access token, URL query or renderer assertion.
// A future approved official source may attest an opaque per-installation key
// (HMAC of a stable official subject and exact protected profile identity).
inline bool key(std::wstring_view value,std::wstring_view prefix){if(!value.starts_with(prefix)||value.size()!=prefix.size()+64)return false;for(auto c:value.substr(prefix.size()))if(!((c>=L'0'&&c<=L'9')||(c>=L'a'&&c<=L'f')))return false;return true;}
struct Identity {uint64_t controller{},generation{},scope{};std::wstring profile_key,selected_id,route;friend bool operator==(const Identity&,const Identity&)=default;};
inline bool valid(Identity const& i){return i.controller&&i.generation&&i.scope&&i.scope<=9007199254740991ULL&&key(i.profile_key,L"p1.")&&official::exact_route(i.route,i.selected_id);}
// All values are native-produced facts, after exact authenticated controller and
// source verification. Account key is opaque keyed digest, never raw personal
// data. `account_verified` must originate from approved stable official account
// subject adapter, currently none; `route_verified` alone never sets it.
struct Evidence {Identity identity;uint64_t observed_at{};bool route_verified{},profile_verified{},ready{},no_auth_setup{},account_verified{};std::wstring account_key;};
inline bool fresh(Evidence const& e,Identity const& expected,uint64_t now){return valid(expected)&&e.identity==expected&&e.route_verified&&e.profile_verified&&e.ready&&e.no_auth_setup&&now>=e.observed_at&&now-e.observed_at<=5000;}
enum class Mode{none,one_time,persistent};
class Lease {
 Identity identity_;Mode mode_=Mode::none;std::wstring principal_;bool revoked_=false;uint64_t last_now_{};
public:
 // `session_key` is native CSPRNG-generated ephemeral s1.<64hex>, never stored.
 // Explicit user device authorization still required by mic gate. Persistent
 // mode requires actual stable principal+profile proof, not a local setup click.
 bool bind(Identity i,Evidence const& e,std::wstring session_key,bool explicit_session_scope,uint64_t now){if(mode_!=Mode::none||revoked_||!fresh(e,i,now))return false;
  if(e.account_verified&&key(e.account_key,L"a1.")){mode_=Mode::persistent;principal_=e.account_key;}
  else if(explicit_session_scope&&key(session_key,L"s1.")&&!e.account_verified&&e.account_key.empty()){mode_=Mode::one_time;principal_=std::move(session_key);}
  else return false;identity_=std::move(i);last_now_=now;return true;}
 // Every new permission/start/restore and active-device poll checks exact current
 // proof. Any loss or identity change permanently revokes this lease. No silent
 // one-time-to-persistent promotion or account switch within a live owner.
 bool check(Evidence const& e,uint64_t now){if(revoked_||mode_==Mode::none||now<last_now_||!fresh(e,identity_,now)||
  (mode_==Mode::persistent?(!e.account_verified||e.account_key!=principal_):(e.account_verified||!e.account_key.empty()))){revoke();return false;}last_now_=now;return true;}
 void revoke(){revoked_=true;}bool active()const{return !revoked_&&mode_!=Mode::none;}bool persistent()const{return active()&&mode_==Mode::persistent;}
 Mode mode()const{return mode_;}const Identity& identity()const{return identity_;}std::wstring_view principal()const{return principal_;}
 std::optional<official::Binding> binding()const{if(!active())return {};return official::Binding{identity_.controller,identity_.generation,identity_.scope,principal_,L"DottyOfficial",identity_.selected_id,identity_.route};}
 Preferences constrain(Preferences p)const{p.remember=p.remember&&persistent();return p;}
};
// Scope each durable-store operation. Underlying store never sees session keys.
// Exact old persisted key remains erasable after lease revocation, so route or
// account changes can delete the previous authorization before new ownership.
class ScopedStore final:public Store {
 Store& durable_;Lease& lease_;std::function<std::optional<Evidence>()> evidence_;std::function<uint64_t()> clock_;
 // Names remain exact fixed official/local profile labels for Coordinator;
 // protected store sees profile_key + purpose-specific label to prevent a
 // replaced dedicated UDF from restoring previous consent by same display name.
 bool expected(ConsentKey const& k)const{return (k.purpose==1?k.profile==L"DottyOfficial":k.purpose==2&&k.profile==L"DottyLocalPreview")&&k.principal==lease_.principal()&&k.selected_id==lease_.identity().selected_id;}
 ConsentKey translated(ConsentKey const& k)const{auto out=k;out.profile=lease_.identity().profile_key+L"."+k.profile;return out;}
 bool current(){try{auto e=evidence_?evidence_():std::nullopt;if(e&&clock_&&lease_.check(*e,clock_()))return true;}catch(...){}lease_.revoke();return false;}
public:
 ScopedStore(Store& d,Lease& l,std::function<std::optional<Evidence>()> e,std::function<uint64_t()> c):durable_(d),lease_(l),evidence_(std::move(e)),clock_(std::move(c)){}
 ReadConsent load(ConsentKey const& k)override{if(!expected(k)||!current())return {};if(lease_.mode()==Mode::one_time)return {true,{}};
  if(!lease_.persistent())return {};try{auto r=durable_.load(translated(k));if(!r.ok)return {};if(r.value){if(r.value->key!=translated(k)||r.value->schema!=1||!r.value->approved)return {};r.value->key=k;}return r;}catch(...){return {};}}
 bool save(Consent const& c)override{if(!expected(c.key)||!current()||!lease_.persistent()||c.schema!=1||!c.approved)return false;auto next=c;next.key=translated(c.key);try{if(!durable_.save(next))return false;if(!current()){durable_.erase(next.key);return false;}return true;}catch(...){lease_.revoke();return false;}}
 bool erase(ConsentKey const& k)override{if(!expected(k))return false;if(lease_.mode()==Mode::one_time)return true;if(lease_.mode()!=Mode::persistent)return false;try{return durable_.erase(translated(k));}catch(...){return false;}}
};
}
