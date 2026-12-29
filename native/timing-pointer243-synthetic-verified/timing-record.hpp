#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <algorithm>
namespace dotty_timing {
struct Values{
 uint16_t reply=0,peek=0,chat=0,poll=5;
 bool operator==(Values const&)const=default;
 bool valid()const{return reply<=180&&peek<=180&&chat<=180&&poll>=2&&poll<=5;}
};
struct Snapshot{uint64_t sequence=0;Values values{};bool operator==(Snapshot const&)const=default;};
using Body=std::array<uint8_t,20>;
inline std::optional<Body> pack(Snapshot const& s){
 if(!s.sequence||!s.values.valid())return {};
 Body b{'D','T','M','1'};for(std::size_t i=0;i<8;i++)b[4+i]=uint8_t(s.sequence>>(8*i));
 std::array<uint16_t,4> v{s.values.reply,s.values.peek,s.values.chat,s.values.poll};
 for(std::size_t i=0;i<4;i++){b[12+i*2]=uint8_t(v[i]);b[13+i*2]=uint8_t(v[i]>>8);}return b;
}
inline std::optional<Snapshot> parse(std::span<const uint8_t> in,uint64_t expected){
 if(in.size()!=20||in[0]!='D'||in[1]!='T'||in[2]!='M'||in[3]!='1')return {};
 uint64_t seq=0;for(std::size_t i=0;i<8;i++)seq|=uint64_t(in[4+i])<<(8*i);
 if(!seq||seq!=expected)return{};auto at=[&](std::size_t i){return uint16_t(in[12+2*i]|uint16_t(in[13+2*i])<<8);};
 Values v{at(0),at(1),at(2),at(3)};if(!v.valid())return{};return Snapshot{seq,v};
}
enum class State{unavailable,empty,ready,full,blocked,uncertain};
struct Read{State state=State::unavailable;Snapshot snapshot{};bool verified=false;};
enum class Write{unchanged,committed,refused,uncertain};
struct Receipt{Write result=Write::refused;Snapshot snapshot{};bool exact=false;};
class Store{
 public:
 virtual ~Store()=default;
 virtual Read load_verified()=0; // verified empty -> sequence0 safe 0/0/0/5
 virtual Receipt commit_exact(Snapshot const& expected,Values next)=0;
};
}
