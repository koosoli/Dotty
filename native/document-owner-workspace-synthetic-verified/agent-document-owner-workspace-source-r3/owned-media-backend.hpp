#pragma once
// Include after local-panel.cpp/private-local-services.hpp. Static functions
// link from the existing single app root adapter TU; no duplicate DLL/runtime.
#include "selected-file-reader.cpp"
#include <type_traits>
namespace dotty_owned_media {
namespace att=dotty_attachment;namespace exp=dotty_export_host;namespace batch=dotty_batch;
using dotty_private_services::PickerResult;
extern "C" {
 std::remove_pointer_t<decltype(batch::AtomicApi::open)> dotty_os_open_base;
 std::remove_pointer_t<decltype(batch::AtomicApi::close)> dotty_os_close_base;
 std::remove_pointer_t<decltype(batch::AtomicApi::identity)> dotty_os_base_identity;
 std::remove_pointer_t<decltype(batch::AtomicApi::default_probe)> dotty_os_default_probe;
 std::remove_pointer_t<decltype(batch::AtomicApi::default_create)> dotty_os_default_create;
 std::remove_pointer_t<decltype(batch::AtomicApi::output_probe)> dotty_os_output_probe;
 std::remove_pointer_t<decltype(batch::AtomicApi::output_create)> dotty_os_output_create;
 std::remove_pointer_t<decltype(batch::AtomicApi::publish)> dotty_os_publish_bound;
 uint64_t dotty_win_pick(uint64_t,uint32_t,uint32_t,uint32_t,const uint16_t*,size_t,uint8_t*,size_t);
}
inline batch::AtomicApi atomic_api(){return {&dotty_os_open_base,&dotty_os_close_base,&dotty_os_base_identity,&dotty_os_default_probe,&dotty_os_default_create,&dotty_os_output_probe,&dotty_os_output_create,&dotty_os_publish_bound};}
inline batch::HostApi service_api(){return {{&dotty_service_init,&dotty_service_prepare,&dotty_service_approve,&dotty_service_revise,&dotty_service_tick,&dotty_service_reset_root},&dotty_service_close,&blood_last_trap_code};}
inline bool wire(uint32_t purpose,std::span<const uint8_t> bytes){return !bytes.empty()&&bytes.size()<=att::MaxWire&&dotty_attachment_picker_wire(purpose,bytes.data(),bytes.size())==1&&blood_last_trap_code()==0;}
inline std::unique_ptr<att::Host> make_attachment(att::View view,uint64_t now,att::ReadView read_view){if(!att::eligible(view))return {};try{return std::make_unique<att::Host>(view,now,std::move(read_view),wire,att::windows_selected::probe,att::windows_selected::read_png);}catch(...){return {};}}
inline std::unique_ptr<exp::Host> make_export(exp::View view,uint64_t now,uint64_t root_mode,std::wstring root,exp::ReadView read_view,exp::ReadCard card,exp::ReadImages images,exp::PrintPort print,std::optional<batch::Id> selected_root=std::nullopt){
 if(!exp::eligible(view)||!att::path_ok(root)||!read_view||!card||!images)return {};try{return std::make_unique<exp::Host>(atomic_api(),service_api(),view,now,root_mode,std::move(root),std::move(read_view),std::move(card),std::move(images),std::move(print),selected_root);}catch(...){return {};}
}
using PickerApi=decltype(&dotty_win_pick);
// Own exact STA owner HWND and native current context. Only an internal
// Dispatcher-issued, independently owner-approved PickerTicket may call this;
// no raw WebMessage arguments, paths or explicit activation bits accepted.
class OwnedPicker{
 HWND owner_;DWORD thread_;att::ReadView view_;std::function<uint64_t()> clock_;PickerApi call_;uint32_t language_;uint64_t last_=0;bool running_=false;
 public:
 OwnedPicker(HWND window,att::ReadView view,std::function<uint64_t()> clock,uint32_t locale,PickerApi api=&dotty_win_pick):owner_(window),thread_(GetCurrentThreadId()),view_(std::move(view)),clock_(std::move(clock)),call_(api),language_(locale){}
 PickerResult operator()(att::PickerTicket const& ticket){PickerResult denied{3,{}};try{
  DWORD pid=0;if(!owner_||GetCurrentThreadId()!=thread_||!IsWindow(owner_)||!IsWindowVisible(owner_)||GetWindowThreadProcessId(owner_,&pid)!=thread_||pid!=GetCurrentProcessId()||!view_||!clock_||!call_||language_>1||running_||!ticket.serial||ticket.serial<=last_||(!ticket.nonce_a&&!ticket.nonce_b)||(ticket.purpose!=2&&ticket.purpose!=4&&ticket.purpose!=5&&ticket.purpose!=6&&ticket.purpose!=7)||ticket.expiry<120000||clock_()<ticket.expiry-120000||clock_()>ticket.expiry)return denied;
  auto before=view_();if(!before||*before!=ticket.view||!att::eligible(*before))return denied;
  // Mark consumed before COM may pump messages; a nested/replayed event cannot
  // open another modal or resurrect this ticket. No remembered directory default.
  last_=ticket.serial;struct Busy{bool& b;Busy(bool& v):b(v){b=true;}~Busy(){b=false;}} busy(running_);
  att::Bytes bytes(att::MaxWire);auto packed=call_(uint64_t(reinterpret_cast<uintptr_t>(owner_)),1,ticket.purpose,language_,nullptr,0,bytes.data(),bytes.size());auto status=uint32_t(packed>>32),size=uint32_t(packed);
  auto after=view_();if(!after||*after!=ticket.view||clock_()>ticket.expiry||!IsWindow(owner_)||!IsWindowVisible(owner_))return denied;
  if(status==1){if(size<8||size>bytes.size())return {4,{}};bytes.resize(size);if(!wire(ticket.purpose,bytes))return {4,{}};return {1,std::move(bytes)};}
  if(size||status>6)return {4,{}};return {status,{}};
 }catch(...){return denied;}}
};
}
