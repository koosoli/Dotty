// Optional Windows modifier-only chat shortcut. No suppression, logging,
 // text reconstruction, key output or data retention. Only a fixed CHAT event.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
struct State { unsigned held; bool armed; bool contaminated; ULONGLONG start; };
static State chord{};
static DWORD mainThread;
static constexpr unsigned lc=1,rc=2,la=4,ra=8,ls=16,rs=32;
static unsigned bit(DWORD vk){
 switch(vk){
  case VK_LCONTROL:return lc;case VK_RCONTROL:return rc;
  case VK_LMENU:return la;case VK_RMENU:return ra;
  case VK_LSHIFT:return ls;case VK_RSHIFT:return rs;
  default:return 0;
 }
}
static bool step(State& s,unsigned key,bool down,ULONGLONG now){
 if(!key){if(s.held)s.contaminated=true;return false;}
 if(down){
  if(!s.held){s.start=now;s.armed=false;s.contaminated=false;}
  s.held|=key;
  if(s.held&ra)s.contaminated=true; // Never trigger an AltGr sequence.
  if((s.held&(lc|rc))&&(s.held&la)&&(s.held&(ls|rs))&&!s.contaminated)s.armed=true;
  return false;
 }
 s.held&=~key;
 if(s.held)return false;
 const bool fire=s.armed&&!s.contaminated&&now>=s.start&&now-s.start<=1500;
 s.armed=false;s.contaminated=false;s.start=0;
 return fire;
}
static void emit(const char* line,DWORD n){DWORD written=0;WriteFile(GetStdHandle(STD_OUTPUT_HANDLE),line,n,&written,nullptr);}
static LRESULT CALLBACK hook(int n,WPARAM event,LPARAM value){
 if(n==HC_ACTION){
  auto* k=reinterpret_cast<KBDLLHOOKSTRUCT*>(value);
  if(!(k->flags&LLKHF_INJECTED)){
   const bool down=event==WM_KEYDOWN||event==WM_SYSKEYDOWN;
   const bool up=event==WM_KEYUP||event==WM_SYSKEYUP;
   if((down||up)&&step(chord,bit(k->vkCode),down,GetTickCount64()))emit("CHAT\n",5);
  }
 }
 return CallNextHookEx(nullptr,n,event,value);
}
static DWORD WINAPI watchParent(void*){
 char b;DWORD n;
 HANDLE input=GetStdHandle(STD_INPUT_HANDLE);
 while(ReadFile(input,&b,1,&n,nullptr)&&n){}
 PostThreadMessageW(mainThread,WM_QUIT,0,0);
 return 0;
}
static bool contains(const wchar_t* hay,const wchar_t* needle){
 for(;*hay;hay++){
  unsigned i=0;while(needle[i]&&hay[i]==needle[i])i++;
  if(!needle[i])return true;
 }
 return false;
}
static bool tests(){
 State s{};
 if(step(s,lc,true,1)||step(s,la,true,2)||step(s,ls,true,3)||step(s,ls,false,4)||step(s,la,false,5)||!step(s,lc,false,6))return false;
 if(step(s,lc,true,10)||step(s,la,true,11)||step(s,ls,true,12)||step(s,0,true,13)||step(s,ls,false,14)||step(s,la,false,15)||step(s,lc,false,16))return false;
 if(step(s,lc,true,20)||step(s,ra,true,21)||step(s,ls,true,22)||step(s,ls,false,23)||step(s,ra,false,24)||step(s,lc,false,25))return false;
 if(step(s,lc,true,30)||step(s,la,true,31)||step(s,ls,true,32)||step(s,ls,false,2000)||step(s,la,false,2001)||step(s,lc,false,2002))return false;
 return true;
}
extern "C" void entry(){
 if(contains(GetCommandLineW(),L"--self-test")){ExitProcess(tests()?0:1);}
 mainThread=GetCurrentThreadId();
 MSG msg;PeekMessageW(&msg,nullptr,WM_USER,WM_USER,PM_NOREMOVE);
 const DWORD keys[]={VK_LCONTROL,VK_RCONTROL,VK_LMENU,VK_RMENU,VK_LSHIFT,VK_RSHIFT};
 for(unsigned i=0;i<6;i++)if(GetAsyncKeyState(keys[i])&0x8000)chord.held|=bit(keys[i]);
 if(chord.held)chord.contaminated=true;
 HHOOK handle=SetWindowsHookExW(WH_KEYBOARD_LL,hook,GetModuleHandleW(nullptr),0);
 if(!handle){emit("ERROR\n",6);ExitProcess(2);}
 HANDLE parent=CreateThread(nullptr,0,watchParent,nullptr,0,nullptr);
 if(!parent){UnhookWindowsHookEx(handle);ExitProcess(3);}
 CloseHandle(parent);
 emit("READY\n",6);
 while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}
 UnhookWindowsHookEx(handle);ExitProcess(0);
}
