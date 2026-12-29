#include "native-export-service.hpp"
#include "synthetic-fixtures.hpp"
#include <cassert>
#include <iostream>
#include <chrono>
using namespace dotty_export;
int main(){
 assert(blood_thread_enter()==0);
 // Both shared data core and pure service lifecycle in one pinned runtime.
 ServiceApi api{&dotty_service_init,&dotty_service_prepare,&dotty_service_approve,&dotty_service_revise,&dotty_service_tick,&dotty_service_reset_root};
 Context ctx{9,1,1,123};Id root{11,22,33},child{44,55,66};
 DirectoryFacts dest{root,true,root,true,child,0};ApprovalService service(api,ctx,1,0,root);
 const auto abc=sha(Bytes{'a','b','c'});const uint8_t expected_sha[]={0xba,0x78,0x16,0xbf,0x8f,0x01,0xcf,0xea,0x41,0x41,0x40,0xde,0x5d,0xae,0x22,0x23,0xb0,0x03,0x61,0xa3,0x96,0x17,0x7a,0x9c,0xb4,0x10,0xff,0x61,0xf2,0x00,0x15,0xad};assert(std::memcmp(&abc,expected_sha,32)==0);
 size_t formats=0,frames=0,bytes=0;uint64_t clock=2;
 for(auto const& doc:docs()){
  Bytes prior,last;
  for(auto const& f:doc.calls){
   if(f.kernel==Kernel::archive){assert(office_frame(doc.kind,f.input,prior));auto bad=f.input;bad[6]='X';assert(!office_frame(doc.kind,bad,prior));}
   auto out=call(f.kernel,f.input,f.cap);assert(out&&*out==f.expected);frames++;bytes+=out->size();prior=last=std::move(*out);
  }
  if(doc.kind==Kind::txt){auto text=utf16_to_utf8(last);last=Bytes(text.begin(),text.end());}
  assert(last==doc.expected);
  auto ext=extension(doc.kind);Batch batch{ctx,dest,{{doc.kind,"Dotty-2026-12-29-abcdef12."+std::string(ext),last}},{},"trusted fixture reply 123"};
  auto token=service.prepare(batch,clock++,11,22);assert(token);
  auto grant=service.approve(ctx,*token,true,dest,{},"trusted fixture reply 123",clock++);assert(grant&&grant->outputs[0].bytes==last);
  assert(!service.approve(ctx,*token,true,dest,{},"trusted fixture reply 123",clock++));formats++;
 }
 auto sources=imgs();std::vector<Hash> source_hashes;
 for(auto const& a:sources){assert(image_dims(a.source)==a.size);assert(crop(a.source,Crop::wide)==a.wide);source_hashes.push_back(sha(a.source));}
 std::vector<SelectedImage> selected;
 for(size_t i=0;i<sources.size();i++)selected.push_back({i+1,Kind::png,sources[i].source});
 auto preview=attachment_preview_plan(selected[0],true,true,false);assert(preview&&preview->original==sources[0].size&&preview->resize_width==0);
 assert(!attachment_preview_plan(selected[0],false,true,false));assert(!attachment_preview_plan(selected[0],true,true,true));
 auto matrix=image_outputs();size_t images=0,batches=0;
 for(auto const& item:matrix){
  auto area=crop(sources[item.index].source,item.crop);assert(area);
  const auto max=std::max(area->w,area->h);
  const auto scale=std::min(1.0,double(item.edge)/max);
  Size expected{std::max(1u,uint32_t(area->w*scale+.5)),std::max(1u,uint32_t(area->h*scale+.5))};
  assert(expected==item.size);assert(image_dims(item.bytes)==item.size);images++;
 }
 for(auto mode:{Crop::full,Crop::square,Crop::wide})for(auto edge:{256u,640u,1280u})for(auto format:{Kind::png,Kind::jpg}){
  auto recipe=image_recipe_plan(selected,Recipe{mode,edge,format});
  assert(recipe&&recipe->ordered.size()==2&&recipe->jpeg_warning==(format==Kind::jpg));
  Batch batch{ctx,dest,{},source_hashes,"approved selected image recipe "+std::to_string(uint32_t(mode))+":"+std::to_string(edge)};
  for(auto const& x:matrix)if(x.crop==mode&&x.edge==edge&&x.format==format)
   batch.outputs.push_back({format,"Dotty-2026-12-29-"+std::string(x.index==0?"abcdef12":"abcdef13")+"."+std::string(extension(format)),x.bytes});
  assert(batch.outputs.size()==2);
  for(size_t i=0;i<batch.outputs.size();i++)assert(image_dims(batch.outputs[i].bytes)==recipe->ordered[i].expected&&same(recipe->ordered[i].hash,source_hashes[i]));
  auto token=service.prepare(batch,clock++,11,22);assert(token);
  auto result=service.approve(ctx,*token,true,dest,source_hashes,batch.trusted_manifest,clock++);
  assert(result&&result->outputs[0].bytes==batch.outputs[0].bytes&&result->outputs[1].bytes==batch.outputs[1].bytes);batches++;
 }
 auto workflow=dest;workflow.kind=1;
 Batch recipe{ctx,workflow,{{Kind::recipe,"Dotty-2026-12-29-abcdef12.json",recipe_bytes()}},{},"exact canonical recipe"};
 auto token=service.prepare(recipe,clock++,1,2);assert(token);assert(service.approve(ctx,*token,true,workflow,{},recipe.trusted_manifest,clock++));
 // Wrong source/owner/directory/manifest, expiry and replay.
 Batch batch{ctx,dest,{{Kind::txt,"Dotty-2026-12-29-abcdef12.txt",Bytes{'o','k'}}},source_hashes,"reply generation"};
 token=service.prepare(batch,clock++,1,2);assert(token);
 auto wrong=ctx;wrong.owner++;assert(!service.approve(wrong,*token,true,dest,source_hashes,batch.trusted_manifest,clock++));
 auto changed=source_hashes;changed.front()=sha(Bytes{'x'});
 assert(!service.approve(ctx,*token,true,dest,changed,batch.trusted_manifest,clock++));
 assert(!service.approve(ctx,*token,true,dest,source_hashes,batch.trusted_manifest,clock++));
 token=service.prepare(batch,clock++,1,2);assert(token);auto other=dest;other.target=Id{1,2,3};
 assert(!service.approve(ctx,*token,true,other,source_hashes,batch.trusted_manifest,clock++));
 token=service.prepare(batch,clock++,1,2);assert(token);assert(!service.approve(ctx,*token,true,dest,source_hashes,"changed",clock++));
 token=service.prepare(batch,clock++,1,2);assert(token);assert(!service.approve(ctx,*token,false,dest,source_hashes,batch.trusted_manifest,clock++));
 token=service.prepare(batch,clock++,1,2);assert(token);clock+=120001;assert(service.tick(ctx,clock++));assert(!service.approve(ctx,*token,true,dest,source_hashes,batch.trusted_manifest,clock++));
 token=service.prepare(batch,clock++,1,2);assert(token);auto newer=ctx;newer.generation++;assert(service.revise(ctx,newer,clock++));assert(!service.approve(ctx,*token,true,dest,source_hashes,batch.trusted_manifest,clock++));
 // Native typed approval adapter only, includes immutable batch copy and
 // CNG streaming hash checks; excludes codec, picker, filesystem and UI.
 std::vector<double> medians;Context bc{9,9,1,1};ApprovalService bench(api,bc,1,0,root);uint64_t time=2;
 Batch bench_batch{bc,dest,{{Kind::png,"Dotty-2026-12-29-abcdef12.png",matrix[0].bytes},
 {Kind::jpg,"Dotty-2026-12-29-abcdef13.jpg",matrix[1].bytes}},source_hashes,"approved recipe"};
 for(int j=0;j<7;j++){
  const auto start=std::chrono::steady_clock::now();
  for(int i=0;i<500;i++){
   auto t=bench.prepare(bench_batch,time++,1,2);assert(t);
   auto grant=bench.approve(bc,*t,true,dest,source_hashes,bench_batch.trusted_manifest,time++);assert(grant);
  }
  medians.push_back(std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count()/500);
 }
 std::sort(medians.begin(),medians.end());std::cout<<"Native approval pair median us "<<medians[3]<<"\n";
 std::cout<<"Native formats "<<formats<<", ABI frames "<<frames<<", exact bytes "<<bytes<<", image geometry "<<images<<", batch approvals "<<batches<<", no filesystem publication.\n";
}
