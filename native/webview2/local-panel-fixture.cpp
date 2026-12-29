#include "local-panel.cpp"
#include <fstream>
#include <iostream>
using namespace dotty_local;
int main(){
 winrt::init_apartment();
 LocalBoundary bridge;const wstring owner=L"immutable_owner_fixture_1234";const LocalSource local{9,LocalOrigin,LocalOrigin,true};
 assert(bridge.bind(9,owner,1));assert(!bridge.bind(10,L"other_owner_token_1234",2));
 auto init=bootstrap(owner,1);assert(init&&init->find(owner)!=wstring::npos&&init->find(L"DOTTY_LOCAL_OWNER_PLACEHOLDER")==wstring::npos);
 assert(!bootstrap(L"bad",1));assert(!bootstrap(owner,0));
 auto msg=[&](uint32_t id,wstring_view op,wstring_view args=L"{}"){
  return L"{\"v\":1,\"owner\":"+quote(owner)+L",\"generation\":1,\"id\":"+std::to_wstring(id)+L",\"op\":"+quote(op)+L",\"args\":"+wstring(args)+L"}";
 };
 assert(!bridge.receive({8,LocalOrigin,LocalOrigin,true},msg(1,L"state")));
 assert(!bridge.receive({9,LocalOrigin,LocalOrigin,false},msg(1,L"state")));
 assert(!bridge.receive({9,LocalOrigin,L"https://dotty-ui.invalid/other",true},msg(1,L"state")));
 assert(!bridge.receive({9,L"https://dotty-ui.invalid/other",LocalOrigin,true},msg(1,L"state")));
 assert(!bridge.receive(local,msg(1,L"eval",L"{\"source\":\"alert(1)\"}")));
 assert(!bridge.receive(local,msg(1,L"send",L"{\"text\":\"x\",\"mode\":\"coding\"}")));
 assert(bridge.receive(local,msg(1,L"state")));assert(!bridge.receive(local,msg(1,L"state")));
 assert(!bridge.pop({8,LocalOrigin,LocalOrigin,true}));auto q=bridge.pop(local);assert(q&&q->id==1&&q->op==LocalOp::state);
 assert(!bridge.arm(local,Permit::send,1,false));assert(bridge.arm(local,Permit::send,1,true));
 assert(!bridge.take(local,Permit::choice,2));assert(bridge.take(local,Permit::send,2));assert(!bridge.take(local,Permit::send,3));
 assert(bridge.arm(local,Permit::history,3,true));assert(!bridge.take(local,Permit::history,2003));
 assert(bridge.receive(local,msg(2,L"panel",L"{\"name\":\"history\"}")));assert(bridge.pop(local)->op==LocalOp::panel);
 assert(!bridge.receive(local,msg(3,L"panel",L"{\"name\":\"arbitrary\"}")));
 assert(!bridge.receive(local,msg(3,L"local-check",L"{\"action\":\"arbitrary\"}")));
 assert(!bridge.receive(local,msg(3,L"coding-send",L"{\"text\":\"x\",\"mode\":\"shell\"}")));
 assert(!bridge.receive(local,msg(3,L"project-folder",L"{\"path\":\"C:\\\\private\"}")));
 assert(!bridge.receive(local,msg(3,L"vision",L"{\"source\":\"desktop\"}")));
 assert(bridge.receive(local,msg(3,L"panel",L"{\"name\":\"brain\"}")));assert(bridge.pop(local)->op==LocalOp::panel);
 assert(bridge.receive(local,msg(4,L"brain-state")));assert(bridge.pop(local)->op==LocalOp::brain_state);
 assert(bridge.receive(local,msg(5,L"local-check",L"{\"action\":\"check\"}")));assert(bridge.pop(local)->op==LocalOp::local_check);
 assert(!bridge.arm(local,Permit::vision,100,false));assert(bridge.arm(local,Permit::vision,100,true));assert(bridge.take(local,Permit::vision,101));assert(!bridge.take(local,Permit::vision,102));
 bridge.invalidate();assert(!bridge.receive(local,msg(3,L"state")));assert(bridge.bind(9,L"second_owner_fixture_1234",2));assert(!bridge.receive(local,msg(3,L"state")));
 std::ifstream in("synthetic-state.json",std::ios::binary);assert(in);std::string seed((std::istreambuf_iterator<char>(in)),{});
 PanelState state(wstring(to_hstring(seed)));assert(state.panel()==L"chat");
 assert(state.save_cosmetic(JsonObject::Parse(L"{\"theme\":\"mint\",\"size\":90}")));
 assert(state.snapshot().GetNamedObject(L"preferences").GetNamedString(L"theme")==L"mint");
 assert(!state.save_cosmetic(JsonObject::Parse(L"{\"theme\":\"rose\",\"micApproved\":true}")));
 assert(state.snapshot().GetNamedObject(L"preferences").GetNamedString(L"theme")==L"mint");
 assert(!state.save_cosmetic(JsonObject::Parse(L"{\"startup\":true}")));
 assert(!state.save_cosmetic(JsonObject::Parse(L"{\"size\":1000}")));
 auto p=state.fixture_project();assert(p.find(L"read-only")!=wstring::npos);
 assert(state.save_cosmetic(JsonObject::Parse(L"{\"language\":\"de\"}")));
 assert(state.locale()==L"de"&&wstring(state.snapshot().GetNamedString(L"folder")).find(L"kein Dateizugriff")!=wstring::npos);
 std::ifstream pin("synthetic-presets.json",std::ios::binary);assert(pin);std::string bytes((std::istreambuf_iterator<char>(pin)),{});
 auto presets=JsonObject::Parse(to_hstring(bytes));auto brain=state.brain(presets);assert(brain.GetNamedObject(L"presets").GetNamedObject(L"hal").GetNamedString(L"name")==L"HAL \u2013 ruhig & direkt");
 assert(state.save_cosmetic(JsonObject::Parse(L"{\"language\":\"en\"}")));
 assert(state.brain(presets).GetNamedObject(L"presets").GetNamedObject(L"hal").GetNamedString(L"name")==L"HAL \u2013 calm & direct");
 std::cout<<"Bounded local owner/source/generation/gesture/IPC and atomic cosmetic state fixture passed.\n";
}
