#pragma once
#include <cstdint>
#include <optional>
#include <cmath>
namespace dotty_preview::motion {
struct HoldScope{uint64_t session{},layout{},hop{};uint32_t localGeneration{};unsigned dpi{},avatarSize{};bool operator==(HoldScope const&)const=default;};
struct HoldOffset{double x{},y{};};
struct HoldProof{uint64_t epoch{},previous{};double time{},x{},y{};bool paused{},identity{};};
struct HoldFacts{bool exactLocalSource{},ownerWanted{},localNonVisible{},noOtherVisibleMascot{},ready{},noModal{},animations{},fixture{};};
class HopHoldGate{
 struct Pending{HoldScope scope;HoldOffset offset;uint64_t issued;bool proved{},revealed{};};std::optional<Pending> p_;
 static bool scopeValid(HoldScope s)noexcept{return s.session&&s.layout&&s.hop&&s.hop<=9007199254740991ull&&s.localGeneration&&s.dpi>=48&&s.dpi<=768&&s.avatarSize>=50&&s.avatarSize<=150;}
 static bool owner(HoldFacts f)noexcept{return f.exactLocalSource&&f.ownerWanted&&f.ready&&f.noModal&&f.animations;}
 static bool offsetValid(HoldOffset o)noexcept{return std::isfinite(o.x)&&std::isfinite(o.y)&&o.x<=0&&o.y<=0&&o.x>=-8192&&o.y>=-8192&&(o.x||o.y);}
 bool current(HoldScope s,HoldFacts f,uint64_t now)const noexcept{return p_&&p_->scope==s&&owner(f)&&now>=p_->issued&&now-p_->issued<=4000;}
public:
 void clear()noexcept{p_.reset();}
 bool arm(HoldScope s,HoldOffset o,HoldFacts f,uint64_t now){clear();if(!scopeValid(s)||!offsetValid(o)||!owner(f)||!f.localNonVisible||now>UINT64_MAX-4000)return false;p_=Pending{s,o,now};return true;}
 bool prove(HoldScope s,HoldProof q,HoldFacts f,uint64_t now){if(!current(s,f,now)||!f.localNonVisible||p_->revealed)return false;const auto scale=s.avatarSize/100.0;p_->proved=q.epoch==s.hop&&q.previous<s.hop&&q.paused&&q.identity&&q.time==0&&std::isfinite(q.x)&&std::isfinite(q.y)&&std::abs(q.x-p_->offset.x/scale)<.02&&std::abs(q.y-p_->offset.y/scale)<.02;return p_->proved;}
 bool canReveal(HoldScope s,HoldFacts f,uint64_t now)const noexcept{return current(s,f,now)&&p_->proved&&!p_->revealed&&f.localNonVisible&&f.noOtherVisibleMascot;}
 // Called only after actual accepted native DComp present (fixture synthetic
 // acceptance has same typed contract but no real HWND visibility/focus).
 bool revealed(HoldScope s,HoldFacts f,uint64_t now,bool accepted){if(!current(s,f,now)||!p_->proved||p_->revealed||!f.noOtherVisibleMascot||!accepted||(!f.fixture&&f.localNonVisible))return false;p_->revealed=true;return true;}
 bool takeRelease(HoldScope s,HoldFacts f,uint64_t now){bool ok=current(s,f,now)&&p_->proved&&p_->revealed&&f.noOtherVisibleMascot&&(!f.localNonVisible||f.fixture);clear();return ok;}
};
}