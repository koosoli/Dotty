#include "direct-appearance-review.hpp"
#include "preview-settings-service.hpp"
#include <cassert>
#include <filesystem>
#include <iostream>
namespace fs=std::filesystem;
// Test-only factory appears only in prior disposable combined-service build.
// Real publish into synthetic app-owned scratch; injected unknown receipt.
namespace dotty_preview_storage {
decltype(PrivateApi::publish) actual_publish=nullptr;bool uncertain=false;
uint32_t inject_publish(uint64_t a,const uint16_t*b,size_t c,const uint8_t*d,size_t e,uint64_t f,const uint8_t*g,size_t h,uint64_t i,uint64_t j,const uint8_t*k,size_t l,uint32_t m){auto code=actual_publish(a,b,c,d,e,f,g,h,i,j,k,l,m);return !code&&uncertain?9:code;}
PrivateApi fixture_private_api(){auto api=dotty_static_settings::private_api();actual_publish=api.publish;api.publish=&inject_publish;return api;}
}
using namespace dotty_direct_appearance;using namespace dotty_manual;using dotty_preview_storage::PreviewSettingsService;using dotty_preview_storage::StoreState;
std::wstring exe_dir(){wchar_t b[32768]{};auto n=GetModuleFileNameW(nullptr,b,32768);assert(n&&n<32768);std::wstring s(b,n);s.resize(s.find_last_of(L"\\/"));return s;}
int main(){winrt::init_apartment(winrt::apartment_type::multi_threaded);assert(blood_thread_enter()==0);{
 auto base=fs::path(exe_dir())/"direct-fixtures";assert(fs::create_directory(base));auto parent=base/"trusted-anchor";assert(fs::create_directory(parent));
 uint64_t owner=77,now=100;int tests=0;auto verify=[&](bool ok){assert(ok);++tests;};auto seed=JsonObject::Parse(L"{\"size\":75,\"theme\":\"lilac\",\"name\":\"Synthetic\"}");
 PreviewSettingsService store(parent.wstring(),owner,now++,[](std::wstring_view){return false;},seed,true,false);
 verify(store.storage_state()==StoreState::ready&&!store.rolling_retention(owner)&&store.generations(owner)->generations.size()==1);
 Scope scope{1,1,1,1,4,0,Kind::save};Admission admitted{true,true,true,true,true};Rect rect{10,10,110,40};POINT point{50,20};Gate gate;
 auto gesture=[&](Scope s=Scope{},Admission a=Admission{}){if(!s.session)s=scope;if(!a.current)a=admitted;auto t=now++;return gate.pointer_down(s,a,rect,point,t)&&gate.pointer_up(s,a,rect,point,now++);};
 auto shown=[&](){auto o=store.cosmetics(owner);o.Insert(L"micApproved",winrt::Windows::Data::Json::JsonValue::CreateBooleanValue(false));o.Insert(L"rememberMic",winrt::Windows::Data::Json::JsonValue::CreateBooleanValue(false));o.Insert(L"startup",winrt::Windows::Data::Json::JsonValue::CreateBooleanValue(false));return o;};
 auto current=[&](){return CosmeticSettings(store.cosmetics(owner));};
 auto try_review=[&](Intent intent,Scope s,Admission a,Gesture g,std::optional<POINT> p,Mode mode,JsonObject raw,JsonObject displayed){return review(gate,intent,s,a,g,p,now++,mode,raw,displayed,current());};
 auto req=JsonObject::Parse(L"{\"size\":100,\"theme\":\"mint\"}");Intent durable{scope,Mode::durable,false};
 verify(!try_review(durable,scope,admitted,Gesture::click,point,Mode::durable,req,shown()));
 verify(!gate.pointer_down(scope,admitted,rect,{1,1},now++));verify(!gate.pointer_up(scope,admitted,rect,point,now++));
 auto injected=admitted;injected.hardware=false;verify(!gate.pointer_down(scope,injected,rect,point,now++));auto fixture=admitted;fixture.notFixture=false;verify(!gate.pointer_down(scope,fixture,rect,point,now++));
 verify(!gate.enter(scope,admitted,true,now++));auto zero=scope;zero.settings=0;verify(!gate.pointer_down(zero,admitted,rect,point,now++));
 verify(gate.pointer_down(scope,admitted,rect,point,now++));Rect relocated{11,10,111,40};verify(!gate.pointer_up(scope,admitted,relocated,point,now++));verify(!try_review(durable,scope,admitted,Gesture::click,point,Mode::durable,req,shown()));
 verify(gesture());auto stale=scope;stale.settings++;verify(!try_review(durable,stale,admitted,Gesture::click,point,Mode::durable,req,shown()));verify(!try_review(durable,scope,admitted,Gesture::click,point,Mode::durable,req,shown()));
 verify(gesture());auto notcurrent=admitted;notcurrent.current=false;verify(!try_review(durable,scope,notcurrent,Gesture::click,point,Mode::durable,req,shown()));
 verify(gesture());auto wrong_intent=durable;wrong_intent.scope.focus++;verify(!try_review(wrong_intent,scope,admitted,Gesture::click,point,Mode::durable,req,shown()));verify(!try_review(durable,scope,admitted,Gesture::click,point,Mode::durable,req,shown()));
 verify(gesture());verify(!try_review(durable,scope,admitted,Gesture::click,POINT{point.x+3,point.y},Mode::durable,req,shown()));
 verify(gesture());now+=801;verify(!try_review(durable,scope,admitted,Gesture::click,point,Mode::durable,req,shown()));
 verify(gesture());verify(!try_review(durable,scope,admitted,Gesture::click,point,Mode::session_explicit,req,shown()));
 verify(gesture());Intent session{scope,Mode::session_explicit,false};verify(!try_review(session,scope,admitted,Gesture::click,point,Mode::durable,req,shown()));
 verify(gesture());verify(!try_review(durable,scope,admitted,Gesture::click,point,Mode::blocked,req,shown()));
 auto send=scope;send.kind=Kind::send;verify(gesture(send));Intent wrong_kind{send,Mode::durable,false};verify(!try_review(wrong_kind,send,admitted,Gesture::click,point,Mode::durable,req,shown()));
 for(auto invalid:{L"{\"size\":\"100\"}",L"{\"size\":100.5}",L"{\"size\":151}",L"{\"theme\":\"blue\"}",L"{\"name\":null}",L"{\"language\":[]}",L"{\"animations\":1}",L"{\"name\":\"OK\",\"micApproved\":true}",L"{\"name\":\"OK\",\"rememberMic\":true}",L"{\"name\":\"OK\",\"startup\":true}",L"{\"name\":\"OK\",\"url\":\"https://evil.invalid\"}",L"{\"name\":\"OK\",\"brainText\":\"fake\"}",L"{\"name\":\"OK\",\"outputRoot\":\"fake\"}",L"{\"name\":\"OK\",\"unknown\":true}"}){
  verify(gesture());auto raw=JsonObject::Parse(invalid);verify(!try_review(durable,scope,admitted,Gesture::click,point,Mode::durable,raw,shown()));verify(!try_review(durable,scope,admitted,Gesture::click,point,Mode::durable,req,shown()));}
 auto bad_display=shown();bad_display.Insert(L"theme",winrt::Windows::Data::Json::JsonValue::CreateStringValue(L"rose"));verify(gesture());verify(!try_review(durable,scope,admitted,Gesture::click,point,Mode::durable,req,bad_display));
 verify(store.generations(owner)->generations.size()==1&&store.cosmetics(owner).GetNamedNumber(L"size")==75);
 // No persistent authority from explicitly session-only Save plan.
 verify(gesture());auto s=try_review(session,scope,admitted,Gesture::click,point,Mode::session_explicit,req,shown());verify(s&&s->mode==Mode::session_explicit&&!s->retain_latest_three&&store.generations(owner)->generations.size()==1);
 // Trusted direct gesture normal form, includes disabled unchanged mic/startup.
 auto raw=JsonObject::Parse(L"{\"size\":100,\"theme\":\"mint\",\"micApproved\":false,\"startup\":false}");
 verify(gesture());auto plan=try_review(durable,scope,admitted,Gesture::click,point,Mode::durable,raw,shown());verify(plan&&plan->changed&&plan->exact_request.Size()==2&&plan->candidate.Size()==23&&!plan->retain_latest_three);
 auto t=store.apply_cosmetics(owner,now++,plan->exact_request,store.cosmetics(owner),true);verify(t.transition.persisted&&store.cosmetics(owner).GetNamedNumber(L"size")==100&&!store.rolling_retention(owner)&&store.generations(owner)->generations.size()==2);scope.settings++;durable.scope=scope;
 verify(gesture());auto no_change=try_review(durable,scope,admitted,Gesture::click,point,Mode::durable,JsonObject::Parse(L"{\"size\":100,\"theme\":\"mint\"}"),shown());verify(no_change&&!no_change->changed&&store.generations(owner)->generations.size()==2); // host skips no-op write
 // A further save without explicit retention doesn't silently enable prune.
 verify(gesture());plan=try_review(durable,scope,admitted,Gesture::click,point,Mode::durable,JsonObject::Parse(L"{\"size\":101}"),shown());verify(plan&&!plan->retain_latest_three);verify(store.apply_cosmetics(owner,now++,plan->exact_request,store.cosmetics(owner),true).transition.persisted&&store.generations(owner)->generations.size()==3&&!store.rolling_retention(owner));scope.settings++;durable.scope=scope;
 // Inline disclosure at exact Save is explicit new latest-three policy.
 durable.retention_disclosed=true;verify(gesture());plan=try_review(durable,scope,admitted,Gesture::click,point,Mode::durable,JsonObject::Parse(L"{\"size\":102}"),shown());verify(plan&&plan->retain_latest_three&&store.set_rolling_retention(owner,true,true));verify(store.apply_cosmetics(owner,now++,plan->exact_request,store.cosmetics(owner),true).transition.persisted&&store.generations(owner)->generations.size()==3);scope.settings++;durable.scope=scope;
 // Actual synthetic file commit with uncertain receipt: direct click cannot
 // retry/fall back session or prune. Context invalidation doesn't clear latch.
 verify(gesture());plan=try_review(durable,scope,admitted,Gesture::click,point,Mode::durable,JsonObject::Parse(L"{\"size\":103}"),shown());verify(bool(plan));dotty_preview_storage::uncertain=true;t=store.apply_cosmetics(owner,now++,plan->exact_request,store.cosmetics(owner),true);dotty_preview_storage::uncertain=false;
 verify(t.transition.uncertain&&!t.transition.persisted&&store.write_uncertain(owner)&&store.storage_state()==StoreState::blocked&&store.generations(owner)->generations.size()==4);
 verify(gesture());verify(!try_review(durable,scope,admitted,Gesture::click,point,Mode::blocked,req,shown()));verify(!store.apply_cosmetics(owner,now++,req,store.cosmetics(owner),true).transition.persisted);verify(store.context_changed(owner,now++).transition.changed&&store.storage_state()==StoreState::blocked&&store.generations(owner)->generations.size()==4);
 store.close(owner,now++);
 std::cout<<"PASS: "<<tests<<" native manual direct appearance gesture + strict raw review + actual synthetic persistence/uncertainty checks\n";
}blood_thread_leave();winrt::uninit_apartment();}
