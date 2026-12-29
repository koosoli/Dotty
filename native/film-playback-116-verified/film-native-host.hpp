#pragma once
#include "runtime-core.h"
#include <array>
#include <span>
#include <string_view>
#include <optional>
#include <cstdint>
#include <cstddef>
namespace dotty_film_native {
// Direct portable host wrapper for the bounded typed model, not an IPC or JSON
// parser. Original browser Canvas/RAF stays unchanged. Caller must already
// parse exact JSON grammar from current authorized local source, not commands.
enum class Shape:uint32_t { circle=0,square=1,triangle=2 };
using Key=std::array<double,3>;
struct Track{Shape shape;std::u16string_view label;std::span<const Key> keys;};
struct Points{uint32_t count=0;std::array<double,8> xy{};};
class Model {
 std::array<uint8_t,512> text_{};std::array<double,298> numbers_{};
 size_t text_size_=0,number_size_=0;uint32_t count_=0;double duration_=0;
 bool append_u16(uint16_t n){if(text_size_>text_.size()-2)return false;text_[text_size_++]=uint8_t(n);text_[text_size_++]=uint8_t(n>>8);return true;}
 bool append_text(std::u16string_view s,size_t max){if(s.empty()||s.size()>max||!append_u16(uint16_t(s.size())))return false;for(auto u:s)if(!append_u16(uint16_t(u)))return false;return true;}
 bool append_number(double n){if(number_size_>=numbers_.size())return false;numbers_[number_size_++]=n;return true;}
 public:
 static std::optional<Model> make(std::u16string_view title,double duration,std::span<const Track> tracks){
  if(tracks.empty()||tracks.size()>4)return {};Model out;
  if(!out.append_u16(uint16_t(tracks.size()+1))||!out.append_text(title,64)||!out.append_number(duration)||!out.append_number(double(tracks.size())))return {};
  for(auto const& t:tracks){
   if(uint32_t(t.shape)>2||t.keys.size()<2||t.keys.size()>24||!out.append_text(t.label,20)||!out.append_number(double(uint32_t(t.shape)))||!out.append_number(double(t.keys.size())))return {};
   for(auto const& k:t.keys)for(double n:k)if(!out.append_number(n))return {};
  }
  auto count=dotty_film_model(out.text_.data(),out.text_size_,out.numbers_.data(),out.number_size_);
  if(blood_last_trap_code()!=0||count!=tracks.size())return {};
  out.count_=count;out.duration_=duration;return out;
 }
 uint32_t tracks()const{return count_;}
 double duration()const{return duration_;}
 size_t text_bytes()const{return text_size_;}
 size_t number_count()const{return number_size_;}
 std::optional<Points> sample(double seconds)const{
  if(!count_||count_>4)return {};Points p;p.count=count_;
  auto result=dotty_film_sample(text_.data(),text_size_,numbers_.data(),number_size_,seconds,p.xy.data(),count_*2);
  if(blood_last_trap_code()!=0||result!=count_)return {};
  return p;
 }
};
}
