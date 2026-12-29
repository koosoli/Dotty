#define DOTTY_PREVIEW_HOST_FIXTURE 1
#define DOTTY_VISUAL_TAP_FIXTURE 1
#include "preview-main.cpp"
int wmain(int argc,wchar_t**argv){if(argc!=2)return 1;winrt::init_apartment(winrt::apartment_type::single_threaded);if(blood_thread_enter()!=0)return 2;int c=2;{auto host=std::make_shared<PreviewHost>();c=host->hiddenOfficialReleaseFixture(GetModuleHandleW(nullptr),argv[1]);}blood_thread_leave();return c;}