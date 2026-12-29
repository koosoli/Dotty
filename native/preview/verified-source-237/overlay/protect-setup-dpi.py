import pathlib
p=pathlib.Path('.')
def once(s,old,new):
 assert s.count(old)==1,(old[:90],s.count(old))
 return s.replace(old,new,1)
for name in ('preview-main.cpp','preview-main-revision-fixture.cpp'):
 f=p/name;s=f.read_text(encoding='utf-8-sig')
 s=once(s,'  return google_signin_visible();\n }\n void layout(){','  return google_signin_guidance();\n }\n void layout(){')
 s=once(s,' bool google_signin_visible()const{return current_auth_provider()==dotty_nav_diagnostic::Provider::google;}',''' bool google_signin_visible()const{return current_auth_provider()==dotty_nav_diagnostic::Provider::google;}
 // Layout-only presentation fact, never accepted as auth or action authority:
 // avoids hiding Google guidance when its help makes a very small body unusable.
 bool google_signin_guidance()const{using namespace dotty_nav_diagnostic;return google_signin_visible()||(official_visible_&&window_&&IsWindowVisible(window_)&&web_&&provider(view_source(web_.Get()))==Provider::google);}''')
 s=once(s,'if(controller_){if(!q.body.valid()||(official_visible_&&GetClientRect(window_,&r)&&!IsWindowVisible(window_)&&!hidden_test_mode()))controller_->put_IsVisible(FALSE);else{RECT b=q.body.rect();if(FAILED(controller_->put_Bounds(b)))controller_->put_IsVisible(FALSE);else if(official_visible_)controller_->put_IsVisible(TRUE);}}',
 '''if(controller_){bool usable=q.body.valid()&&q.body.w>=dotty_setup::sc(220,dpi)&&q.body.h>=dotty_setup::sc(120,dpi);if(!usable||!official_visible_||!IsWindowVisible(window_)||IsIconic(window_))controller_->put_IsVisible(FALSE);else{RECT b=q.body.rect();if(FAILED(controller_->put_Bounds(b)))controller_->put_IsVisible(FALSE);else controller_->put_IsVisible(TRUE);}}
  EnableWindow(setup_other_signin_,google_signin_visible());''')
 s=once(s,'window_=CreateWindowExW(0,c.lpszClassName,L"Dotty | Personal Dot",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,CW_USEDEFAULT,CW_USEDEFAULT,760,680,nullptr,nullptr,i,this);if(!window_)return 2;',
 '''window_=CreateWindowExW(0,c.lpszClassName,L"Dotty | Personal Dot",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,CW_USEDEFAULT,CW_USEDEFAULT,760,680,nullptr,nullptr,i,this);if(!window_)return 2;
  // Default is a real DPI-scaled client and fits the current work area.
  // Never resize after credentials are entered; only initial owner HWND.
  RECT actual{};if(GetWindowRect(window_,&actual)){auto m=monitor({actual.left,actual.top});auto dpi=m.dpi?m.dpi:96;RECT desired{0,0,dotty_setup::sc(760,dpi),dotty_setup::sc(680,dpi)};if(AdjustWindowRectExForDpi(&desired,WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,FALSE,0,dpi)){int w=std::min<int>(desired.right-desired.left,m.work.right-m.work.left),h=std::min<int>(desired.bottom-desired.top,m.work.bottom-m.work.top);if(w>0&&h>0){int x=std::clamp<int>(actual.left,m.work.left,m.work.right-w),y=std::clamp<int>(actual.top,m.work.top,m.work.bottom-h);SetWindowPos(window_,nullptr,x,y,w,h,SWP_NOZORDER|SWP_NOACTIVATE);}}}'''.replace('std::min<int>','(std::min<int>)'))
 f.write_text(s,encoding='utf-8',newline='\n')
print('Stable display-only Google guidance and actual authority, default setup DPI client')