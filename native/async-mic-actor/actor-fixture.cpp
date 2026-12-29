#include "mic-bridge.hpp"
#include <cassert>
#include <atomic>
#include <iostream>
using namespace dotty_mic_host;
extern "C" int dotty_fake_emit(uint64_t,int,const uint16_t*,size_t);
extern "C" int dotty_fake_fault(unsigned);
static U16 u16(std::string_view s){U16 v;for(auto c:s)v.push_back(static_cast<unsigned char>(c));return v;}
struct FakeStore:Store {std::vector<Consent> rows;unsigned saves{},erases{};bool healthy=true;
 ReadConsent load(const ConsentKey& k)override{if(!healthy)return {};for(auto const& x:rows)if(x.key==k)return {true,x};return {true,{}};}
 bool save(const Consent& c)override{++saves;if(!healthy)return false;for(auto& x:rows)if(x.key==c.key){x=c;return true;}rows.push_back(c);return true;}
 bool erase(const ConsentKey& k)override{++erases;if(!healthy)return false;rows.erase(std::remove_if(rows.begin(),rows.end(),[&](const Consent& c){return c.key==k;}),rows.end());return true;}};
struct FixtureBackend: CRecognizerBackend {
 std::thread::id host=std::this_thread::get_id(),actor{};std::atomic<unsigned> prepares{},starts{},closes{};std::atomic<bool> emit{},fault{},delay{};
 void verify(){assert(std::this_thread::get_id()!=host);if(actor==std::thread::id{})actor=std::this_thread::get_id();assert(actor==std::this_thread::get_id());}
 int prepare(uint64_t owner,const RecognizerSpec& spec)override{verify();++prepares;if(delay)std::this_thread::sleep_for(std::chrono::milliseconds(25));return CRecognizerBackend::prepare(owner,spec);}
 int start(uint64_t owner,unsigned remaining)override{verify();++starts;return CRecognizerBackend::start(owner,remaining);}
 int poll(uint64_t owner,U16& text)override{verify();if(emit.exchange(false)){const U16 raw{32,9,72,97,108,108,111,33,160};assert(dotty_fake_emit(owner,1,raw.data(),raw.size())==0);}return CRecognizerBackend::poll(owner,text);}
 int close(uint64_t owner)override{verify();++closes;assert(dotty_fake_fault(fault?1:0)==0);return CRecognizerBackend::close(owner);}
};
static official::Binding binding(){return {11,12,13,L"fixture-account",L"DottyOfficial",L"fixture-dot-123",L"https://chatgpt.com/dots/fixture-dot-123"};}
static official::Context context(const official::Binding& b,uint64_t now){official::Context c;c.controller=b.controller;c.generation=b.generation;c.scope=b.scope;c.now=now;c.principal=b.principal;c.profile=b.profile;c.selected_id=b.selected_id;c.source=b.route;c.os=2;c.route_verified=c.profile_verified=c.no_saved_permissions=c.frame_coverage=c.enabled=true;return c;}
int main(){FakeStore store;bool started=false,sealed=false;StoreLifecycle lifecycle([&]{started=true;return true;},[&]{return started&&store.healthy;},[&](bool drained){assert(drained);sealed=true;return true;});assert(lifecycle.open()&&!lifecycle.open());FixtureBackend backend;RecognizerActor actor(backend);
 uint64_t now=100,serial=0;DictContext ctx{21,1,1,22,1,now,1,true,true,true,true,true,true,true};LocalDictStamp stamp{7,8,1,21,1,1,22,1,LocalPanel::chat};U16 text=u16("prefix suffix");bool local_current=true;
 auto current=[&](const LocalDictStamp& s)->std::optional<DictContext>{if(!local_current||s!=stamp)return std::nullopt;ctx.now=now;return ctx;};DraftMailbox mailbox([&]{return now;},current);
 auto sample=[&](){ctx.now=now;return LocalDraftSample{stamp,++serial,now,Draft{ctx,text,6}};};
 Coordinator host(store,mailbox,actor);auto b=binding();assert(host.bind(b,L"DottyLocalPreview",{1,true,true,true,1},21));const RecognizerSpec spec{u16("fixture-de"),u16("de-DE"),true};
 auto pump=[&](DictStatus goal){for(unsigned i=0;i<1000;++i){++now;if(mailbox.active())mailbox.publish(sample());auto s=host.tick();if(s==goal)return true;if(s==DictStatus::denied||s==DictStatus::unavailable||s==DictStatus::stopped||s==DictStatus::draft||s==DictStatus::quarantine||s==DictStatus::idle)return false;std::this_thread::sleep_for(std::chrono::milliseconds(1));}return false;};
 assert(!mailbox.begin(sample(),false));assert(mailbox.begin(sample(),true));assert(host.begin_dict(1,spec)==DictStatus::ask_application);const auto ticket=host.dict_owner();assert(host.resolve_dict(ticket,true,true,true)==DictStatus::pending);assert(!lifecycle.close_clean(host,actor,mailbox));assert(pump(DictStatus::wait_os)&&backend.prepares==1&&backend.starts==0);for(int i=0;i<3;++i){++now;mailbox.publish(sample());assert(host.tick()==DictStatus::pending);}ctx.os=2;assert(pump(DictStatus::listening)&&backend.starts==1);backend.emit=true;assert(pump(DictStatus::hold));assert(!mailbox.take(stamp)&&actor.owned()==ticket);
 assert(pump(DictStatus::draft)&&!actor.owned()&&backend.closes==1);auto stale=stamp;++stale.request;assert(!mailbox.take(stale));auto delivery=mailbox.take(stamp);assert(delivery&&delivery->transcript==u16("Hallo!")&&!mailbox.take(stamp));assert(text==u16("prefix suffix")); // no host UI write
 // Original avatar.js is the ONLY actual insertion party after exact reply.
 auto revised=insert_draft(text,6,delivery->transcript);assert(revised&&revised->first==u16("prefix Hallo! suffix"));wipe(delivery->transcript);
 // No late default grant while dict active, and no new capture while worker
 // owns pending prepare. Native cancel queues exact close even during prepare.
 ++stamp.request;++stamp.focus;++stamp.composer_revision;ctx.focus=stamp.focus;ctx.composer_revision=stamp.composer_revision;ctx.os=2;backend.delay=true;assert(mailbox.begin(sample(),true));assert(host.begin_dict(2,spec)==DictStatus::pending);const auto pending=host.dict_owner();assert(actor.owned()==pending);auto c=context(b,now);assert(!host.call_policy()->arm(c,1,true));auto stopped=host.stop_dictation();assert(stopped==DictStatus::pending||stopped==DictStatus::stopped);mailbox.cancel();if(stopped!=DictStatus::stopped)assert(pump(DictStatus::stopped));assert(!actor.owned()&&backend.starts==1);backend.delay=false;
 // Subsequent remembered dictation no app prompt, physical close fault causes
 // quarantine, no delivery; only explicit retry exact owner releases actor.
 ++stamp.request;++stamp.focus;++stamp.composer_revision;ctx.focus=stamp.focus;ctx.composer_revision=stamp.composer_revision;assert(mailbox.begin(sample(),true));assert(host.begin_dict(3,spec)==DictStatus::pending);assert(pump(DictStatus::listening));backend.emit=true;assert(pump(DictStatus::hold));backend.fault=true;assert(pump(DictStatus::quarantine)&&actor.owned());assert(!mailbox.take(stamp)&&!lifecycle.close_clean(host,actor,mailbox));assert(!host.call_policy()->arm(c,1,true));backend.fault=false;auto retry=host.stop_dictation();mailbox.cancel();if(retry!=DictStatus::unavailable)assert(pump(DictStatus::unavailable));assert(!actor.owned());
 // Actual host focus changes with async worker in flight; no stale delivery.
 ++stamp.request;++stamp.focus;++stamp.composer_revision;ctx.focus=stamp.focus;ctx.composer_revision=stamp.composer_revision;assert(mailbox.begin(sample(),true));assert(host.begin_dict(4,spec)==DictStatus::pending);assert(pump(DictStatus::listening));backend.emit=true;assert(pump(DictStatus::hold));ctx.focused=false;local_current=false;auto status=host.tick();assert(status==DictStatus::pending||status==DictStatus::stopped);mailbox.cancel();if(status!=DictStatus::stopped)assert(pump(DictStatus::stopped));assert(!actor.owned()&&!mailbox.take(stamp));
 // Distinct remembered official call remains separately prompted, and store
 // won't seal while call owner outstanding.
 auto cp=host.call_policy();c=context(b,now);assert(cp->arm(c,1,true));official::Event e{b.controller,b.generation,1,official::Kind::microphone,L"https://chatgpt.com",true,true,true};assert(cp->request(c,e)==official::Decision::ask);assert(cp->resolve(c,1,true,true,true)==official::Decision::allow);assert(!lifecycle.close_clean(host,actor,mailbox));const auto call_owner=cp->owner();host.stop_call();assert(host.close_call(call_owner,true,now));assert(host.drained()&&lifecycle.close_clean(host,actor,mailbox)&&sealed&&!lifecycle.close_clean(host,actor,mailbox));
 std::cout<<"OK:mic-actor distinct thread, async cancel/quarantine, one-use local transcript, explicit clean-store seal after drain\n";
}
