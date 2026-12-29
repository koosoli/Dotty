 // Actual source probe in hidden, fresh, exact current WebView. No arbitrary
 // text readback: bitmask only (collapsed, empty ordinary drafts, unfocused,
 // unhovered). Delayed draft-status closure is not a production proof.
 auto safe=[&]{return !IsWindowVisible(h)&&GetFocus()!=h&&GetForegroundWindow()!=h&&!IsChild(h,GetForegroundWindow());};assert(safe());assert(p->prearm()&&safe());
 auto readProbe=[&]()->std::optional<unsigned>{auto done=std::make_shared<bool>(false);auto value=std::make_shared<std::optional<unsigned>>();if(!p->fixtureRetirementProbe([done,value](auto v){*done=true;*value=v;})||!wait([&]{return *done;},4000)||!safe())return{};return *value;};
 auto draft=[&](bool write){auto done=std::make_shared<bool>(false);auto ok=std::make_shared<bool>(false);return p->fixtureRetirementDraft(write,[done,ok](bool v){*ok=v;*done=true;})&&wait([&]{return *done;},4000)&&*ok&&safe();};
 std::optional<unsigned> clean; if(!wait([&]{clean=readProbe();return clean&&*clean==15;},4000))return 81;assert(draft(true));auto dirty=readProbe();if(!dirty||(*dirty&2)||(*dirty&13)!=13)return 82;
 // Existing source emits draft-status for accepted synthetic app-owned event;
 // respond only to that exact harmless status, never submit remote text.
 auto drainDraft=[&](bool expected){bool matched=false;auto end=GetTickCount64()+4000;while(!matched&&GetTickCount64()<end){p->poll();while(auto q=p->pop()){if(q->op!=LocalOp::draft_status||q->args.GetNamedBoolean(L"present")!=expected)return false;if(!p->respond(*q,dotty_local::result(true,L"Synthetic draft boolean acknowledged"),p->boundary().generation()))return false;matched=true;}if(!matched)wait([&]{return GetTickCount64()>=end;},40);}return matched&&safe();};
 if(!drainDraft(true))return 83;assert(draft(false));if(!drainDraft(false))return 84;clean=readProbe();if(!clean||*clean!=15)return 85;
 using namespace dotty_preview::connected_idle::owner239;Scope scope{1,p->boundary().generation(),21,1,1,1,96};Facts f{true,true,true,true,true,true,true,true,true,true,true,true,true,false,true,true,true};Lease lease;assert(!lease.prepare(scope,f));assert(lease.fixturePrepare(scope,f));
 // This is a hidden accepted-model owner, not actual visible native transfer.
 // Observe real DComp controller visibility and unchanged nofocus HWND.
 if(p->hidden())return 86;p->show(false);if(!p->hidden()||!safe())return 87;f.localVisible=false;assert(lease.concealed(scope,f));f.nativeVisible=true;assert(lease.presented(scope,f));
 Retirement r{scope,true,true,true,true,true,true,true,true,true};auto pending=r;pending.noDraftPending=false;assert(!lease.mayRetire(scope,f,pending));auto blocked=r;blocked.neverVisitedBrainSettingsCoding=false;assert(!lease.mayRetire(scope,f,blocked));assert(lease.mayRetire(scope,f,r));
 // Process IDs originate only from this fresh isolated local environment.
 // No generic process scan; hold own query handles so PID reuse cannot alias.
 struct Group {std::vector<LocalPreviewPort::RetirementProcess> members;~Group(){for(auto p:members)CloseHandle(p.handle);}} group;
 if(!p->fixtureRetirementProcesses(group.members))return 88;auto before=ownedSample(group.members);if(!before||!before->live)return 89;
 p->close();if(p->ready()||!safe()||!lease.retired(scope,f,r,true))return 90;p.reset();
 // Bounded wait for graceful owned process exit, never terminate WebView.
 auto expires=GetTickCount64()+8000;std::optional<OwnedSample> after;do{after=ownedSample(group.members);if(!after)return 91;if(!after->live)break;wait([&]{return GetTickCount64()>=expires;},100);}while(GetTickCount64()<expires);
 auto rootPrivate=before->privateBytes>=after->privateBytes?before->privateBytes-after->privateBytes:0;std::cout<<"OWNED_LOCAL_GROUP before_count="<<before->live<<" after_count="<<after->live<<" before_private="<<before->privateBytes<<" after_private="<<after->privateBytes<<" before_working="<<before->workingBytes<<" after_working="<<after->workingBytes<<" observed_private_reduction="<<rootPrivate<<"\n";
 assert(lease.beginRestore());assert(!lease.restored(true,true));assert(safe());DestroyWindow(h);blood_thread_leave();std::cout<<"PASS actual hidden owned DComp source boolean draft/empty/nofocus, visibility conceal and controller close; synthetic native owner lease only; no actual native presentation, no live resource benchmark or account\n";return 0;
