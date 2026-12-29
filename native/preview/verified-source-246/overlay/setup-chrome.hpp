#pragma once
#include <windows.h>
#include <algorithm>
#include <array>
#include <string_view>
#include <string>
namespace dotty_setup {
inline constexpr COLORREF bg=RGB(32,27,42),ink=RGB(26,21,36),card=RGB(48,39,65),edge=RGB(102,83,136),accent=RGB(198,169,246),text=RGB(239,231,252),muted=RGB(187,173,207),disabled=RGB(125,112,148);
struct Box {int x{},y{},w{},h{};RECT rect()const noexcept{return {x,y,x+w,y+h};}bool valid()const noexcept{return w>0&&h>0;}};
struct Plan {Box title,step,back,connect,remember,advanced,rememberFeedback,status,help,otherSignin,signinHelpLink,releaseWarning,releaseSignin,browserWarning,browserOpen,route,official,refresh,body,draft,send,approveEdit,approveYes,approveNo;bool advancedOpen{},fallbackChat{},approval{},narrow{},google{},routeFeedback{},routeAttention{},releaseAvailable{},browserAvailable{};};
inline int sc(int v,unsigned dpi)noexcept{return MulDiv(v,int(dpi?dpi:96),96);}
inline Plan arrange(int physicalW,int physicalH,unsigned dpi,bool advanced,bool fallback,bool approval,bool google=false,bool routeFeedback=false,bool routeAttention=false,bool releaseAvailable=false,bool browserAvailable=false)noexcept{
 // A real client rect, not assumed minimum: never place any child beyond it.
 const int w=(std::max)(0,physicalW),h=(std::max)(0,physicalH),m=sc(16,dpi),gap=sc(8,dpi),button=sc(34,dpi);
 auto box=[&](int x,int y,int bw,int bh){x=std::clamp(x,0,w);y=std::clamp(y,0,h);return Box{x,y,std::clamp(bw,0,w-x),std::clamp(bh,0,h-y)};};
 Plan q;q.advancedOpen=advanced;q.fallbackChat=fallback;q.approval=approval;q.google=google;q.routeFeedback=routeFeedback;q.routeAttention=routeAttention;q.releaseAvailable=releaseAvailable;q.browserAvailable=browserAvailable;q.narrow=w<sc(650,dpi);
 const int width=(std::max)(0,w-2*m);int y=m;
 if(!q.narrow){const int cw=sc(170,dpi),bw=sc(142,dpi);q.title=box(m,y,width-cw-bw-2*gap,sc(28,dpi));q.step=box(m,y+sc(31,dpi),width-cw-bw-2*gap,sc(24,dpi));q.connect=box(w-m-cw,y+sc(5,dpi),cw,button);q.back=box(w-m-cw-gap-bw,y+sc(5,dpi),bw,button);y+=sc(60,dpi);}
 else {q.title=box(m,y,width,sc(28,dpi));q.step=box(m,y+sc(30,dpi),width,sc(20,dpi));y+=sc(55,dpi);int split=(std::max)(0,(width-gap)/2);q.back=box(m,y,split,button);q.connect=box(m+split+gap,y,width-split-gap,button);y+=button+gap;}
 const int aw=sc(126,dpi);q.remember=box(m,y,(std::max)(0,width-aw-gap),sc(28,dpi));q.advanced=box(w-m-aw,y,aw,sc(28,dpi));y+=sc(34,dpi);
 if(routeFeedback){int rh=routeAttention?(q.narrow?62:42):(q.narrow?42:25);q.rememberFeedback=box(m,y,width,sc(rh,dpi));y+=sc(rh+5,dpi);}
 q.status=box(m,y,width,sc(q.narrow?62:42,dpi));y+=sc(q.narrow?68:48,dpi);
 if(google){if(q.narrow){q.help=box(m,y,width,sc(63,dpi));y+=sc(67,dpi);int choice=(std::max)(0,(width-gap)/2);q.otherSignin=box(m,y,choice,button);q.signinHelpLink=box(m+choice+gap,y,width-choice-gap,button);y+=button+gap;}else{int ww=sc(190,dpi);q.help=box(m,y,width-ww-gap,sc(65,dpi));q.otherSignin=box(w-m-ww,y,ww,sc(30,dpi));q.signinHelpLink=box(w-m-ww,y+sc(35,dpi),ww,sc(30,dpi));y+=sc(71,dpi);}}
 if(browserAvailable){q.browserWarning=box(m,y,width,sc(q.narrow?42:25,dpi));y+=sc(q.narrow?47:30,dpi);}
 if(releaseAvailable){if(q.narrow){q.releaseWarning=box(m,y,width,sc(42,dpi));y+=sc(46,dpi);q.releaseSignin=box(m,y,width,button);y+=button+gap;}else{int ww=sc(190,dpi);q.releaseWarning=box(m,y,width-ww-gap,sc(42,dpi));q.releaseSignin=box(w-m-ww,y,ww,button);y+=sc(48,dpi);}}
 if(advanced){q.route=box(m,y,width,sc(30,dpi));y+=sc(36,dpi);int half=(std::max)(0,(width-gap)/2);q.official=box(m,y,half,sc(30,dpi));q.refresh=box(m+half+gap,y,width-half-gap,sc(30,dpi));y+=sc(38,dpi);}
 int bottom=h-m;if(approval){int top=(std::max)(y,bottom-sc(106,dpi));q.approveEdit=box(m,top,width,sc(66,dpi));q.approveYes=box(w-m-sc(194,dpi),top+sc(72,dpi),sc(94,dpi),sc(30,dpi));q.approveNo=box(w-m-sc(92,dpi),top+sc(72,dpi),sc(92,dpi),sc(30,dpi));bottom=(std::max)(y,top-gap);}
 if(fallback){int top=(std::max)(y,bottom-sc(56,dpi));q.draft=box(m,top,width-sc(86,dpi),sc(56,dpi));q.send=box(w-m-sc(80,dpi),top,sc(80,dpi),sc(56,dpi));bottom=(std::max)(y,top-gap);}
 q.body=box(m,y,width,(std::max)(0,bottom-y));return q;
}
inline void fill(HDC dc,RECT r,COLORREF c){HBRUSH b=CreateSolidBrush(c);if(b){FillRect(dc,&r,b);DeleteObject(b);}}
inline void line(HDC dc,RECT r,COLORREF c){fill(dc,r,c);}
// Crisp two-step pixel corners with readable native text, no bitmap asset or
// fake login. Standard BUTTON owner still supplies keyboard/accessibility.
inline void pixel_card(HDC dc,RECT r,unsigned dpi,COLORREF border,COLORREF body){int a=(std::max)(1,sc(2,dpi));if(r.right-r.left<4*a||r.bottom-r.top<4*a){fill(dc,r,body);return;}
 fill(dc,{r.left+a,r.top,r.right-a,r.bottom},border);fill(dc,{r.left,r.top+a,r.right,r.bottom-a},border);
 fill(dc,{r.left+2*a,r.top+a,r.right-2*a,r.bottom-a},body);fill(dc,{r.left+a,r.top+2*a,r.right-a,r.bottom-2*a},body);
}
inline void draw_button(DRAWITEMSTRUCT const& d,unsigned dpi,HFONT font,bool primary){auto r=d.rcItem;fill(d.hDC,r,bg);COLORREF base=(d.itemState&ODS_DISABLED)?card:primary?accent:card;COLORREF fore=(d.itemState&ODS_DISABLED)?disabled:primary?ink:text;if(d.itemState&ODS_SELECTED){base=primary?RGB(161,134,212):RGB(62,50,82);}
 pixel_card(d.hDC,r,dpi,(d.itemState&ODS_DISABLED)?RGB(72,63,90):primary?RGB(219,201,255):edge,base);wchar_t label[160]{};GetWindowTextW(d.hwndItem,label,160);auto old=SelectObject(d.hDC,font?font:GetStockObject(DEFAULT_GUI_FONT));SetBkMode(d.hDC,TRANSPARENT);SetTextColor(d.hDC,fore);auto inner=r;InflateRect(&inner,-sc(8,dpi),-sc(2,dpi));DrawTextW(d.hDC,label,-1,&inner,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS|DT_NOPREFIX);SelectObject(d.hDC,old);if(d.itemState&ODS_FOCUS){InflateRect(&r,-sc(4,dpi),-sc(4,dpi));DrawFocusRect(d.hDC,&r);}}
struct Fonts {HFONT title{},body{},button{};unsigned dpi{};std::wstring privatePath;~Fonts(){reset();if(!privatePath.empty())RemoveFontResourceExW(privatePath.c_str(),FR_PRIVATE,nullptr);}void reset(){for(auto f:{title,body,button})if(f)DeleteObject(f);title=body=button=nullptr;}
 void init(unsigned d,std::wstring_view path={}){if(!privatePath.size()&&!path.empty()&&AddFontResourceExW(std::wstring(path).c_str(),FR_PRIVATE,nullptr))privatePath=path;if(dpi==d&&body&&title&&button)return;reset();dpi=d;auto make=[&](int px,int weight,const wchar_t* name){return CreateFontW(-sc(px,d),0,0,0,weight,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,name);};title=make(24,FW_BOLD,privatePath.empty()?L"Segoe UI":L"Dotty Pixels");body=make(14,FW_NORMAL,L"Segoe UI");button=make(14,FW_SEMIBOLD,L"Segoe UI");}
};
} // namespace
