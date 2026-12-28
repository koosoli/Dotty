// Optional CPU-only German renderer. No network, playback or persistent session.
#define NOMINMAX
#define ORT_API_MANUAL_INIT
#include <windows.h>
#include <onnxruntime_cxx_api.h>
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <map>
#include "nano_map.h"
using std::wstring;
using Ids = std::vector<int64_t>;
namespace {
wstring cardinal(unsigned n) {
    static const wchar_t* belowTwenty[]={L"null",L"eins",L"zwei",L"drei",L"vier",L"fünf",L"sechs",L"sieben",L"acht",L"neun",L"zehn",L"elf",L"zwölf",L"dreizehn",L"vierzehn",L"fünfzehn",L"sechzehn",L"siebzehn",L"achtzehn",L"neunzehn"};
    static const wchar_t* tens[]={L"",L"",L"zwanzig",L"dreißig",L"vierzig",L"fünfzig",L"sechzig",L"siebzig",L"achtzig",L"neunzig"};
    if(n<20)return belowTwenty[n];
    if(n<100)return (n%10==0?wstring():wstring(n%10==1?L"ein":belowTwenty[n%10])+L"und")+tens[n/10];
    unsigned d=n>=1000?1000:100;
    return wstring(n/d==1?L"ein":belowTwenty[n/d])+(d==1000?L"tausend":L"hundert")+(n%d?cardinal(n%d):L"");
}

void append_word(const wstring& word, Ort::Session& session, Ort::MemoryInfo& mem, Ids& ids) {
    if(word.empty()||word.size()>40)throw 1;
    Ids chars;
    for(auto c:word)chars.push_back(letters.at(c));
    int64_t shape[]={1,(int64_t)chars.size()};
    auto input=Ort::Value::CreateTensor<int64_t>(mem,chars.data(),chars.size(),shape,2);
    const char* in="chars";const char* out="logp";
    auto y=session.Run(Ort::RunOptions{nullptr},&in,&input,1,&out,1);
    auto dims=y[0].GetTensorTypeAndShapeInfo().GetShape();
    if(dims.size()!=3||dims[0]!=1||dims[2]!=std::size(units)+1)throw 2;
    auto row=y[0].GetTensorData<float>();
    int64_t last=-1;
    size_t before=ids.size();
    for(int64_t i=0;i<dims[1];i++,row+=dims[2]){
        int64_t index=std::max_element(row,row+dims[2])-row;
        if(index!=last && index!=dims[2]-1){
            for(auto v:units[index]){
                if(v<0)throw 3;
                ids.push_back(v);
            }
        }
        last=index;
    }
    if(before==ids.size())throw 4;
}

Ids encode(const wstring& text,Ort::Session& g2p,Ort::MemoryInfo& mem) {
    Ids ids{0};
    const wstring punctuation=L".,!?;:";
    const auto digit=[](wchar_t c){return c>=L'0'&&c<=L'9';};
    size_t i=0;
    bool hasWord=false;
    while(i<text.size()){
        wchar_t c=text[i];
        if(iswspace(c)){
            if(ids.size()>1&&ids.back()!=symbols.at(L' '))ids.push_back(symbols.at(L' '));
            ++i;
        }else if(punctuation.find(c)!=wstring::npos){
            ids.push_back(symbols.at(c));++i;
        }else{
            auto begin=i;
            wstring word;
            if(digit(c)){
                if(i&&!iswspace(text[i-1]))throw 5;
                while(i<text.size()&&digit(text[i]))++i;
                if(i-begin>4||(i-begin>1&&c=='0'))throw 5;
                if(i<text.size()&&!iswspace(text[i])&&(punctuation.find(text[i])==wstring::npos||
                   (i+1<text.size()&&!iswspace(text[i+1]))))throw 5;
                word=cardinal(std::stoul(text.substr(begin,i-begin)));
            }else{
                while(i<text.size()&&letters.count(text[i])&&!digit(text[i])&&
                      punctuation.find(text[i])==wstring::npos&&text[i]!=L'-'&&text[i]!=L'\'')++i;
                if(i==begin)throw 6;
                word=text.substr(begin,i-begin);
            }
            append_word(word,g2p,mem,ids);
            hasWord=true;
        }
        if(ids.size()>351)throw 7;
    }
    if(!hasWord)throw 8;
    ids.push_back(10);ids.push_back(0);
    return ids;
}
}

extern "C" __declspec(dllexport) unsigned nano_de(const wchar_t* folder,const wchar_t* text,
                                                  int16_t* dst,unsigned capacity) noexcept {
    try {
        if(!text||!folder||!dst||wcslen(text)>350)return 0;
        const std::filesystem::path dir(folder);
        auto module=LoadLibraryExW((dir/L"onnxruntime.dll").c_str(),nullptr,
            LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
        if(!module)return 0;
        struct Cleanup{ HMODULE h; ~Cleanup(){FreeLibrary(h);} } cleanup{module};
        auto base=reinterpret_cast<decltype(&OrtGetApiBase)>(GetProcAddress(module,"OrtGetApiBase"));
        if(!base||!base()->GetApi(ORT_API_VERSION))return 0;
        Ort::InitApi(base()->GetApi(ORT_API_VERSION));
        Ort::Env env(ORT_LOGGING_LEVEL_ERROR,"dotty-nano");
        Ort::SessionOptions opts;
        opts.SetIntraOpNumThreads(2).SetInterOpNumThreads(1).DisableCpuMemArena();
        opts.AddConfigEntry("session.intra_op.allow_spinning","0");
        auto mem=Ort::MemoryInfo::CreateCpu(OrtDeviceAllocator,OrtMemTypeDefault);
        Ids ids;
        {
            Ort::Session g2p(env,(dir/L"ap-apptor-g2p-de.onnx").c_str(),opts);
            ids=encode(text,g2p,mem);
        }
        float style[256],speed=1;
        std::ifstream file(dir/L"anna.f32",std::ios::binary);
        if(!file.seekg((ids.size()-1)*sizeof style).read((char*)style,sizeof style))return 0;
        Ort::Session nano(env,(dir/L"kitten_tts_2_nano_de_int4.onnx").c_str(),opts);
        int64_t a[]={1,(int64_t)ids.size()},b[]={1,256},c[]={1};
        Ort::Value x[]={Ort::Value::CreateTensor<int64_t>(mem,ids.data(),ids.size(),a,2),
                        Ort::Value::CreateTensor<float>(mem,style,256,b,2),
                        Ort::Value::CreateTensor<float>(mem,&speed,1,c,1)};
        const char* inputs[]={"input_ids","style","speed"};
        auto name=nano.GetOutputNameAllocated(0,Ort::AllocatorWithDefaultOptions{});
        const char* output=name.get();
        auto y=nano.Run(Ort::RunOptions{nullptr},inputs,x,3,&output,1);
        auto size=y[0].GetTensorTypeAndShapeInfo().GetElementCount();
        if(size>capacity||size<1200)return 0;
        auto wave=y[0].GetTensorData<float>();
        float peak=0;
        for(size_t i=0;i<size;i++){
            if(!std::isfinite(wave[i]))return 0;
            peak=std::max(peak,std::abs(wave[i]));
            dst[i]=(int16_t)(std::clamp(wave[i],-1.f,1.f)*32767);
        }
        return peak>0.01f?unsigned(size):0;
    }catch(...){return 0;}
}