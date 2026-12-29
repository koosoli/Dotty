#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string_view>
#include <utility>
#include <vector>
extern "C" {
std::uint32_t settings_snapshot_valid(const std::uint8_t*,std::size_t);
std::uint32_t voice_select(const std::uint16_t*,std::size_t);
std::uint32_t voice_local_plan(std::uint32_t,std::uint32_t,std::uint32_t);
std::uint32_t voice_segment_provider(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t);
std::uint32_t voice_nano_eligible(std::uint32_t,std::uint32_t,const std::uint16_t*,std::size_t);
std::uint32_t dotty_gate_admit(std::uint64_t*,std::size_t,std::uint64_t,std::uint64_t,std::uint64_t,std::uint32_t,std::uint32_t);
std::uint64_t dotty_gate_next(std::uint64_t*,std::size_t);
std::uint32_t dotty_gate_activate(std::uint64_t*,std::size_t,std::uint64_t,std::uint32_t);
std::uint32_t dotty_gate_current(const std::uint64_t*,std::size_t,std::uint64_t,std::uint32_t,std::uint32_t);
std::uint32_t dotty_gate_advance(std::uint64_t*,std::size_t,std::uint64_t,std::uint64_t,std::uint32_t,std::uint32_t);
std::uint32_t dotty_gate_finish(std::uint64_t*,std::size_t,std::uint64_t);
}
namespace dotty_voice_host {
using U16=std::vector<std::uint16_t>;
using Bytes=std::span<const std::uint8_t>;
inline std::uint16_t le16(Bytes b,std::size_t p){return static_cast<std::uint16_t>(b[p]|(static_cast<std::uint16_t>(b[p+1])<<8));}
inline std::uint32_t le32(Bytes b,std::size_t p){return static_cast<std::uint32_t>(le16(b,p))|(static_cast<std::uint32_t>(le16(b,p+2))<<16);}
struct VoiceSettings {std::uint32_t engine{},language{};bool automatic{},read_button{};U16 preferred;std::uint64_t revision{};};
// DPS1 validated by existing unified Blood API, offsets tied to exact v1 schema.
inline std::optional<VoiceSettings> settings(Bytes b,std::uint64_t revision){
    if(!revision||!settings_snapshot_valid(b.data(),b.size()))return std::nullopt;
    VoiceSettings s{b[51],b[43],b[27]==1,b[24]==1,{},revision};
    std::size_t at=105;
    for(unsigned i=0;i<7;++i){const auto n=le16(b,at);at+=2;if(i==5){s.preferred.reserve(n);for(unsigned j=0;j<n;++j)s.preferred.push_back(le16(b,at+2*j));}at+=2u*n;}
    return s;
}
struct Voice {U16 label,locale;friend bool operator==(const Voice&,const Voice&)=default;};
using Catalog=std::vector<Voice>;
// Strict UTF8 decoder preserves BOM as a codepoint (JS TextDecoder ignoreBOM).
inline std::optional<U16> utf8(Bytes s){
    U16 out;out.reserve(s.size());for(std::size_t i=0;i<s.size();){
        std::uint32_t v=s[i++],remaining=0,min=0;
        if(v<0x80){}else if(v>=0xc2&&v<=0xdf){v&=31;remaining=1;min=0x80;}
        else if(v>=0xe0&&v<=0xef){v&=15;remaining=2;min=0x800;}
        else if(v>=0xf0&&v<=0xf4){v&=7;remaining=3;min=0x10000;}else return std::nullopt;
        if(remaining>s.size()-i)return std::nullopt;
        while(remaining--){const auto c=s[i++];if((c&0xc0)!=0x80)return std::nullopt;v=(v<<6)|(c&63);}
        if(v<min||v>0x10ffff||(v>=0xd800&&v<=0xdfff))return std::nullopt;
        if(v<0x10000)out.push_back(static_cast<std::uint16_t>(v));else{v-=0x10000;out.push_back(static_cast<std::uint16_t>(0xd800+(v>>10)));out.push_back(static_cast<std::uint16_t>(0xdc00+(v&1023)));}
    }return out;
}
inline std::optional<Catalog> catalog(Bytes b){
    if(b.size()<6||b.size()>32768||b[0]!='D'||b[1]!='S'||b[2]!='V'||b[3]!='1')return std::nullopt;
    const auto count=le16(b,4);if(count>128)return std::nullopt;Catalog c;c.reserve(count);std::size_t at=6;
    for(unsigned k=0;k<count;++k){if(b.size()-at<4)return std::nullopt;const auto a=le16(b,at),d=le16(b,at+2);at+=4;
        if(!a||a>2048||!d||d>128||static_cast<std::size_t>(a)+d>b.size()-at)return std::nullopt;
        auto name=utf8(b.subspan(at,a));at+=a;auto locale=utf8(b.subspan(at,d));at+=d;
        if(!name||!locale||name->empty()||locale->empty())return std::nullopt;
        for(auto x:*name)if(x<32||x==127)return std::nullopt;
        for(auto x:*locale)if(!((x>='A'&&x<='Z')||(x>='a'&&x<='z')||(x>='0'&&x<='9')||x=='-'))return std::nullopt;
        c.push_back({std::move(*name),std::move(*locale)});
    }if(at!=b.size())return std::nullopt;return c;
}
// Caller supplies authoritative same-account catalog proof through trusted
// adapter only: don't promote raw SAPI tokens when parity is absent.
struct CatalogProof {Catalog voices;std::uint64_t revision{},expires{};};
inline std::optional<CatalogProof> compare_catalog(Bytes native,Bytes authoritative,std::uint64_t revision,std::uint64_t now){
    auto n=catalog(native),a=catalog(authoritative);if(!revision||!a||!n||*n!=*a||now>UINT64_MAX-300000)return std::nullopt;
    return CatalogProof{std::move(*a),revision,now+300000};
}
inline std::optional<Voice> select(const VoiceSettings& s,const CatalogProof& proof,std::uint64_t now){
    if(!s.revision||s.revision!=proof.revision||now>=proof.expires||proof.voices.size()>128||s.preferred.size()>160)return std::nullopt;
    U16 frame{0x5356,1,static_cast<std::uint16_t>(s.language),static_cast<std::uint16_t>(s.preferred.size()),static_cast<std::uint16_t>(proof.voices.size())};
    frame.insert(frame.end(),s.preferred.begin(),s.preferred.end());
    for(const auto& v:proof.voices){if(v.label.empty()||v.label.size()>2048||v.locale.empty()||v.locale.size()>128)return std::nullopt;
        frame.push_back(static_cast<std::uint16_t>(v.label.size()));frame.insert(frame.end(),v.label.begin(),v.label.end());frame.push_back(static_cast<std::uint16_t>(v.locale.size()));frame.insert(frame.end(),v.locale.begin(),v.locale.end());}
    const auto index=voice_select(frame.data(),frame.size());if(!index||index>proof.voices.size())return std::nullopt;
    const auto& v=proof.voices[index-1];unsigned same=0;for(const auto& other:proof.voices)if(other==v)++same;
    if(same!=1)return std::nullopt; // native adapter exact token uniqueness required
    return v;
}
inline constexpr std::array<std::string_view,6> names{"player.exe","anna.f32","ap-apptor-g2p-de.onnx","DottyNano.dll","kitten_tts_2_nano_de_int4.onnx","onnxruntime.dll"};
inline constexpr std::array<std::string_view,6> hashes{"135ca19c25f149546b48160a197cf1539eadc0ea2dbaa47c0b2ef1d38a544392","fa7d88325d88b05aaf940b64b4f0ab2072729c538a89e66024580f0e71e5ad11","d981694e7a03030b2169be46b2094775dde4ec5a3e9406c92a3fc8f1ed8bbec3","a9cbfd89c116c40c07c8b05316ca63723694283c7cc61ae36a54f2d1f11888b5","74597d6263a5643563fcedbba72b718935524905926cf265d7763746b4799c87","b7d046825412fe3d6c582145f527a197817b2ed717a3a3f21c6e81896f5fce48"};
// Only private native adapter can produce/revalidate these opaque pinned
// handles. No UI/renderer/remote JSON or arbitrary path enters this seam.
struct Identity {std::array<std::uint64_t,3> words{};friend bool operator==(const Identity&,const Identity&)=default;};
struct FileEvidence {std::string_view name,sha256;Identity id;std::uint64_t bytes{};bool regular{},pinned{},non_redirected{};};
struct PackEvidence {std::array<FileEvidence,6> files;Identity directory;std::size_t entries{};bool exact_app_root{},directory_pinned{},non_redirected{};};
inline bool pack_valid(const PackEvidence& p){
    if(p.entries!=6||!p.exact_app_root||!p.directory_pinned||!p.non_redirected||p.directory==Identity{})return false;
    for(std::size_t i=0;i<6;++i){const auto& f=p.files[i];if(f.name!=names[i]||f.sha256!=hashes[i]||!f.bytes||f.bytes>64000000||!f.regular||!f.pinned||!f.non_redirected||f.id==Identity{}||f.id==p.directory)return false;
        for(std::size_t j=0;j<i;++j)if(p.files[j].id==f.id)return false;
    }return true;
}
struct PinnedNano {virtual ~PinnedNano()=default;virtual PackEvidence revalidate() const=0;};
struct NanoRender {std::uint64_t generation{},settings_revision{};U16 text;std::unique_ptr<PinnedNano> pinned;
    static constexpr std::string_view fixed_argument="--render";
    static constexpr std::uint32_t timeout_ms=90000;
    static constexpr std::size_t max_wave_bytes=44+2*24000*60;
};
inline bool nano_wave(Bytes b){
    if(b.size()<44+2400||b.size()>NanoRender::max_wave_bytes||b.size()%2)return false;
    const auto eq=[&](std::size_t at,std::string_view x){for(std::size_t i=0;i<x.size();++i)if(b[at+i]!=static_cast<unsigned char>(x[i]))return false;return true;};
    return eq(0,"RIFF")&&le32(b,4)==b.size()-8&&eq(8,"WAVEfmt ")&&le32(b,16)==16&&le16(b,20)==1&&le16(b,22)==1&&le32(b,24)==24000&&le32(b,28)==48000&&le16(b,32)==2&&le16(b,34)==16&&eq(36,"data")&&le32(b,40)==b.size()-44;
}
// Generation ownership shared with existing audio gate. Synthetic integration
// is ONE segment per admitted job; do not loop this per segment in production.
// Multi-segment scheduler must retain the same owner across all slices.
class Session {
    enum class Phase {idle,prepare,nano_prepared,nano_running,nano_empty,windows_running,official_dispatched,sink_ready,failed};
    std::array<std::uint64_t,6> gate_{};std::uint64_t revision_{},ticket_{};
    bool cancelled_{};VoiceSettings prefs_{};Phase phase_=Phase::idle;U16 text_;Identity pack_dir_{};std::array<Identity,6> pack_ids_{};std::array<std::uint64_t,6> pack_lengths_{};
public:
    bool start(const VoiceSettings& s,std::uint64_t route,std::uint64_t seq,std::uint64_t gesture,std::uint32_t mode,std::uint32_t checked_flags,std::span<const std::uint16_t> text){
        if(ticket_||!s.revision||!voice_local_plan(s.engine,s.language,0)||mode>1||(mode==0&&!s.automatic)||(mode==1&&!s.read_button)||text.empty()||text.size()>512)return false;
        if(dotty_gate_admit(gate_.data(),gate_.size(),route,seq,gesture,mode,checked_flags)!=0)return false;
        const auto g=dotty_gate_next(gate_.data(),gate_.size());if(!g||!dotty_gate_activate(gate_.data(),gate_.size(),g,1))return false;
        ticket_=g;revision_=s.revision;prefs_=s;phase_=Phase::prepare;cancelled_=false;text_.assign(text.begin(),text.end());return true;
    }
    std::uint64_t ticket() const{return ticket_;}
    bool current(std::uint64_t ticket,std::uint64_t revision,bool fresh) const{return ticket&&ticket==ticket_&&revision==revision_&&fresh&&!cancelled_&&dotty_gate_current(gate_.data(),gate_.size(),ticket,1,1)==1;}
    std::optional<NanoRender> prepare_nano(std::uint64_t ticket,std::uint64_t revision,bool fresh,std::unique_ptr<PinnedNano> pack){
        if(!current(ticket,revision,fresh)||phase_!=Phase::prepare||gate_[5]!=1||!voice_nano_eligible(prefs_.engine,prefs_.language,text_.data(),text_.size()))return std::nullopt;
        if(!pack){phase_=Phase::nano_empty;return std::nullopt;}
        const auto evidence=pack->revalidate();if(!pack_valid(evidence)){phase_=Phase::nano_empty;return std::nullopt;}
        pack_dir_=evidence.directory;for(std::size_t i=0;i<6;++i){pack_ids_[i]=evidence.files[i].id;pack_lengths_[i]=evidence.files[i].bytes;}
        if(!dotty_gate_advance(gate_.data(),gate_.size(),ticket,2,1,1)){phase_=Phase::failed;return std::nullopt;}
        phase_=Phase::nano_prepared;
        return NanoRender{ticket,revision,text_,std::move(pack)};
    }
    bool claim_launch(const NanoRender& n,std::uint64_t revision,bool fresh){
        if(!current(n.generation,revision,fresh)||n.settings_revision!=revision||phase_!=Phase::nano_prepared||gate_[5]!=2)return false;
        if(n.text!=text_||!n.pinned){phase_=Phase::failed;return false;}
        const auto evidence=n.pinned->revalidate();if(!pack_valid(evidence)||evidence.directory!=pack_dir_){phase_=Phase::failed;return false;}
        for(std::size_t i=0;i<6;++i)if(evidence.files[i].id!=pack_ids_[i]||evidence.files[i].bytes!=pack_lengths_[i]){phase_=Phase::failed;return false;}
        phase_=Phase::nano_running;return true;
    }
    // Real adapter must prove exact child/job drained before reporting result.
    // Codes 1..5 are known pre-output errors for pinned renderer; unknown,
    // timeout, cancel and malformed success never fall back automatically.
    bool nano_complete(std::uint64_t ticket,std::uint64_t revision,bool fresh,bool exact_reaped,unsigned exit_code,Bytes wave){
        if(!exact_reaped||!current(ticket,revision,fresh)||gate_[5]!=2||phase_!=Phase::nano_running)return false;
        if(exit_code>=1&&exit_code<=5&&wave.empty()){phase_=Phase::nano_empty;return false;}
        if(exit_code||!nano_wave(wave)){phase_=Phase::failed;return false;}
        if(!dotty_gate_advance(gate_.data(),gate_.size(),ticket,3,1,1)){phase_=Phase::failed;return false;}
        phase_=Phase::sink_ready;return true;
    }
    std::optional<Voice> windows(std::uint64_t ticket,std::uint64_t revision,bool fresh,const CatalogProof& proof,std::uint64_t now){
        if(!current(ticket,revision,fresh)||voice_segment_provider(prefs_.engine,prefs_.language,0,0,1)!=2||gate_[5]>2)return std::nullopt;
        if(phase_!=Phase::nano_empty&&(phase_!=Phase::prepare||voice_nano_eligible(prefs_.engine,prefs_.language,text_.data(),text_.size())))return std::nullopt;
        auto v=select(prefs_,proof,now);if(!v)return std::nullopt;
        if(gate_[5]==1&&!dotty_gate_advance(gate_.data(),gate_.size(),ticket,2,1,1))return std::nullopt;
        phase_=Phase::windows_running;return v;
    }
    // Returns a one-use permission to delegate the currently verified reply
    // to the existing official control guard; never means official success.
    bool official(std::uint64_t ticket,std::uint64_t revision,bool fresh){
        if(!current(ticket,revision,fresh)||voice_local_plan(prefs_.engine,prefs_.language,0)!=4||phase_!=Phase::prepare)return false;
        phase_=Phase::official_dispatched;return true;
    }
    void cancel(){if(ticket_&&!cancelled_){cancelled_=true;dotty_gate_next(gate_.data(),gate_.size());}}
    bool finish(std::uint64_t ticket,bool exact_drained){
        if(!exact_drained||ticket!=ticket_||!dotty_gate_finish(gate_.data(),gate_.size(),ticket))return false;
        for(auto& c:text_)c=0;text_.clear();ticket_=0;phase_=Phase::idle;return true;
    }
};
}
