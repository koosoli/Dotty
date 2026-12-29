import pathlib,difflib,sys
p=pathlib.Path(__file__).parent;repo=pathlib.Path(sys.argv[1]).resolve() if len(sys.argv)>1 else p.parents[1]
def patch(src,name,changes):
 orig=(repo/src).read_text(encoding='utf-8-sig');s=orig
 for old,new in changes:
  assert s.count(old)==1,(name,old,s.count(old));s=s.replace(old,new)
 (p/name).write_text(s,encoding='utf-8',newline='\n');(p/(name+'.recipe.patch')).write_text(''.join(difflib.unified_diff(orig.splitlines(True),s.splitlines(True),fromfile='a/'+src,tofile='b/'+src)),encoding='utf-8',newline='\n')
patch('native/export-service/native-export-service.hpp','native-export-service.hpp',[
 ('inline bool app_filename(','''// Legacy recipe.cjs validate() canonical output property order, data only.
inline Bytes canonical_recipe(Recipe const& recipe){if(!recipe.valid())return {};const auto mode=recipe.crop==Crop::full?"full":recipe.crop==Crop::square?"square":"wide";std::string json="{\\\"v\\\":1,\\\"mode\\\":\\\""+std::string(mode)+"\\\",\\\"edge\\\":"+std::to_string(recipe.edge)+",\\\"format\\\":\\\""+std::string(extension(recipe.format))+"\\\"}";return Bytes(json.begin(),json.end());}
inline bool app_filename(''')])
patch('native/typed-export-host/typed-export-host.hpp','typed-export-host.hpp',[
 ('try{if(!same_live())return {};\n   if(!pending.image)','try{if(!same_live())return {};\n   if(pending.proposal.format==Kind::recipe){auto bytes=canonical_recipe(pending.recipe);if(bytes.empty())return {};return std::vector<Hash>{sha(bytes)};}\n   if(!pending.image)'),
 (' // Caller must display exact Review via trusted local modal; this accepts only', ''' // Legacy PNG copy is specifically WIDTH <=1280 (not longest edge). Reuse
 // same image source digest and publisher; no silent recipe substitution.
 std::optional<Proposal> prepare_png_copy(Gesture const& g,Request const& r,uint64_t ms,uint64_t nonceA,uint64_t nonceB){
  if(!gesture(g,Op::prepare,ms)||preparing_||pending_||r.card_id!=g.card_id||g.format!=Kind::png||r.format!=Kind::png||r.filenames.size()!=1||!app_filename(r.filenames[0],Kind::png))return {};
  struct Busy{bool& b;explicit Busy(bool& v):b(v){b=true;}~Busy(){b=false;}} busy(preparing_);const auto initial=view_;const auto context=ctx_;Current current=[&](Context const& c){return c==context&&ctx_==context&&view_==initial&&same_live();};bool issued=false;
  try{auto group=read_images_(r.card_id);if(!group||!image_group_current(*group,initial,r.card_id)||group->selected.size()!=1||group->selected[0].kind!=Kind::png||group->recipe.crop!=Crop::full||group->recipe.edge!=1280||group->recipe.format!=Kind::png)return {};auto const& src=group->selected[0];auto hash=image_evidence(src);if(!hash||src.context!=context)return {};
   auto png=convert(src,current,Crop::full,0,Kind::png,true,group->allow_approximate);if(!png||png->bytes.empty()||!current(context))return {};Batch batch{context,{},{{Kind::png,r.filenames[0],std::move(png->bytes)}},{*hash},"native PNG copy width<=1280 card="+std::to_string(r.card_id)+" quality="+std::to_string(group->allow_approximate)};auto token=publisher_.prepare(batch,now_,nonceA,nonceB);if(!token)return {};issued=true;auto review=publisher_.review(context,*token);if(!review){invalidate(now_,view_);return {};}
   Proposal p{view_,r.card_id,Kind::png,std::move(*review)};pending_=Pending{p,batch.trusted_manifest,batch.sources,true,group->recipe,group->allow_approximate};return p;
  }catch(...){if(issued)invalidate(now_,view_);return {};}
 }
 // Separate typed recipe creation, reuses same bound publisher and approval
 // lifecycle. No arbitrary JSON/path, no directory creation before approval.
 std::optional<Proposal> prepare_recipe(Gesture const& g,Request const& r,Recipe recipe,uint64_t ms,uint64_t nonceA,uint64_t nonceB){
  if(!gesture(g,Op::prepare,ms)||preparing_||pending_||!recipe.valid()||r.card_id!=g.card_id||g.format!=Kind::recipe||r.format!=Kind::recipe||r.filenames.size()!=1||!app_filename(r.filenames[0],Kind::recipe))return {};
  struct Busy{bool& b;explicit Busy(bool& v):b(v){b=true;}~Busy(){b=false;}} busy(preparing_);bool issued=false;
  try{auto bytes=canonical_recipe(recipe);if(bytes.empty()||!same_live())return {};DirectoryFacts dir{};dir.kind=1;auto hash=sha(bytes);Batch batch{ctx_,dir,{{Kind::recipe,r.filenames[0],std::move(bytes)}},{hash},"native exact typed recipe="+std::to_string(uint32_t(recipe.crop))+":"+std::to_string(recipe.edge)+":"+std::string(extension(recipe.format))};auto token=publisher_.prepare(batch,now_,nonceA,nonceB);if(!token)return {};issued=true;auto review=publisher_.review(ctx_,*token);if(!review){invalidate(now_,view_);return {};}
   Proposal p{view_,r.card_id,Kind::recipe,std::move(*review)};pending_=Pending{p,batch.trusted_manifest,batch.sources,false,recipe,false};return p;
  }catch(...){if(issued)invalidate(now_,view_);return {};}
 }
 // Caller must display exact Review via trusted local modal; this accepts only''')])
print('prepared canonical recipe bytes and typed host recipe proposal patches')
