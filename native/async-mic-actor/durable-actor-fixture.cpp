#include "mic-bridge.hpp"
#include "durable-consent.hpp"
#include <cassert>
#include <filesystem>
#include <atomic>
#include <iostream>
using namespace dotty_mic_host;
using dotty_mic_storage::DurableStore;using dotty_mic_storage::Health;
extern "C" int dotty_fake_emit(uint64_t,int,const uint16_t*,size_t);
extern "C" int dotty_fake_fault(unsigned);
static U16 u16(std::string_view s){U16 v;for(auto c:s)v.push_back(static_cast<unsigned char>(c));return v;}
struct FakeBackend:CRecognizerBackend{std::thread::id host=std::this_thread::get_id();std::atomic<bool> emit{};int prepare(uint64_t owner,const RecognizerSpec& spec)override{assert(std::this_thread::get_id()!=host);return CRecognizerBackend::prepare(owner,spec);}int poll(uint64_t owner,U16& text)override{assert(std::this_thread::get_id()!=host);if(emit.exchange(false)){const auto x=u16("Hallo!");assert(dotty_fake_emit(owner,1,x.data(),x.size())==0);}return CRecognizerBackend::poll(owner,text);}};
static official::Binding binding(){return {11,12,13,L"fixture-account",L"DottyOfficial",L"fixture-dot-123",L"https://chatgpt.com/dots/fixture-dot-123"};}
static official::Context context(const official::Binding& b,uint64_t now){official::Context c;c.controller=b.controller;c.generation=b.generation;c.scope=b.scope;c.now=now;c.principal=b.principal;c.profile=b.profile;c.selected_id=b.selected_id;c.source=b.route;c.os=2;c.route_verified=c.profile_verified=c.no_saved_permissions=c.frame_coverage=c.enabled=true;return c;}
static std::filesystem::path anchor(){wchar_t b[32768]{};auto n=GetModuleFileNameW(nullptr,b,32768);assert(n&&n<32768);auto dir=std::filesystem::path(std::wstring(b,n)).parent_path();auto p=dir/(L"synthetic-consent-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64()));assert(std::filesystem::create_directory(p));return p;}
int main(){const auto p=anchor();const auto b=binding();const ConsentKey call_key{1,b.principal,b.profile,b.selected_id},dict_key{2,b.principal,L"DottyLocalPreview",b.selected_id};const RecognizerSpec spec{u16("fixture-de"),u16("de-DE"),true};
 // Actual protected DPAPI+ACL journal on synthetic isolated anchor only.
 // Exact trusted coordinator is the sole consent authorizer in this test.
 for(unsigned session=0;session<2;++session){DurableStore store(p.wstring(),true);assert(store.health()==Health::active&&!store.crash_recovered());StoreLifecycle life([&]{return store.health()==Health::active;},[&]{return store.healthy();},[&](bool drained){return store.close_clean(drained);});assert(life.open());
  FakeBackend backend;RecognizerActor actor(backend);uint64_t clock=100,serial=0;DictContext ctx{21,1,1,22,1,clock,2,true,true,true,true,true,true,true};LocalDictStamp stamp{7,8,1,21,1,1,22,1,LocalPanel::chat};DraftMailbox mailbox([&]{return clock;},[&](const LocalDictStamp& s)->std::optional<DictContext>{return s==stamp?std::optional<DictContext>{ctx}:std::nullopt;});
  Coordinator host(store,mailbox,actor);assert(host.bind(b,L"DottyLocalPreview",{1,true,true,true,1},21));auto policy=host.call_policy();assert(policy->remembered()==(session==1)&&host.remembered_dict()==(session==1));
  auto c=context(b,clock);assert(policy->arm(c,1,true));official::Event e{b.controller,b.generation,1,official::Kind::microphone,L"https://chatgpt.com",true,true,true};const auto decision=policy->request(c,e);
  if(!session){assert(decision==official::Decision::ask);assert(policy->resolve(c,1,true,true,true)==official::Decision::allow);assert(store.load(call_key).value&&!store.load(dict_key).value);}else assert(decision==official::Decision::allow);
  assert(!life.close_clean(host,actor,mailbox));const auto call_owner=policy->owner();host.stop_call();assert(host.close_call(call_owner,true,clock));
  auto sample=[&](){ctx.now=clock;return LocalDraftSample{stamp,++serial,clock,Draft{ctx,u16("prefix suffix"),6}};};assert(mailbox.begin(sample(),true));auto begin=host.begin_dict(1,spec);
  if(!session){assert(begin==DictStatus::ask_application);assert(host.resolve_dict(host.dict_owner(),true,true,true)==DictStatus::pending);}else assert(begin==DictStatus::pending);
  assert(store.load(call_key).value&&store.load(dict_key).value&&!life.close_clean(host,actor,mailbox));
  auto pump=[&](DictStatus goal){for(unsigned i=0;i<1000;++i){++clock;if(mailbox.active())mailbox.publish(sample());auto s=host.tick();if(s==goal)return true;if(s==DictStatus::unavailable||s==DictStatus::stopped||s==DictStatus::denied||s==DictStatus::quarantine||s==DictStatus::idle)return false;std::this_thread::sleep_for(std::chrono::milliseconds(1));}return false;};assert(pump(DictStatus::listening));backend.emit=true;assert(pump(DictStatus::hold));assert(!life.close_clean(host,actor,mailbox));assert(pump(DictStatus::draft));auto d=mailbox.take(stamp);assert(d&&d->transcript==u16("Hallo!"));wipe(d->transcript);
  if(session){assert(host.revise({2,false,true,true,1}));assert(!store.load(call_key).value&&!store.load(dict_key).value);}
  assert(host.drained()&&life.close_clean(host,actor,mailbox)&&store.health()==Health::closed);
 }
 {DurableStore store(p.wstring(),true);assert(store.health()==Health::active&&!store.crash_recovered()&&!store.load(call_key).value&&!store.load(dict_key).value);assert(store.close_clean(true));}
 std::cout<<"OK:durable-actor exact independent consent, clean drained reopen no reprompt, settings revoke persists, synthetic namespace only\n";
}
