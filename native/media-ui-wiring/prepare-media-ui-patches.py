import pathlib,sys,hashlib,uuid
p=pathlib.Path(__file__).resolve().parent;b=pathlib.Path(sys.argv[1]).resolve();repo=pathlib.Path(sys.argv[2]).resolve() if len(sys.argv)>2 else p.parents[1]
dist=(repo/'dist').resolve();out=pathlib.Path(sys.argv[3]).resolve() if len(sys.argv)>3 else dist/('media-ui-source-proof-'+uuid.uuid4().hex)
if out==dist or not out.is_relative_to(dist):raise ValueError('Output must be isolated below project dist')
out.mkdir(parents=True,exist_ok=True)
pins={
 'private-local-services.hpp':('ab29a7e82f72b25bce36164d3ed2b9e0bb254eed9d74a05c5cfd76584a17a8e9','474a75277f024d12c672c8a91f2d2bfef04fce07dfdd8395083f2bcf54be96b8'),
 'card-frame-cache.hpp':('62c0448cc157ef20cbee70a68e058cca88f3667281c369f5d06dbf771f9f4e74','b6563c08f4b6e4a4b26be975075fac2ced39ab887e10171f24d6f5dcc34cda91'),
 'local-preview-port.hpp':('aba944e8c064a56a34ead58c828a31dd046245906ed0f76a26d702e714f27507','64fd654d9c3c94d530e9176ab58237e666b3d1ef15e01bc74affadae6b01ae76'),
}
def patch(base,name,changes):
 raw=(base/name).read_bytes();digest=hashlib.sha256(raw).hexdigest();before,after=pins[name]
 if digest==after:(out/name).write_bytes(raw);return
 if digest!=before:raise ValueError('Source drift since reviewed patch '+name)
 orig=raw.decode('utf-8-sig').replace('\r\n','\n');s=orig
 for old,new in changes:
  assert s.count(old)==1,(name,old[:60],s.count(old));s=s.replace(old,new)
 if hashlib.sha256(s.encode('utf-8')).hexdigest()!=after:raise ValueError('Patch result changed '+name)
 (out/name).write_text(s,encoding='utf-8',newline='\n')
patch(b,'private-local-services.hpp',[
 ('if(op==LocalOp::service_menu){if(request.args.Size()!=0||!menu_||!boundary_.take(source,Permit::service_menu,now)||!menu_())return denied();return dotty_local::result(true,L"");}', 'if(op==LocalOp::service_menu){if(request.args.Size()!=0||!menu_||!boundary_.take(source,Permit::service_menu,now))return denied();Busy busy(service_busy_);if(!menu_())return denied();return dotty_local::result(true,L"");}'),
 (' batch::Receipt resolve_export(exp::Gesture const& native,',''' std::optional<exp::Proposal> prepare_png_copy(exp::Gesture const& native,exp::Request const& request,uint64_t now,uint64_t nonceA,uint64_t nonceB){if(service_busy_||!synchronize(now)||!export_)return {};auto view=binding_.exporting();if(!view||native.view!=*view||!native.native_owner_input)return {};Busy busy(service_busy_);return export_->prepare_png_copy(native,request,now,nonceA,nonceB);}
 std::optional<exp::Proposal> prepare_recipe(exp::Gesture const& native,exp::Request const& request,exp::Recipe recipe,uint64_t now,uint64_t nonceA,uint64_t nonceB){if(service_busy_||!synchronize(now)||!export_)return {};auto view=binding_.exporting();if(!view||native.view!=*view||!native.native_owner_input)return {};Busy busy(service_busy_);return export_->prepare_recipe(native,request,recipe,now,nonceA,nonceB);}
 batch::Receipt resolve_export(exp::Gesture const& native,''')])
patch(repo/'native/owned-media-backend','card-frame-cache.hpp',[
 ('struct CardScript{uint64_t ticket;CardKey key;std::wstring script;};','''inline std::optional<std::wstring> fixed_card_script(CardKey const& key){if(!card_key_ok(key))return {};try{std::wstring script(dotty_card_frame_script);constexpr std::wstring_view marker=L"DOTTY_CARD_RAW_PLACEHOLDER";auto at=script.find(marker);if(at==std::wstring::npos||script.find(marker,at+marker.size())!=std::wstring::npos)return {};script.replace(at,marker.size(),dotty_bridge::quote(key.raw));return script;}catch(...){return {};}}
struct CardScript{uint64_t ticket;CardKey key;std::wstring script;};'''),
 ('invalidate();std::wstring script(dotty_card_frame_script);constexpr std::wstring_view marker=L"DOTTY_CARD_RAW_PLACEHOLDER";auto at=script.find(marker);if(at==std::wstring::npos||script.find(marker,at+marker.size())!=std::wstring::npos)return {};script.replace(at,marker.size(),dotty_bridge::quote(key->raw));CardScript request{++ticket_,*key,std::move(script)};','invalidate();auto script=fixed_card_script(*key);if(!script)return {};CardScript request{++ticket_,*key,std::move(*script)};')])
patch(b,'local-preview-port.hpp',[
 ('#include "local-panel.cpp"','#include "local-panel.cpp"\n#include "card-frame-cache.hpp"'),
 (' bool sendMouse(presentation::Mouse const& m){',''' // Fixed bounded card parser only. No generic ExecuteScript(string) API.
 bool cardFrame(dotty_owned_media::CardScript const& request,std::function<void(bool,std::wstring)> done){
  if(!ready()||hidden()||!done||!request.ticket||request.key.view.controller!=source().controller||request.key.view.local_generation!=boundary_.generation())return false;
  auto expected=dotty_owned_media::fixed_card_script(request.key);if(!expected||*expected!=request.script)return false;auto generation=boundary_.generation();auto weak=weak_from_this();
  auto cb=Microsoft::WRL::Callback<ICoreWebView2ExecuteScriptCompletedHandler>([weak,generation,done=std::move(done)](HRESULT hr,LPCWSTR json)->HRESULT{
   auto self=weak.lock();if(!self||FAILED(hr)||!json||!self->ready()||self->hidden()||self->boundary_.generation()!=generation){done(false,L"");return S_OK;}
   auto n=wcsnlen_s(json,140001);if(!n||n>140000){done(false,L"");return S_OK;}done(true,std::wstring(json,n));return S_OK;});return SUCCEEDED(web_->ExecuteScript(expected->c_str(),cb.Get()));
 }
 bool sendMouse(presentation::Mouse const& m){''')])
print('Prepared exact 3 source headers in',out)
