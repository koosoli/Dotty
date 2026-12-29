#define NOMINMAX
#include <windows.h>
#include <cstdio>
#include <cstring>
#include <string>
// Fixed synthetic worker only. No project content, tool invocation, network.
int wmain(int argc,wchar_t**argv){
 if(argc!=2)return 99;
 auto mode=argv[1];
 if(!wcscmp(mode,L"--success")){fputs("fixture ok\n",stdout);fputs("fixture diagnostic\n",stderr);return 0;}
 if(!wcscmp(mode,L"--error")){fputs("fixture failed\n",stderr);return 7;}
 if(!wcscmp(mode,L"--flood")){for(int i=0;i<8192;i++)fputc('x',stderr);fflush(stderr);Sleep(100);return 0;}
 if(!wcscmp(mode,L"--sleep")||!wcscmp(mode,L"--timeout")||!wcscmp(mode,L"--child")){Sleep(30000);return 0;}
 if(!wcscmp(mode,L"--tree")){
  wchar_t path[32768]{};auto n=GetModuleFileNameW(nullptr,path,32768);if(!n||n>=32768)return 97;
  std::wstring cmd=L"\""+std::wstring(path)+L"\" --child";STARTUPINFOW si{sizeof si};PROCESS_INFORMATION pi{};
  if(!CreateProcessW(path,cmd.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&si,&pi))return 98;
  printf("child=%lu\n",pi.dwProcessId);fflush(stdout);CloseHandle(pi.hThread);CloseHandle(pi.hProcess);Sleep(30000);return 0;
 }return 96;
}
