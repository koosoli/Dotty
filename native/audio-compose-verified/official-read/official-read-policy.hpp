#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
namespace dotty_official_read {
// Private trusted native owner facts. No renderer IPC, arbitrary JS or account
// credentials. Exact current official selected controller/route and latest row
// must be independently verified by current coordinator snapshot before action.
struct Lease{uint64_t ticket{},revision{},controller{};uint32_t generation{},sequence{},mode{};uint64_t gesture{};std::wstring message;friend bool operator==(Lease const&,Lease const&)=default;};
struct Context{uint64_t controller{},revision{},now{};uint32_t generation{},sequence{};std::wstring selected,source,message;bool exact_route{},profile_verified{},ready{},latest{},busy{},calling{},hidden{},automatic{},manual_gesture_verified{},no_other_action{};};
inline bool safe(std::wstring_view s,size_t cap){if(s.empty()||s.size()>cap)return false;for(auto c:s)if(c<32||c==127||c==0)return false;return true;}
inline bool current(Lease const& l,Context const& c){return l.ticket&&l.revision&&l.controller&&l.generation&&l.sequence&&l.mode<=1&&safe(l.message,512)&&c.controller==l.controller&&c.revision==l.revision&&c.generation==l.generation&&c.sequence==l.sequence&&c.message==l.message&&safe(c.selected,512)&&safe(c.source,550)&&c.exact_route&&c.profile_verified&&c.ready&&c.latest&&!c.busy&&!c.calling&&c.no_other_action&&(l.mode==0?c.automatic&&l.gesture==0:c.manual_gesture_verified&&l.gesture!=0);}
enum class Operation{direct,menu_open,menu_read,menu_close};
struct Command{Operation op;Lease lease;std::wstring menu;uint64_t serial{};};
enum class Outcome{pending,unavailable,invoked,unknown,closed};
enum class Result{no_action,action,menu_id,unknown};
// One native lease at a time. Direct false (exact known no-click) is the ONLY
// fallback permission. Unknown/timeout/cancel never retry. Menu open/read/close
// all scoped by exact original row + owned aria-controls menu ID. A successful
// click is not audible completion. Retain ownership until separately verified
// actual playback stopped or exact controller closed.
class Machine{
 enum class Stage{idle,direct,menu_open,menu_wait,menu_read,menu_close,invoked,unknown,closed};
 Stage stage_=Stage::idle;std::optional<Lease> l_;std::optional<Command> pending_;std::wstring menu_;uint64_t serial_{},deadline_{},ready_at_{},last_time_{};bool cancelling_{},clicked_{};
 Outcome close_known(){stage_=Stage::closed;pending_.reset();menu_.clear();return Outcome::unavailable;}
 Outcome unknown(){stage_=Stage::unknown;pending_.reset();return Outcome::unknown;}
 std::optional<Command> issue(Operation op){if(!l_||pending_||serial_==UINT64_MAX)return {};pending_=Command{op,*l_,menu_,++serial_};return pending_;}
public:
 bool begin(Lease l,Context const& c){if(l_||!current(l,c)||c.now>UINT64_MAX-10000)return false;l_=std::move(l);last_time_=c.now;deadline_=c.now+10000;stage_=Stage::direct;cancelling_=clicked_=false;return true;}
 bool owned()const{return l_.has_value();}bool clicked()const{return clicked_;}
 std::optional<Command> next(Context const& c){if(!l_||pending_||stage_==Stage::invoked||stage_==Stage::unknown||stage_==Stage::closed)return {};
  if(c.now<last_time_||c.now>=deadline_||!current(*l_,c)){if((stage_==Stage::direct&&serial_==0||stage_==Stage::menu_open)&&!clicked_)close_known();else unknown();return {};}last_time_=c.now;
  if(stage_==Stage::direct)return issue(Operation::direct);if(stage_==Stage::menu_open)return issue(Operation::menu_open);if(stage_==Stage::menu_wait){if(c.now<ready_at_)return {};stage_=cancelling_?Stage::menu_close:Stage::menu_read;}
  if(stage_==Stage::menu_read)return issue(Operation::menu_read);if(stage_==Stage::menu_close){if(c.now<ready_at_)return {};return issue(Operation::menu_close);}return {};}
 Outcome complete(Command const& stamp,Result result,std::wstring returned_menu,Context const& c){if(!pending_||!l_||pending_->serial!=stamp.serial||pending_->op!=stamp.op||pending_->lease!=stamp.lease||pending_->menu!=stamp.menu)return Outcome::pending;
  const auto op=pending_->op;pending_.reset();if(!current(*l_,c)||c.now<last_time_||c.now>=deadline_||result==Result::unknown)return unknown();last_time_=c.now;
  if(op==Operation::direct){if(result==Result::action){clicked_=true;stage_=Stage::invoked;return Outcome::invoked;}if(result!=Result::no_action)return unknown();if(cancelling_||!c.hidden)return close_known();stage_=Stage::menu_open;return Outcome::pending;}
  if(op==Operation::menu_open){if(result==Result::no_action)return close_known();if(result!=Result::menu_id||!safe(returned_menu,256)||c.now>UINT64_MAX-350)return unknown();menu_=std::move(returned_menu);ready_at_=c.now+350;stage_=cancelling_?Stage::menu_close:Stage::menu_wait;return Outcome::pending;}
  if(op==Operation::menu_read){if(result==Result::action){clicked_=true;menu_.clear();stage_=Stage::invoked;return Outcome::invoked;}if(result!=Result::no_action)return unknown();stage_=Stage::menu_close;return Outcome::pending;}
  if(op==Operation::menu_close){if(result==Result::action)return close_known();return unknown();}return unknown();}
 Outcome cancel(){if(!l_)return Outcome::closed;cancelling_=true;if(pending_)return Outcome::pending;if(stage_==Stage::direct||stage_==Stage::menu_open)return close_known();if(stage_==Stage::menu_wait||stage_==Stage::menu_read){stage_=Stage::menu_close;return Outcome::pending;}if(stage_==Stage::invoked||stage_==Stage::unknown)return Outcome::unknown;return stage_==Stage::closed?Outcome::unavailable:Outcome::pending;}
 // Called after exact native owner confirms no click occurred (known unavailable),
 // exact actual playback ended/stopped, or original controller truly closed.
 // No success from DOM click return alone. A stale/other controller cannot settle.
 bool settle(Lease const& exact,bool verified_actual_stop_or_controller_close){if(!l_||*l_!=exact||pending_)return false;if(stage_!=Stage::closed&&!verified_actual_stop_or_controller_close)return false;
  l_.reset();menu_.clear();stage_=Stage::idle;serial_=deadline_=ready_at_=last_time_=0;cancelling_=clicked_=false;return true;}
 // Exact owner proved controller physically closed while operation in flight.
 bool controller_closed(uint64_t controller,uint32_t generation){if(!l_||l_->controller!=controller||l_->generation!=generation)return false;pending_.reset();stage_=Stage::closed;return settle(*l_,true);}
};
}
