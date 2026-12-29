#pragma once
#include "voice-host.hpp"
#include <algorithm>
#include <limits>
#include <functional>
namespace dotty_tts {
using namespace dotty_voice_host;
using Vec=std::vector<std::uint8_t>;
struct RenderLimits {std::uint32_t cap=2097152,timeout_ms=90000;};
inline bool utf16_valid(std::span<const std::uint16_t> s,bool text){
    if(s.empty())return false;for(std::size_t i=0;i<s.size();++i){auto c=s[i];if(c==0||c==0xfffe||c==0xffff||(c<32&&!(text&&(c==9||c==10||c==13))))return false;
        if(c>=0xd800&&c<=0xdbff){if(++i>=s.size()||s[i]<0xdc00||s[i]>0xdfff)return false;}else if(c>=0xdc00&&c<=0xdfff)return false;
    }return true;
}
inline void put16(Vec& b,std::size_t p,std::uint16_t x){b[p]=static_cast<std::uint8_t>(x);b[p+1]=static_cast<std::uint8_t>(x>>8);}
inline void put32(Vec& b,std::size_t p,std::uint32_t x){put16(b,p,static_cast<std::uint16_t>(x));put16(b,p+2,static_cast<std::uint16_t>(x>>16));}
inline std::optional<Vec> dsr_frame(const Voice& voice,std::span<const std::uint16_t> text,RenderLimits lim){
    const auto& a=voice.label;const auto& l=voice.locale;if(a.size()>256||l.size()>64||text.size()>512||!utf16_valid(a,false)||!utf16_valid(l,false)||!utf16_valid(text,true)||lim.cap<2||lim.cap>2097152||(lim.cap&1)||!lim.timeout_ms||lim.timeout_ms>120000)return std::nullopt;
    Vec b(24+2*(a.size()+l.size()+text.size()));b[0]='D';b[1]='S';b[2]='R';b[3]='1';put16(b,4,static_cast<std::uint16_t>(a.size()));put16(b,6,static_cast<std::uint16_t>(l.size()));put16(b,8,static_cast<std::uint16_t>(text.size()));put16(b,10,0);put16(b,12,100);put16(b,14,1);put32(b,16,lim.cap);put32(b,20,0);
    std::size_t p=24;for(auto part:{std::span<const std::uint16_t>(a),std::span<const std::uint16_t>(l),text})for(auto c:part){put16(b,p,c);p+=2;}return b;
}
inline bool sapi_wave(Bytes b){
    if(b.size()<48||b.size()>2097152+46||b.size()%2)return false;const auto eq=[&](std::size_t at,std::string_view x){for(std::size_t i=0;i<x.size();++i)if(b[at+i]!=static_cast<unsigned char>(x[i]))return false;return true;};
    return eq(0,"RIFF")&&le32(b,4)==b.size()-8&&eq(8,"WAVEfmt ")&&le32(b,16)==18&&le16(b,20)==1&&le16(b,22)==1&&le32(b,24)==22050&&le32(b,28)==44100&&le16(b,32)==2&&le16(b,34)==16&&le16(b,36)==0&&eq(38,"data")&&le32(b,42)==b.size()-46;
}
template<class T> inline void erase(std::vector<T>& b){volatile T* p=b.data();for(std::size_t i=0;i<b.size();++i)p[i]=T{};b.clear();}
enum class RenderStatus {pending,success,known_empty,failure,quarantine};
struct RenderResult {RenderStatus status;Vec wave;};
// Trusted host-private adapters, not IPC. Native SAPI worker is actual memory
// renderer; Nano worker interface only (fake in this checkpoint).
struct WindowsWorker {virtual ~WindowsWorker()=default;virtual bool start(const Voice&,std::span<const std::uint16_t>,RenderLimits)=0;virtual RenderResult poll()=0;virtual void cancel()=0;virtual bool owned() const=0;};
struct NanoWorker {virtual ~NanoWorker()=default;virtual bool start(const NanoRender&)=0;virtual RenderResult poll()=0;virtual void cancel()=0;virtual bool owned() const=0;};
struct AudioSink {virtual ~AudioSink()=default;virtual int open(std::uint64_t,unsigned)=0;virtual int write(std::uint64_t,std::uint64_t,Bytes)=0;virtual int end(std::uint64_t)=0;virtual int poll(std::uint64_t)=0;virtual int cancel(std::uint64_t)=0;virtual std::uint64_t owned() const=0;};
using PinFactory=std::unique_ptr<PinnedNano>(*)();
enum class Status {idle,pending,official_delegate,official_closed,complete,unavailable,partial,cancelled,quarantine};
// Optional DSR2 same-thread incremental long-utterance adapter. Owns the
// exact fixed worker and shared sink until verified EOF/reap+drain; callback
// must be invoked before first sink open, not renderer-supplied.
struct LongWindowsWorker {virtual ~LongWindowsWorker()=default;virtual bool start(uint64_t,const Voice&,std::span<const uint16_t>,uint32_t,uint64_t,std::function<bool()>)=0;virtual Status step(uint64_t,bool)=0;virtual void cancel()=0;virtual bool owned()const=0;virtual bool submitted()const=0;};
// All operations are called by one trusted host actor thread. Generation is
// retained across the entire reply. Sink offset resets only after exact drain
// and the next immutable segment index advances. No public raw adapter handle.
class Host {
    enum class Stage {idle,prepare,windows_render,nano_render,long_windows,write,drain,official_wait,stopping};
    WindowsWorker& win_;NanoWorker& nano_;AudioSink& sink_;PinFactory pin_;RenderLimits limits_;LongWindowsWorker* long_{};
    std::array<std::uint64_t,6> gate_{};VoiceSettings prefs_{};Stage stage_=Stage::idle;Status stop_reason_=Status::unavailable;
    std::uint64_t ticket_{},last_time_{},deadline_{},offset_{};std::size_t index_{},completed_{},header_{};unsigned rate_{};
    bool submitted_{},nano_attempted_{},official_taken_{},official_pending_{};std::vector<U16> parts_;Vec wave_;std::optional<NanoRender> render_;
    std::optional<Voice> selected_;
    bool current(std::uint64_t revision,bool fresh) const{return ticket_&&revision==prefs_.revision&&fresh&&dotty_gate_current(gate_.data(),gate_.size(),ticket_,1,1)==1;}
    bool phase_render(){return gate_[5]==1?dotty_gate_advance(gate_.data(),gate_.size(),ticket_,2,1,1)==1:(gate_[5]==2||gate_[5]==3);}
    bool phase_sink(){return gate_[5]==2?dotty_gate_advance(gate_.data(),gate_.size(),ticket_,3,1,1)==1:gate_[5]==3;}
    Status stop(Status reason){if(stage_!=Stage::stopping){stop_reason_=reason;stage_=Stage::stopping;dotty_gate_next(gate_.data(),gate_.size());}return settle();}
    void clear_render(){if(render_){erase(render_->text);render_.reset();}}
    Status finish(Status result){if(win_.owned()||nano_.owned()||(long_&&long_->owned())||sink_.owned()||official_pending_)return Status::quarantine;
        if(!dotty_gate_finish(gate_.data(),gate_.size(),ticket_))return Status::quarantine;
        erase(wave_);clear_render();for(auto& part:parts_)erase(part);parts_.clear();selected_.reset();ticket_=0;stage_=Stage::idle;return result;
    }
    Status settle(){if(long_&&long_->owned())long_->cancel();if(win_.owned())win_.cancel();if(nano_.owned())nano_.cancel();if((!long_||!long_->owned())&&sink_.owned()==ticket_)sink_.cancel(ticket_);
        if(win_.owned()||nano_.owned()||(long_&&long_->owned())||sink_.owned()||official_pending_)return Status::quarantine;return finish(stop_reason_);}
    Status fail(){return stop(submitted_?Status::partial:Status::unavailable);}
    Status windows(const CatalogProof& proof,std::uint64_t now){
        if(voice_segment_provider(prefs_.engine,prefs_.language,0,0,1)!=2)return fail();
        auto v=select(prefs_,proof,now);if(!v||(selected_&&*v!=*selected_))return fail();selected_=std::move(v);
        if(!phase_render()||win_.owned()||nano_.owned()||(long_&&long_->owned())||sink_.owned())return fail();
        if(parts_[index_].size()>512){if(!long_||deadline_<=now)return fail();stage_=Stage::long_windows;auto permit=[this]{return stage_==Stage::long_windows&&ticket_&&dotty_gate_current(gate_.data(),gate_.size(),ticket_,1,1)==1&&phase_sink();};if(!long_->start(ticket_,*selected_,parts_[index_],static_cast<uint32_t>(deadline_-now),now,std::move(permit)))return fail();return Status::pending;}
        if(!win_.start(*selected_,parts_[index_],limits_))return fail();stage_=Stage::windows_render;return Status::pending;
    }
    Status prepare(const CatalogProof& proof,std::uint64_t now){
        if(voice_local_plan(prefs_.engine,prefs_.language,0)==4){stage_=Stage::official_wait;return Status::official_delegate;}
        const auto& text=parts_[index_];if(!nano_attempted_&&voice_nano_eligible(prefs_.engine,prefs_.language,text.data(),text.size())){
            nano_attempted_=true;auto pack=pin_?pin_():nullptr;if(pack){const auto first=pack->revalidate();if(pack_valid(first)){
                render_.emplace(NanoRender{ticket_,prefs_.revision,text,std::move(pack)});const auto second=render_->pinned->revalidate();bool exact=pack_valid(second)&&first.directory==second.directory;
                for(std::size_t i=0;i<6;++i)exact=exact&&first.files[i].id==second.files[i].id&&first.files[i].bytes==second.files[i].bytes;
                if(!exact)return fail();if(!phase_render()||!nano_.start(*render_))return fail();stage_=Stage::nano_render;return Status::pending;
            }}
        }
        return windows(proof,now);
    }
    Status rendered(RenderResult result,bool is_nano,const CatalogProof& proof,std::uint64_t now){
        if(result.status==RenderStatus::pending){if(!result.wave.empty()){erase(result.wave);return fail();}return Status::pending;}
        if(win_.owned()||nano_.owned()){erase(result.wave);return fail();}
        if(is_nano&&result.status==RenderStatus::known_empty&&result.wave.empty()){clear_render();return windows(proof,now);}
        clear_render();if(result.status!=RenderStatus::success||(is_nano?!nano_wave(result.wave):!sapi_wave(result.wave))){erase(result.wave);return fail();}
        if(!phase_sink()||sink_.owned()){erase(result.wave);return fail();}
        wave_=std::move(result.wave);header_=is_nano?44:46;rate_=is_nano?24000:22050;offset_=0;
        if(sink_.open(ticket_,rate_)!=1)return fail();stage_=Stage::write;return Status::pending;
    }
public:
    Host(WindowsWorker& w,NanoWorker& n,AudioSink& s,PinFactory pin=nullptr,RenderLimits limits={},LongWindowsWorker* long_worker=nullptr):win_(w),nano_(n),sink_(s),pin_(pin),limits_(limits),long_(long_worker){}
    bool begin(const VoiceSettings& s,std::uint64_t route,std::uint64_t seq,std::uint64_t gesture,std::uint32_t mode,std::uint32_t checked_flags,std::vector<U16> parts,std::uint64_t now){
        if(ticket_||win_.owned()||nano_.owned()||(long_&&long_->owned())||sink_.owned()||!s.revision||!voice_local_plan(s.engine,s.language,0)||mode>1||(mode==0&&!s.automatic)||(mode==1&&!s.read_button)||parts.empty()||parts.size()>1024||now>UINT64_MAX-1200000)return false;
        std::size_t total=0;for(const auto& part:parts){if(part.size()>12000||(part.size()>512&&!long_)||!utf16_valid(part,true)||total>36000-part.size())return false;total+=part.size();}
        if(dotty_gate_admit(gate_.data(),gate_.size(),route,seq,gesture,mode,checked_flags)!=0)return false;const auto g=dotty_gate_next(gate_.data(),gate_.size());if(!g||!dotty_gate_activate(gate_.data(),gate_.size(),g,1))return false;
        prefs_=s;ticket_=g;last_time_=now;deadline_=now+1200000;parts_=std::move(parts);index_=completed_=0;submitted_=nano_attempted_=official_taken_=official_pending_=false;stage_=Stage::prepare;return true;
    }
    std::uint64_t ticket() const{return ticket_;}std::size_t completed() const{return completed_;}
    Status step(std::uint64_t revision,bool fresh,const CatalogProof& proof,std::uint64_t now){
        if(!ticket_)return Status::idle;if(stage_==Stage::stopping)return settle();if(!current(revision,fresh)||now<last_time_||now>=deadline_)return stop(Status::cancelled);last_time_=now;
        switch(stage_){case Stage::prepare:return prepare(proof,now);case Stage::windows_render:return rendered(win_.poll(),false,proof,now);case Stage::nano_render:return rendered(nano_.poll(),true,proof,now);
        case Stage::long_windows:{if(!long_)return fail();const auto result=long_->step(now,true);submitted_=submitted_||long_->submitted()||result==Status::partial||result==Status::complete;if(result==Status::pending)return result;if(result!=Status::complete||long_->owned()||sink_.owned())return fail();++completed_;++index_;if(index_==parts_.size())return finish(Status::complete);nano_attempted_=false;stage_=Stage::prepare;return Status::pending;}
        case Stage::write:{const auto frames=(wave_.size()-header_)/2;if(offset_==frames){if(sink_.end(ticket_)!=0)return fail();stage_=Stage::drain;return Status::pending;}
            const auto remaining=Bytes(wave_).subspan(header_+2*static_cast<std::size_t>(offset_));const auto accepted=sink_.write(ticket_,offset_,remaining);if(accepted<0||static_cast<std::uint64_t>(accepted)>frames-offset_)return fail();if(accepted>0){offset_+=static_cast<unsigned>(accepted);submitted_=true;}return Status::pending;}
        case Stage::drain:{const int r=sink_.poll(ticket_);if(r==0)return Status::pending;if(r!=2||sink_.owned())return fail();erase(wave_);++completed_;++index_;if(index_==parts_.size())return finish(Status::complete);nano_attempted_=false;stage_=Stage::prepare;return Status::pending;}
        case Stage::official_wait:return official_taken_?Status::pending:Status::official_delegate;default:return fail();}
    }
    bool claim_official(std::uint64_t revision,bool fresh){if(stage_!=Stage::official_wait||official_taken_||!current(revision,fresh))return false;official_taken_=official_pending_=true;return true;}
    // Host exact official route/control adapter must return only after settled;
    // this is invocation settlement, not proof audible playback has stopped.
    Status official_settled(std::uint64_t owner,std::uint64_t revision,bool fresh,bool verified_settled){if(owner!=ticket_||!official_pending_||!verified_settled)return Status::pending;official_pending_=false;if(stage_==Stage::stopping)return settle();if(!current(revision,fresh))return stop(Status::cancelled);return finish(Status::official_closed);}
    Status cancel(){return ticket_?stop(Status::cancelled):Status::idle;}
};
}
