#pragma once
#include "manual-gesture.hpp"
#include <array>
#include <string>
#include <string_view>
#include <vector>
#include <algorithm>
namespace dotty_receive_intent {
enum class Panel:uint8_t{other,chat,reply,peek};
enum class Kind:uint8_t{none,history,choice};
struct Scope{uint64_t session{},layout{},revision{};uint32_t localGen{},remoteGen{},sequence{};Panel panel=Panel::other;friend bool operator==(Scope const&,Scope const&)=default;};
struct SourceChoice{std::wstring label;dotty_manual::Rect rect;};
struct SourcePlan{uint32_t sequence{};uint64_t revision{};std::optional<dotty_manual::Rect> history;std::vector<SourceChoice> choices;};
struct OrdinaryCard{std::wstring id;std::vector<std::wstring> labels;bool ordinary=false,selected=false;};
struct Target{Kind kind=Kind::none;std::wstring id,label;dotty_manual::Rect rect{};friend bool operator==(Target const&,Target const&)=default;};
struct Plan{Scope scope;std::array<Target,9> target{};unsigned count{};};
inline bool valid_scope(Scope const& s){return s.session&&s.layout&&s.revision&&s.revision<9007199254740991ull&&s.localGen&&s.remoteGen&&s.panel!=Panel::other;}
inline bool bounded(std::wstring_view s,size_t max){return !s.empty()&&s.size()<=max&&std::none_of(s.begin(),s.end(),[](wchar_t c){return c<32||(c>=127&&c<=159)||(c>=0x202a&&c<=0x202e)||(c>=0x2066&&c<=0x2069);});}
inline bool valid_rect(dotty_manual::Rect r){return r.left>=0&&r.top>=0&&r.right>r.left&&r.bottom>r.top&&r.right<=32768&&r.bottom<=32768;}
// Source plan is an observation of exact closed local source DOM only. Never
// accept card identity from the DOM or user request; compare all visible labels
// and actual applied view revision with the trusted typed host card.
inline std::optional<Plan> build(Scope s,SourcePlan const& source,std::optional<OrdinaryCard> const& card){
 if(!valid_scope(s)||s.sequence!=source.sequence||s.revision!=source.revision)return{};
 Plan p{s};
 if(source.history&&(s.panel==Panel::chat||s.panel==Panel::reply)&&valid_rect(*source.history))p.target[p.count++]={Kind::history,L"",L"",*source.history};
 if(!card||!card->ordinary||card->selected||!bounded(card->id,512)||card->labels.size()<2||card->labels.size()>8||source.choices.size()!=card->labels.size())return p;
 for(size_t i=0;i<card->labels.size();++i){
  auto const& label=card->labels[i];auto const& observed=source.choices[i];
  if(!bounded(label,160)||label!=observed.label||!valid_rect(observed.rect)||std::count(card->labels.begin(),card->labels.end(),label)!=1)return p;
 }
 for(size_t i=0;i<card->labels.size();++i)p.target[p.count++]={Kind::choice,card->id,card->labels[i],source.choices[i].rect};
 return p;
}
inline bool eligible(Plan const& p,dotty_manual::Admission a){return valid_scope(p.scope)&&p.count<=p.target.size()&&a.current&&a.visible&&a.hardware&&a.notFixture&&a.safeOperation;}
inline std::optional<Target> hit(Plan const& p,POINT point){std::optional<Target> result;if(p.count>p.target.size())return{};for(unsigned i=0;i<p.count;i++)if(p.target[i].rect.hit(point)){if(result)return{};result=p.target[i];}return result;}
class Gate{
 struct Record{Scope scope;Target target;POINT point;uint64_t time;};std::optional<Record> down_,lease_;
 static bool elapsed(uint64_t a,uint64_t b,uint64_t limit){return b>=a&&b-a<=limit;}
 public:
 void clear(){down_.reset();lease_.reset();}
 bool pointer_down(Plan const& p,dotty_manual::Admission a,POINT point,uint64_t now){clear();if(!eligible(p,a))return false;auto t=hit(p,point);if(!t)return false;down_=Record{p.scope,*t,point,now};return true;}
 bool pointer_up(Plan const& p,dotty_manual::Admission a,POINT point,uint64_t now){auto d=down_;clear();if(!d||d->scope!=p.scope||!eligible(p,a)||!elapsed(d->time,now,1200))return false;auto t=hit(p,point);if(!t||d->target!=*t)return false;lease_=Record{p.scope,*t,point,now};return true;}
 bool take(Plan const& p,dotty_manual::Admission a,Kind kind,std::wstring_view id,std::wstring_view label,POINT point,uint64_t now){
  auto l=lease_;clear();if(!l||l->scope!=p.scope||!eligible(p,a)||!elapsed(l->time,now,800)||l->target.kind!=kind||l->target.id!=id||l->target.label!=label||std::abs(double(point.x)-l->point.x)>2||std::abs(double(point.y)-l->point.y)>2)return false;
  auto t=hit(p,point);return t&&*t==l->target;
 }
};
}
