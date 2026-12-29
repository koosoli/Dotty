#pragma once
#include "runtime-core.h"
#include <array>
namespace dotty_local {
// Trusted context from owning controller and current PanelState, never from
// WebMessage args. Identity includes local and remote generation plus latest
// assistant image and presentation sequence; no raw account route leaves host.
struct LocalImageKey{
 uint64_t controller;uint32_t local_generation,remote_generation,sequence;uint64_t revision;wstring image;
 bool operator==(LocalImageKey const&)const=default;
};
std::optional<LocalImageKey> image_key(LocalBoundary const& b,LocalSource const& source,PanelState const& panel){
 if(!b.matches(source)||!b.generation()||!panel.remote_generation()||!panel.reply_sequence()||panel.current_image().empty())return {};
 return LocalImageKey{source.controller,b.generation(),panel.remote_generation(),panel.reply_sequence(),panel.reply_revision(),panel.current_image()};
}
class LocalImageDelivery{
 // One pure Blood owner lifecycle, no duplicate pending stamp/ID policy.
 std::array<uint64_t,11> state_{};std::array<uint16_t,512> stored_{};
 static_assert(sizeof(wchar_t)==sizeof(uint16_t));
 static bool bounded_key(LocalImageKey const& key){return !key.image.empty()&&key.image.size()<=512;}
 bool apply(uint32_t op,uint32_t request,LocalImageKey const* key,Stamp const* stamp,uint32_t flags){
  std::array<uint64_t,5> scope{};std::array<uint32_t,3> remote{};
  if(key)scope={key->controller,key->local_generation,key->remote_generation,key->sequence,key->revision};
  if(stamp)remote={stamp->generation,stamp->ticket,stamp->operation};
  auto result=dotty_image_delivery(op,state_.data(),state_.size(),stored_.data(),stored_.size(),request,key?scope.data():nullptr,key?scope.size():0,key?reinterpret_cast<uint16_t const*>(key->image.data()):nullptr,key?key->image.size():0,stamp?remote.data():nullptr,stamp?remote.size():0,flags);
  if(blood_last_trap_code()!=0){state_.fill(0);stored_.fill(0);return false;}return result==1;
 }
 public:
 void invalidate(){if(!apply(0,0,nullptr,nullptr,0)){state_.fill(0);stored_.fill(0);}}
 bool begin(LocalBoundary& boundary,LocalSource const& source,PanelState const& panel,LocalRequest const& r,
            uint64_t now,bool owner_read_authorized){
  const auto current=image_key(boundary,source,panel);
  if(!current||!bounded_key(*current)||state_[0]||!owner_read_authorized||r.op!=LocalOp::reply_image||!r.id)return false;
  const bool capture=r.args.GetNamedBoolean(L"capture");
  if(capture&&!boundary.take(source,Permit::reply_capture,now))return false;
  return apply(1,r.id,&*current,nullptr,capture?3u:1u);
 }
 // Read-only selected current image. A manual retry (capture:true in old UI)
 // gets the same direct-only result. No screenshot permit, rectangle or screen capture.
 bool begin_display(LocalBoundary const& boundary,LocalSource const& source,PanelState const& panel,LocalRequest const& r,bool owner_read_authorized){
  const auto current=image_key(boundary,source,panel);
  if(!current||!bounded_key(*current)||state_[0]||!owner_read_authorized||r.op!=LocalOp::reply_image||!r.id)return false;
  return apply(1,r.id,&*current,nullptr,1);
 }
 bool bind_remote(uint32_t request,Stamp stamp){
  return apply(2,request,nullptr,&stamp,0);
 }
 // Capture request may use current canvas PNG only. No screen/window/clipboard
 // action here. Explicit capture fallback remains unavailable.
 IJsonValue complete(LocalBoundary const& boundary,LocalSource const& source,PanelState const& panel,LocalRequest const& r,
                     Stamp arrived,Preview const* p){
  if(!state_[0]||state_[0]!=r.id)return JsonValue::CreateNullValue();
  auto current=image_key(boundary,source,panel);
  const auto key=current&&bounded_key(*current)?&*current:nullptr;
  if(!apply(3,r.id,key,&arrived,key?1u:0u)||!p||p->png.empty()||p->png.size()>PreviewBytesLimit)return JsonValue::CreateNullValue();
  const auto packed=dotty_reply_media_structure(p->png.data(),p->png.size());
  if(!packed||uint32_t(packed>>32)!=p->dims.width||uint32_t(packed)!=p->dims.height)return JsonValue::CreateNullValue();
  const auto cap=22+4*((p->png.size()+2)/3);
  if(cap>PreviewUrlLimit)return JsonValue::CreateNullValue();
  vector<uint8_t> url(cap);
  const auto n=dotty_reply_media_url(p->png.data(),p->png.size(),url.data(),url.size());
  if(!n||n!=cap)return JsonValue::CreateNullValue();
  // Only canonical fixed PNG data URL bytes enter the local renderer.
  return JsonValue::CreateStringValue(to_hstring(std::string_view(reinterpret_cast<char const*>(url.data()),n)));
 }
};
}
