#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <array>
#include <utility>
#include <algorithm>
namespace dotty_email {
inline bool ascii_alnum(char c)noexcept{return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9');}
inline bool localpart(char c)noexcept{return ascii_alnum(c)||c=='.'||c=='_'||c=='-'||c=='+';}
inline bool owner_address(std::string_view a)noexcept{auto at=a.find('@');if(a.size()>254||at==0||at>64||at==std::string_view::npos||a.find('@',at+1)!=std::string_view::npos||at+1==a.size()||a.front()=='.'||a[at-1]=='.')return false;if(a.find("..")!=std::string_view::npos)return false;for(size_t i=0;i<at;++i)if(!localpart(a[i]))return false;auto d=a.substr(at+1);if(d.front()=='.'||d.back()=='.'||d.front()=='-'||d.back()=='-'||d.find('.')==std::string_view::npos)return false;for(char c:d)if(!ascii_alnum(c)&&c!='.'&&c!='-')return false;return true;}
inline bool personal_dot_address(std::string_view a)noexcept{constexpr std::string_view domain="@dotmail.com";if(!a.ends_with(domain))return false;auto h=a.substr(0,a.size()-domain.size());if(h.empty()||h.size()>30||h.front()=='.'||h.back()=='.'||h.find("..")!=std::string_view::npos)return false;for(char c:h)if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='-'||c=='.'))return false;return true;}
inline bool token(std::string_view v)noexcept{if(v.size()!=32)return false;for(char c:v)if(!((c>='0'&&c<='9')||(c>='a'&&c<='f')))return false;return true;}
inline bool provider_id(std::string_view s)noexcept{if(s.empty()||s.size()>128)return false;for(char c:s)if(!ascii_alnum(c)&&c!='-'&&c!='_')return false;return true;}
inline bool message_id(std::string_view s)noexcept{if(s.size()<5||s.size()>256||s.front()!='<'||s.back()!='>'||s.find('@')==std::string_view::npos)return false;auto at=s.find('@');if(at<=1||at+1>=s.size()-1||s.find('@',at+1)!=std::string_view::npos)return false;for(size_t i=1;i+1<s.size();++i){auto c=s[i];if(!ascii_alnum(c)&&c!='.'&&c!='_'&&c!='-'&&c!='+'&&c!='@')return false;}return true;}
inline bool utf8_text(std::string_view s)noexcept{if(s.empty()||s.size()>8192)return false;bool nonspace=false;for(size_t i=0;i<s.size();){unsigned c=static_cast<unsigned char>(s[i++]);if(c<0x80){if(c<0x20&&c!='\t'&&c!='\r'&&c!='\n')return false;if(c==0x7f)return false;nonspace|=c!=' '&&c!='\t'&&c!='\r'&&c!='\n';continue;}unsigned n=c>=0xc2&&c<=0xdf?1:c>=0xe0&&c<=0xef?2:c>=0xf0&&c<=0xf4?3:0;if(!n||i+n>s.size())return false;unsigned first=static_cast<unsigned char>(s[i]);if((c==0xe0&&first<0xa0)||(c==0xed&&first>=0xa0)||(c==0xf0&&first<0x90)||(c==0xf4&&first>0x8f))return false;for(unsigned k=0;k<n;++k)if((static_cast<unsigned char>(s[i++])&0xc0)!=0x80)return false;nonspace=true;}return nonspace;}
struct Identity{std::string owner,dot,oauthOwner,oauthSubject;uint64_t revision{};bool ownerConfirmed{},officialDotConfirmed{},sendScope{},readScope{},oauthEmailVerified{};};
inline bool valid(Identity const&i)noexcept{return i.revision&&i.ownerConfirmed&&i.officialDotConfirmed&&i.oauthEmailVerified&&i.sendScope&&owner_address(i.owner)&&personal_dot_address(i.dot)&&i.owner==i.oauthOwner&&!i.oauthSubject.empty()&&i.oauthSubject.size()<=255&&std::all_of(i.oauthSubject.begin(),i.oauthSubject.end(),[](char c){return ascii_alnum(c)||c=='-'||c=='_';});}
struct Scope{uint64_t identityRevision{},localOwner{},request{},expires{};friend bool operator==(Scope const&,Scope const&)=default;};
struct Envelope{std::string from,to,subject,messageId,body;};
enum class Phase{idle,awaitingReceipt,accepted,unknown,refused,closed};
struct Receipt{bool accepted{},known{};std::string threadId,providerMessageId;};
struct ReplyMeta{std::string threadId,providerMessageId,from,to,messageId,inReplyTo,subject;bool authenticatedSender{},noOtherRecipients{};};
// Transport-neutral one-use state. Adapter owns actual user gesture, OAuth/HTTP,
// cryptographic provider identity/authentication and exact message fetch. No I/O.
class Exchange{
 Identity identity_;Scope scope_{};Phase phase_=Phase::idle;std::optional<Envelope> envelope_;std::string thread_,sentId_;uint64_t pollUntil_{},nextRead_{},readUntil_{};struct Seen{std::string provider,id;};std::array<Seen,8> seen_{};size_t seenCount_{};
public:
 explicit Exchange(Identity i):identity_(std::move(i)){}
 Phase phase()const noexcept{return phase_;}
 std::optional<Envelope> compose(Scope gesture,Scope current,uint64_t now,bool explicitOwner,std::string_view nonce,std::string_view body){if(phase_!=Phase::idle||!explicitOwner||!valid(identity_)||gesture!=current||!current.localOwner||!current.request||current.identityRevision!=identity_.revision||now>=current.expires||current.expires-now>30000||!token(nonce)||!utf8_text(body))return {};scope_=current;Envelope e{identity_.owner,identity_.dot,"Dotty ["+std::string(nonce)+"]","<dotty-"+std::string(nonce)+"@dotty.local>",std::string(body)};envelope_=e;phase_=Phase::awaitingReceipt;return e;}
 bool receipt(Scope current,Receipt r,uint64_t now){if(phase_!=Phase::awaitingReceipt||current!=scope_)return false;if(!r.known){phase_=Phase::unknown;return true;}if(!r.accepted){phase_=Phase::refused;return true;}if(!provider_id(r.threadId)||!provider_id(r.providerMessageId)||now>UINT64_MAX-900000){phase_=Phase::unknown;return false;}thread_=std::move(r.threadId);sentId_=std::move(r.providerMessageId);phase_=Phase::accepted;pollUntil_=now+900000;nextRead_=now;return true;}
 // Only exact provider-returned new thread; readonly scope separately approved.
 std::optional<std::string> poll(uint64_t revision,uint64_t owner,uint64_t now,bool explicitReadAllowed){if(phase_!=Phase::accepted||!identity_.readScope||!explicitReadAllowed||revision!=identity_.revision||owner!=scope_.localOwner||now>=pollUntil_||seenCount_==seen_.size()||now>UINT64_MAX-20000){readUntil_=0;return {};}if(now<nextRead_)return {};nextRead_=now+10000;readUntil_=std::min(pollUntil_,now+20000);return thread_;}
 bool may_fetch_body(ReplyMeta const&m,uint64_t revision,uint64_t owner,uint64_t now)const noexcept{if(phase_!=Phase::accepted||!identity_.readScope||revision!=identity_.revision||owner!=scope_.localOwner||now>=pollUntil_||!readUntil_||now>=readUntil_||!envelope_||m.threadId!=thread_||m.providerMessageId==sentId_||!provider_id(m.providerMessageId)||!m.authenticatedSender||!m.noOtherRecipients||m.from!=identity_.dot||m.to!=identity_.owner||!message_id(m.messageId)||m.inReplyTo!=envelope_->messageId||m.messageId==envelope_->messageId||!(m.subject==envelope_->subject||(std::string_view(m.subject).starts_with("Re: ")&&std::string_view(m.subject).substr(4)==envelope_->subject))||seenCount_==seen_.size())return false;return std::none_of(seen_.begin(),seen_.begin()+seenCount_,[&](Seen const& x){return x.provider==m.providerMessageId||x.id==m.messageId;});}
 bool accept_body(ReplyMeta const&m,uint64_t revision,uint64_t owner,uint64_t now,std::string_view plaintext){if(!may_fetch_body(m,revision,owner,now)||!utf8_text(plaintext))return false;Seen next{m.providerMessageId,m.messageId};seen_[seenCount_++]=std::move(next);return true;}
 void close()noexcept{phase_=Phase::closed;readUntil_=0;envelope_.reset();thread_.clear();sentId_.clear();for(auto& x:seen_){x.provider.clear();x.id.clear();}seenCount_=0;}
};
}