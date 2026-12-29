#pragma once
#include "tts-session.hpp"
extern "C" {
int dotty_audio_job_start(const std::uint8_t*,std::size_t,unsigned);
int dotty_audio_job_poll(std::uint8_t*,std::size_t,unsigned);
int dotty_audio_job_cancel(void);
int dotty_audio_job_owned(void);
int dotty_sapi_list(std::uint8_t*,std::size_t);
#include "adapters/audio_sink.h"
}
namespace dotty_tts {
// Single exact memory worker adapter. Fixture allowlist is intentionally only
// prior locally vetted voice labels. Runtime must separately prove token ID and
// offline locality for additional voices. No command, text or file from IPC.
class MemorySapi final:public WindowsWorker {
    Vec out_;
    static bool equal(std::span<const std::uint16_t> v,std::string_view s){if(v.size()!=s.size())return false;for(std::size_t i=0;i<v.size();++i)if(v[i]!=static_cast<unsigned char>(s[i]))return false;return true;}
public:
    bool owned() const override{return dotty_audio_job_owned()!=0;}
    bool start(const Voice& v,std::span<const std::uint16_t> t,RenderLimits lim) override{
        if(owned()||!((equal(v.label,"Microsoft Hedda Desktop")&&equal(v.locale,"de-DE"))||(equal(v.label,"Microsoft David Desktop")&&equal(v.locale,"en-US"))))return false;
        auto frame=dsr_frame(v,t,lim);if(!frame)return false;erase(out_);out_.resize(static_cast<std::size_t>(lim.cap)+46);
        const auto started=dotty_audio_job_start(frame->data(),frame->size(),lim.timeout_ms);erase(*frame);if(started!=1&&!owned())erase(out_);return started==1;
    }
    RenderResult poll() override{
        if(!owned()||out_.empty())return {RenderStatus::failure,{}};const auto n=dotty_audio_job_poll(out_.data(),out_.size(),10);
        if(n==0)return {RenderStatus::pending,{}};if(owned())return {RenderStatus::quarantine,{}};
        if(n<48||static_cast<std::size_t>(n)>out_.size()){erase(out_);return {RenderStatus::failure,{}};}
        out_.resize(static_cast<std::size_t>(n));return {RenderStatus::success,std::move(out_)};
    }
    void cancel() override{if(owned())dotty_audio_job_cancel();if(!owned())erase(out_);}
};
// Same sink ABI; the test links fake_sink.c only. Physical WASAPI adapter is
// compiled into a separate object solely for interface/type verification.
class SinkAdapter:public AudioSink {
public:
    int open(std::uint64_t t,unsigned rate) override{return dotty_sink_open(t,1,rate,1,16);}
    int write(std::uint64_t t,std::uint64_t off,Bytes b) override{return dotty_sink_write(t,off,b.data(),b.size());}
    int end(std::uint64_t t) override{return dotty_sink_end(t);}
    int poll(std::uint64_t t) override{return dotty_sink_poll(t);}
    int cancel(std::uint64_t t) override{return dotty_sink_cancel(t);}
    std::uint64_t owned() const override{return dotty_sink_owned();}
};
}
