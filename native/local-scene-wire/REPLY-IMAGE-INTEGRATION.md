# Direct selected-reply image host wiring (strict owner consent, no capture)

Requires existing `local-reply-image.hpp` and `LocalImageDelivery`. Keep the old JS `replyImage(false)` automatic attempt returning null unless a separately approved read lease is provided; its existing button then explicitly calls `replyImage(true)` to show current image. This is a more conservative permission policy than old automatic display. Use no device, screenshot, file, network fetch, clipboard or arbitrary URL. Explicit approval must describe **direct displayed PNG read only**, not a screenshot. In no case claim actual capture support.

## Host member additions

`dotty_local::LocalImageDelivery local_image_; std::optional<dotty_local::LocalImageKey> image_approval_key_;` and include `local-reply-image.hpp` after local-panel and runtime-core. At start of hide_local, invalidate `local_image_` (old local pending request may complete only with null). In hide_approval reset `image_approval_key_`; take a copy before hiding in success path. Cancel local pending on controller loss as existing finish_local path does.

## Process local request

Replace null stub after existing authenticated visible owner guard:
```
case LocalOp::reply_image:{
 auto key=dotty_local::image_key(local_->boundary(),local_->source(),*panel_);
 if(!req->args.GetNamedBoolean(L"capture")||!key||active_||local_pending_||!exact()||!coordinator_.last_status()||
    coordinator_.last_status()->image_id!=key->image||
    !inline_approval(*req,Permit::reply_capture,L"Show this current displayed reply image? Direct PNG only; no screenshot or file access.")){
  local_reply(*req,JsonValue::CreateNullValue());break;
 }
 image_approval_key_=*key;break;
}
```
`inline_approval` existing ApprovalStripGate binds native owner HWND and deadline; current key adds specific reply identity to consent. False automatic attempt must not pop a consent prompt.

## Accept exact owner approval

Immediately after existing `approval_gate_.accept(...)` and before generic `boundary.arm`/`take`, special-case reply_image. LocalImageDelivery.begin consumes reply_capture permit itself (do NOT take twice):
```
if(approval_request_->op==LocalOp::reply_image){
 auto req=*approval_request_;auto now=GetTickCount64();auto src=local_->source();
 auto expected=image_approval_key_;auto current=dotty_local::image_key(local_->boundary(),src,*panel_);
 bool eligible=expected&&current&&*expected==*current&&exact()&&!active_&&!local_pending_&&
    coordinator_.last_status()&&coordinator_.last_status()->image_id==current->image&&
    local_->boundary().arm(src,Permit::reply_capture,now,true)&&
    local_image_.begin(local_->boundary(),src,*panel_,req,now,true);
 hide_approval();
 if(!eligible){local_image_.invalidate();local_reply(req,JsonValue::CreateNullValue());return;}
 local_pending_=req;local_pending_gen_=local_->boundary().generation();
 Action action{Op::image_data,true,!official_visible_};action.row=current->image;start(action);
 if(!active_||!local_image_.bind_remote(req.id,*active_)){
  if(active_){coordinator_.cancel(*active_,source());finish_local(Finish::refused);clear_active();}
  else finish_local(Finish::refused);
 }
 return;
}
```
If arm succeeds but a different failure prevents begin, discard permit (boundary.discard or explicit permit cancellation). No actual native capture; flag capture merely obtains explicit local Show Image approval.

## Finish exact stamped result

In finish_local after taking and resetting local_pending_, before generic result object branch, handle reply_image independently. Check local ready/current generation/visible owner (including exact current official route), `active_`, f==read and `last_preview`; call existing LocalImageDelivery.complete with exact stamp and pointer. Any failure invalidate and null; never deliver previous preview. `complete()` rechecks local/remote gen, owner, image id and sequence plus PNG structure and canonical URL size. Example:
```
if(req.op==LocalOp::reply_image){
 IJsonValue result=JsonValue::CreateNullValue();
 if(local_&&local_->ready()&&local_->boundary().generation()==local_pending_gen_&&
    local_visible_&&ownership_.localRequests()&&IsWindowVisible(popup_.hwnd())&&exact()&&active_&&f==Finish::read){
  auto const& p=coordinator_.last_preview();
  result=local_image_.complete(local_->boundary(),local_->source(),*panel_,req,*active_,p?&*p:nullptr);
 }
 local_image_.invalidate();
 if(local_&&local_->ready()&&local_->boundary().generation()==local_pending_gen_)local_->respond(req,result,local_pending_gen_);
 return;
}
```
Place this before early generic local generation return (to ensure invalidation even if controller closed). In callback do not `render_status`/focus official chat on a denied image read; use null fallback. `Coordinator` existing read operation exact route + latest assistant/image id + stamp + bounded PNG. No auto retry. On success no UI surprise/focus. Sync state as existing status polling; ensure actual panel close/superseded image invalidates pending before any reopen. `local-ui-bridge.js` same existing mediaKey cancellation and image URL guard remains unchanged.

## Tests required

Existing hidden original DOM image fixture and strict native PNG ABI are necessary but not sufficient. Add host fixture for exact approved direct data request, false automatic null, old id/remote generation mismatch, approval canceled/timeouts/local hidden/replaced, direct PNG invalid, stamp mismatch and no image rect/capture call. Use synthetic exact route and generated PNG only. No account/user device. Report source candidate until actual combined test passes.
