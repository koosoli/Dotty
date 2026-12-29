// Fixture-only actual hidden layered renderer operations. Include in
// preview_visual.cpp after PreviewVisualHost methods; no real presentation.
#ifdef DOTTY_CONNECTED_SOURCE_FIXTURE
bool PreviewVisualHost::fixtureConnectedPrepare(const fs::path& dir,unsigned dpi){
 if(!impl_->visual||!impl_->interactive||impl_->shown||impl_->frame||GetCurrentThreadId()!=impl_->ownerThread||IsWindowVisible(impl_->visual)||IsWindowVisible(impl_->interactive)||GetFocus()==impl_->visual||GetFocus()==impl_->interactive||GetForegroundWindow()==impl_->visual||GetForegroundWindow()==impl_->interactive)return false;
 auto kit=std::make_unique<ConnectedFrameSet>();if(kit->prepare(dir,dpi)||!kit->fixturePrepare(dir,dpi))return false;
 for(unsigned ms:{0u,700u,1400u}){auto k=kit->key(ms);if(!k||k->phase!=6||k->dpi!=dpi||k->elapsed!=ms||k->source!=dotty_connected_current::visualToken)return false;auto f=kit->take(*k);if(!f||f->prem.empty()||f->mask.empty()||kit->take(*k)||!kit->put(*k,f)||f)return false;}
 impl_->connectedFixture=std::move(kit);return true;
}
unsigned PreviewVisualHost::fixtureConnectedDpi()const noexcept{
 if(!impl_->visual||!impl_->interactive||IsWindowVisible(impl_->visual)||IsWindowVisible(impl_->interactive))return 0;auto a=GetDpiForWindow(impl_->visual),b=GetDpiForWindow(impl_->interactive);return a==b&&(a==96||a==144)?a:0;
}
bool PreviewVisualHost::fixtureConnectedStage(unsigned ms,bool localConcealed){
 // localConcealed supplied only by actual hidden owned DComp fixture readback;
 // never a WebMessage privilege, no production method calls this seam.
 if(!localConcealed||!impl_->connectedFixture||impl_->shown||!impl_->visual||!impl_->interactive||GetCurrentThreadId()!=impl_->ownerThread||!fixtureConnectedDpi()||fixtureConnectedDpi()!=impl_->connectedFixture->dpi())return false;
 auto safe=[&]{return !IsWindowVisible(impl_->visual)&&!IsWindowVisible(impl_->interactive)&&GetFocus()!=impl_->visual&&GetFocus()!=impl_->interactive&&GetForegroundWindow()!=impl_->visual&&GetForegroundWindow()!=impl_->interactive&&(GetWindowLongPtrW(impl_->visual,GWL_EXSTYLE)&WS_EX_NOACTIVATE)&&(GetWindowLongPtrW(impl_->interactive,GWL_EXSTYLE)&WS_EX_NOACTIVATE);};if(!safe())return false;
 auto wanted=impl_->connectedFixture->key(ms);if(!wanted)return false;if(impl_->connectedFixtureFrame&&impl_->connectedFixtureKey==*wanted)return safe();auto next=impl_->connectedFixture->take(*wanted);if(!next)return false;
 // Actual same hidden HWNDs and bounded DPI dimensions. No ShowWindow,
 // SetFocus, SetForegroundWindow, pointer/capture or real desktop screenshot.
 Size dim=wanted->dpi==96?Size{194,261}:Size{291,392};Point origin{0,0};
 bool ok=SetWindowPos(impl_->visual,nullptr,0,0,dim.w,dim.h,SWP_NOMOVE|SWP_NOACTIVATE|SWP_NOZORDER|SWP_NOOWNERZORDER)&&SetWindowPos(impl_->interactive,nullptr,0,0,dim.w,dim.h,SWP_NOMOVE|SWP_NOACTIVATE|SWP_NOZORDER|SWP_NOOWNERZORDER)&&safe()&&next->visualDib.present(impl_->visual,origin)&&next->inputDib.present(impl_->interactive,origin)&&safe();
 if(!ok){if(impl_->connectedFixtureFrame){impl_->connectedFixtureFrame->visualDib.present(impl_->visual,origin);impl_->connectedFixtureFrame->inputDib.present(impl_->interactive,origin);}impl_->connectedFixture->put(*wanted,next);return false;}
 if(impl_->connectedFixtureFrame&&!impl_->connectedFixture->put(impl_->connectedFixtureKey,impl_->connectedFixtureFrame))return false;
 impl_->connectedFixtureKey=*wanted;impl_->connectedFixtureFrame=std::move(next);return safe();
}
void PreviewVisualHost::fixtureConnectedRelease()noexcept{if(impl_&&GetCurrentThreadId()==impl_->ownerThread&&!impl_->shown){impl_->connectedFixtureFrame.reset();impl_->connectedFixture.reset();impl_->connectedFixtureKey={};}}
#endif
