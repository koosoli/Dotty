#pragma once
#include "runtime-core.h"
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
 struct Pending{uint32_t request;LocalImageKey key;bool capture;std::optional<Stamp> stamp;};
 std::optional<Pending> pending_;
 public:
 void invalidate(){pending_.reset();}
 bool begin(LocalBoundary& boundary,LocalSource const& source,PanelState const& panel,LocalRequest const& r,
            uint64_t now,bool owner_read_authorized){
  const auto current=image_key(boundary,source,panel);
  if(!current||pending_||!owner_read_authorized||r.op!=LocalOp::reply_image||!r.id)return false;
  const bool capture=r.args.GetNamedBoolean(L"capture");
  if(capture&&!boundary.take(source,Permit::reply_capture,now))return false;
  pending_=Pending{r.id,*current,capture,{}};return true;
 }
 // Read-only selected current image. A manual retry (capture:true in old UI)
 // gets the same direct-only result. No screenshot permit, rectangle or screen capture.
 bool begin_display(LocalBoundary const& boundary,LocalSource const& source,PanelState const& panel,LocalRequest const& r,bool owner_read_authorized){
  const auto current=image_key(boundary,source,panel);
  if(!current||pending_||!owner_read_authorized||r.op!=LocalOp::reply_image||!r.id)return false;
  pending_=Pending{r.id,*current,false,{}};return true;
 }
 bool bind_remote(uint32_t request,Stamp stamp){
  if(!pending_||pending_->request!=request||pending_->stamp||stamp.generation!=pending_->key.remote_generation||!stamp.ticket||stamp.operation!=uint32_t(Op::image_data))return false;
  pending_->stamp=stamp;return true;
 }
 // Capture request may use current canvas PNG only. No screen/window/clipboard
 // action here. Explicit capture fallback remains unavailable.
 IJsonValue complete(LocalBoundary const& boundary,LocalSource const& source,PanelState const& panel,LocalRequest const& r,
                     Stamp arrived,Preview const* p){
  if(!pending_||pending_->request!=r.id)return JsonValue::CreateNullValue();
  const auto expected=*pending_;pending_.reset();
  auto current=image_key(boundary,source,panel);
  if(!expected.stamp||*expected.stamp!=arrived||!current||*current!=expected.key||!p||p->png.empty()||p->png.size()>PreviewBytesLimit)return JsonValue::CreateNullValue();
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
