#define DOTTY_PREVIEW_HOST_FIXTURE 1
#define DOTTY_VISUAL_TAP_FIXTURE 1
#include "preview-main-revision-fixture.cpp"
// The two test roles run in fresh separate hidden processes/profile roots.
// This keeps exact production transition code but eliminates cross-fixture
// synthetic mouse/focus state. No actual user account or real window.
static int child_fixture(std::wstring_view mode,std::wstring const& profile){
 wchar_t module[32768]{};auto n=GetModuleFileNameW(nullptr,module,32768);if(!n||n>=32768||profile.find(L'"')!=std::wstring::npos||GetFileAttributesW(profile.c_str())!=INVALID_FILE_ATTRIBUTES)return 2;
 std::wstring cmd=L"\""+std::wstring(module)+L"\" "+std::wstring(mode)+L" \""+profile+L"\"";
 STARTUPINFOW si{};si.cb=sizeof(si);si.dwFlags=STARTF_USESHOWWINDOW|STARTF_USESTDHANDLES;si.wShowWindow=SW_HIDE;si.hStdInput=GetStdHandle(STD_INPUT_HANDLE);si.hStdOutput=GetStdHandle(STD_OUTPUT_HANDLE);si.hStdError=GetStdHandle(STD_ERROR_HANDLE);PROCESS_INFORMATION pi{};
 if(!CreateProcessW(module,cmd.data(),nullptr,nullptr,TRUE,CREATE_NO_WINDOW,nullptr,nullptr,&si,&pi))return 2;Handle process(pi.hProcess),thread(pi.hThread);auto wait=WaitForSingleObject(process.h,120000);if(wait!=WAIT_OBJECT_0){TerminateProcess(process.h,2);WaitForSingleObject(process.h,1000);return 2;}DWORD exit=2;return GetExitCodeProcess(process.h,&exit)?int(exit):2;
}
int wmain(int argc,wchar_t**argv){
 if(argc==2){auto c=child_fixture(L"--cold-lazy",std::wstring(argv[1])+L"-cold");if(c)return c;auto stale=child_fixture(L"--cold-stale",std::wstring(argv[1])+L"-cold-stale");if(stale)return stale;auto retire=child_fixture(L"--warm-retire",std::wstring(argv[1])+L"-retire");if(retire)return retire;auto reopen=child_fixture(L"--warm-reopen",std::wstring(argv[1])+L"-retire-reopen");if(reopen)return reopen;auto quit=child_fixture(L"--cold-quit",std::wstring(argv[1])+L"-quit");if(quit)return quit;auto layout=child_fixture(L"--layout-diag",std::wstring(argv[1])+L"-layout-diag");if(layout)return layout;auto a=child_fixture(L"--close",argv[1]);if(a)return a;return child_fixture(L"--receive",std::wstring(argv[1])+L"-receive");}
 if(argc!=3||(std::wstring_view(argv[1])!=L"--close"&&std::wstring_view(argv[1])!=L"--receive"&&std::wstring_view(argv[1])!=L"--cold-lazy"&&std::wstring_view(argv[1])!=L"--cold-stale"&&std::wstring_view(argv[1])!=L"--warm-retire"&&std::wstring_view(argv[1])!=L"--warm-reopen"&&std::wstring_view(argv[1])!=L"--cold-quit"&&std::wstring_view(argv[1])!=L"--layout-diag"))return 2;
 winrt::init_apartment(winrt::apartment_type::single_threaded);if(blood_thread_enter()!=0)return 2;int result=2;{auto host=std::make_shared<PreviewHost>();result=host->hiddenPanelFixture(GetModuleHandleW(nullptr),argv[2],std::wstring_view(argv[1])==L"--receive",std::wstring_view(argv[1])==L"--cold-lazy",std::wstring_view(argv[1])==L"--cold-stale",std::wstring_view(argv[1])==L"--warm-retire",std::wstring_view(argv[1])==L"--warm-reopen",std::wstring_view(argv[1])==L"--cold-quit",std::wstring_view(argv[1])==L"--layout-diag");}blood_thread_leave();return result;
}
