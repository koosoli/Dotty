// Single-use local audio worker. Text enters via stdin only.
#define NOMINMAX
#include <windows.h>
#include <mmsystem.h>
#include <filesystem>
#include <iostream>
#include <vector>
#include <fcntl.h>
#include <io.h>
#include <cstdint>
#include <cstring>
#pragma comment(lib,"winmm.lib")
int main(int argc,char** argv){
    wchar_t path[32768];
    auto count=GetModuleFileNameW(nullptr,path,32768);
    if(!count||count>=32768)return 1;
    const auto dir=std::filesystem::path(path).parent_path();
    auto module=LoadLibraryExW((dir/L"DottyNano.dll").c_str(),nullptr,
        LOAD_LIBRARY_SEARCH_SYSTEM32|LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR);
    if(!module)return 2;
    using Render=unsigned(*)(const wchar_t*,const wchar_t*,int16_t*,unsigned);
    auto render=reinterpret_cast<Render>(GetProcAddress(module,"nano_de"));
    if(!render)return 3;
    _setmode(_fileno(stdin),_O_BINARY);
    wchar_t text[351]{};
    std::cin.read(reinterpret_cast<char*>(text),sizeof text);
    const auto bytes=std::cin.gcount();
    if(bytes<2||bytes%2||bytes>=sizeof text||wcslen(text)!=bytes/2)return 4;
    constexpr unsigned capacity=24000*60;
    std::vector<int16_t> wave(22+capacity);
    auto samples=render(dir.c_str(),text,wave.data()+22,capacity);
    if(samples<1200||samples>capacity)return 5;
    const uint32_t header[]={0x46464952,36+2*samples,0x45564157,0x20746d66,16,
        0x10001,24000,48000,0x100002,0x61746164,2*samples};
    memcpy(wave.data(),header,sizeof header);
    if(argc==2&&strcmp(argv[1],"--render")==0){
        _setmode(_fileno(stdout),_O_BINARY);
        std::cout.write(reinterpret_cast<char*>(wave.data()),44+2*samples);
        return std::cout?0:6;
    }
    return PlaySoundW(reinterpret_cast<LPCWSTR>(wave.data()),nullptr,
        SND_MEMORY|SND_NODEFAULT|SND_SYNC)?0:7;
}
