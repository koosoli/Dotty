// Offline Windows x64 measurement of the ONNX C ABI, no playback or remote input.
#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#include <onnxruntime_c_api.h>
#include <cmath>
#include <cstdio>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <vector>

using Clock = std::chrono::steady_clock;
static double elapsed(Clock::time_point start) {
    return std::chrono::duration<double, std::milli>(Clock::now()-start).count();
}
static void report(const char* label, double ms) {
    PROCESS_MEMORY_COUNTERS_EX m{};
    if(!GetProcessMemoryInfo(GetCurrentProcess(),(PROCESS_MEMORY_COUNTERS*)&m,sizeof m)) std::exit(4);
    printf("%s %.1f ms, WS %.1f MiB, private %.1f MiB, peak WS %.1f MiB\n",
           label,ms,m.WorkingSetSize/1048576.,m.PrivateUsage/1048576.,m.PeakWorkingSetSize/1048576.);
}
int main(int argc, char** argv) {
    if(argc!=2) return 2;
    const std::string lang(argv[1]);
    if(lang!="de" && lang!="en") return 2;
    report("baseline",0);
    auto start=Clock::now();
    auto dll=std::filesystem::absolute("runtime/onnxruntime/capi/onnxruntime.dll");
    auto module=LoadLibraryExW(dll.c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
    if(!module) return 3;
    auto base=reinterpret_cast<decltype(&OrtGetApiBase)>(GetProcAddress(module,"OrtGetApiBase"));
    if(!base) return 3;
    auto api=base()->GetApi(ORT_API_VERSION);
    if(!api) return 3;
    auto check=[&](OrtStatus* error) {
        if(error) {
            fprintf(stderr,"%s\n",api->GetErrorMessage(error));
            api->ReleaseStatus(error);
            std::exit(5);
        }
    };
    float style[256], speed=1;
    std::ifstream f(lang+".fixture",std::ios::binary);
    if(!f.read((char*)style,sizeof style)) return 6;
    std::vector<int64_t> ids;
    int64_t id;
    while(f.read((char*)&id,sizeof id)) {
        if(ids.size()>=353 || id<0 || id>255) return 6;
        ids.push_back(id);
    }
    if(ids.size()<4 || ids.front()!=0 || ids[ids.size()-2]!=10 || ids.back()!=0) return 6;
    OrtEnv* env{};
    OrtSessionOptions* options{};
    OrtSession* session{};
    OrtMemoryInfo* memory{};
    check(api->CreateEnv(ORT_LOGGING_LEVEL_ERROR,"nano-test",&env));
    check(api->CreateSessionOptions(&options));
    check(api->SetIntraOpNumThreads(options,2));
    check(api->SetInterOpNumThreads(options,1));
    check(api->AddSessionConfigEntry(options,"session.intra_op.allow_spinning","0"));
    check(api->DisableCpuMemArena(options));
    std::filesystem::path model("kitten_tts_2_nano_"+lang+"_int4.onnx");
    check(api->CreateSession(env,model.c_str(),options,&session));
    check(api->CreateCpuMemoryInfo(OrtDeviceAllocator,OrtMemTypeDefault,&memory));
    OrtValue* x[3]{};
    int64_t a[]={1,(int64_t)ids.size()}, b[]={1,256}, c[]={1};
    check(api->CreateTensorWithDataAsOrtValue(memory,ids.data(),ids.size()*8,a,2,ONNX_TENSOR_ELEMENT_DATA_TYPE_INT64,x));
    check(api->CreateTensorWithDataAsOrtValue(memory,style,sizeof style,b,2,ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT,x+1));
    check(api->CreateTensorWithDataAsOrtValue(memory,&speed,sizeof speed,c,1,ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT,x+2));
    const char* inputs[]={"input_ids","style","speed"};
    OrtAllocator* allocator{};
    check(api->GetAllocatorWithDefaultOptions(&allocator));
    char* name{};
    check(api->SessionGetOutputName(session,0,allocator,&name));
    report("loaded",elapsed(start));
    for(int i=0;i<4;i++){
        auto t=Clock::now();
        OrtValue* y{};
        check(api->Run(session,nullptr,inputs,x,3,&name,1,&y));
        report(i?"warm":"cold",elapsed(i?t:start));
        OrtTensorTypeAndShapeInfo* info{};
        check(api->GetTensorTypeAndShape(y,&info));
        ONNXTensorElementDataType type{};
        check(api->GetTensorElementType(info,&type));
        size_t count{};
        check(api->GetTensorShapeElementCount(info,&count));
        if(type!=ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT||count<2400||count>240000) return 7;
        float* pcm{};
        check(api->GetTensorMutableData(y,(void**)&pcm));
        double energy=0;
        for(size_t j=0;j<count;j++) energy+=pcm[j]*pcm[j];
        if(!std::isfinite(energy)||energy<0.001) return 7;
        if(!i)printf("PCM samples %zu\n",count);
        api->ReleaseTensorTypeAndShapeInfo(info);
        api->ReleaseValue(y);
    }
    allocator->Free(allocator,name);
    for(auto v:x)api->ReleaseValue(v);
    api->ReleaseMemoryInfo(memory);
    api->ReleaseSession(session);
    api->ReleaseSessionOptions(options);
    api->ReleaseEnv(env);
    FreeLibrary(module);
    report("released",elapsed(start));
}