// Privileged native runtime-effect commit. Not exposed as renderer RPC.
// Candidate comes from capability-filtered verified host effects or exact
// native geometry observation. All separate authorities stay immutable.
private:
 bool runtime_storage_uncertain_=false;
public:
 bool runtime_preflight(uint64_t owner,uint64_t now){
  return !runtime_storage_uncertain_&&advance(owner,now)&&!migration_&&store_!=nullptr;
 }
 Transition runtime_update(uint64_t owner,uint64_t now,Snapshot candidate,bool verified_local_effect,bool geometry_only){
  auto r=result();if(!verified_local_effect||!runtime_preflight(owner,now))return r;
  try{
   if(candidate.text[2]!=current_.text[2]||candidate.text[4]!=current_.text[4]||
      candidate.text[5]!=current_.text[5]||candidate.text[6]!=current_.text[6]||
      candidate.boolean[21]!=current_.boolean[21]||candidate.boolean[22]!=current_.boolean[22])return r;
   if(geometry_only){
    auto safe=candidate;safe.coordinates=current_.coordinates;safe.panels=current_.panels;
    if(frame(safe)!=frame(current_))return r;
   }else if(candidate.coordinates!=current_.coordinates||candidate.panels!=current_.panels)return r;
   frame(candidate);r=apply(owner,now,std::move(candidate),remembered_,true,false);
   if(r.uncertain)runtime_storage_uncertain_=true;
   return r;
  }catch(...){return r;}
 }
