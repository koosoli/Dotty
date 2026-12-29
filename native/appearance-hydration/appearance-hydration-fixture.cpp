#include "native-idle-readback.hpp" // compile-only actual owned window adapter; never invoked
#include <cassert>
#include <iostream>
#include <thread>
using namespace dotty_appearance;
int main(){winrt::init_apartment(winrt::apartment_type::multi_threaded);assert(blood_thread_enter()==0);{
 int tests=0;auto verify=[&](bool ok){assert(ok);++tests;std::cerr<<"check "<<tests<<"\n";};auto seed=JsonObject::Parse(L"{\"name\":\"Synthetic\",\"size\":125,\"theme\":\"mint\",\"language\":\"de\",\"url\":\"https://evil.invalid\",\"micApproved\":true}");
 dotty_preview::CosmeticSettings c(seed);auto exact=c.exposed();Hydration h(77);Scope one{77,1,1,0};
 verify(!h.begin(one,exact,false));auto bad=JsonObject::Parse(exact.Stringify());bad.Insert(L"micApproved",winrt::Windows::Data::Json::JsonValue::CreateBooleanValue(true));verify(!h.begin(one,bad,true));
 bad=JsonObject::Parse(exact.Stringify());bad.Insert(L"size",winrt::Windows::Data::Json::JsonValue::CreateStringValue(L"125"));verify(!h.begin(one,bad,true));
 verify(h.begin(one,exact,true)&&h.verified_count(77)==0&&h.loaded(77));
 for(auto f:Fields){verify(h.status(77,f.key)==State::pending);Observation o{one,Text(f.key),f.kind,exact.GetNamedValue(hstring(f.key)),false,true,true};verify(!h.observe(o));o.actual_owner_effect=true;o.exact_visible_surface=false;verify(!h.observe(o));o.exact_visible_surface=true;
  verify(h.observe(o)==!f.exact_route_required);}
 size_t local=std::count_if(Fields.begin(),Fields.end(),[](Field f){return !f.exact_route_required;});verify(h.verified_count(77)==local);
 Scope connected{77,1,1,1};verify(h.change_scope(connected)&&h.verified_count(77)==local);
 for(auto f:Fields)if(f.exact_route_required){Observation o{connected,Text(f.key),f.kind,exact.GetNamedValue(hstring(f.key)),true,true,false};verify(!h.observe(o));o.exact_verified_route=true;verify(h.observe(o));}
 verify(h.verified_count(77)==Fields.size());Scope switched{77,1,1,2};verify(h.change_scope(switched)&&h.verified_count(77)==local);
 Observation wrong{connected,L"theme",EffectKind::native_visual,exact.GetNamedValue(L"theme"),true,true,true};verify(!h.observe(wrong));wrong.scope=switched;wrong.kind=EffectKind::local_panel_bounds;verify(!h.observe(wrong));wrong.kind=EffectKind::native_visual;wrong.value=winrt::Windows::Data::Json::JsonValue::CreateStringValue(L"rose");verify(!h.observe(wrong)&&h.status(77,L"theme")==State::failed);
 wrong.value=exact.GetNamedValue(L"theme");verify(h.observe(wrong)&&h.status(77,L"theme")==State::verified);
 bool other_rejected=false;std::thread t([&]{other_rejected=!h.observe(wrong)&&!h.loaded(77);});t.join();verify(other_rejected);
 Scope revised{77,2,2,2};verify(!h.change_scope(revised)&&!h.loaded(77)&&!h.begin(one,exact,true));verify(h.begin(revised,exact,true)&&h.verified_count(77)==0);h.invalidate(77);verify(!h.loaded(77));
 std::cout<<"PASS: "<<tests<<" owner-scoped appearance hydration effect-evidence checks (synthetic observations only)\n";}blood_thread_leave();winrt::uninit_apartment();}
