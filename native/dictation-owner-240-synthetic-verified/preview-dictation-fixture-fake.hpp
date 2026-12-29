#pragma once
#ifndef DOTTY_PREVIEW_DICTATION_FIXTURE
#error Fake recognizer must never be linked into production
#endif
#include "preview-dictation-binding.hpp"
#include <cassert>
#include <atomic>
extern "C" int dotty_fake_emit(uint64_t,int,const uint16_t*,size_t);
namespace dotty_preview_dictation_fixture {
using namespace dotty_mic_host;
inline U16 u16(std::string_view s){U16 v;for(auto c:s)v.push_back(static_cast<unsigned char>(c));return v;}
struct FakeStore final:Store {std::vector<Consent> rows;unsigned call_access{},dict_saves{},dict_erases{};ReadConsent load(const ConsentKey& k)override{if(k.purpose==1)++call_access;for(auto const& x:rows)if(x.key==k)return {true,x};return {true,{}};}bool save(const Consent& c)override{if(c.key.purpose==1)++call_access;else ++dict_saves;for(auto& x:rows)if(x.key==c.key){x=c;return true;}rows.push_back(c);return true;}bool erase(const ConsentKey& k)override{if(k.purpose==1)++call_access;else ++dict_erases;rows.erase(std::remove_if(rows.begin(),rows.end(),[&](const Consent& x){return x.key==k;}),rows.end());return true;}};
struct FakeBackend final:CRecognizerBackend {
 std::thread::id host=std::this_thread::get_id(),actor{};std::atomic<unsigned> prepares{},starts{},closes{};std::atomic<bool> emit{},malformed{};
 void verify(){assert(std::this_thread::get_id()!=host);if(actor==std::thread::id{})actor=std::this_thread::get_id();assert(actor==std::this_thread::get_id());}
 int prepare(uint64_t owner,const RecognizerSpec& spec)override{verify();++prepares;return CRecognizerBackend::prepare(owner,spec);}
 int start(uint64_t owner,unsigned remaining)override{verify();++starts;return CRecognizerBackend::start(owner,remaining);}
 int poll(uint64_t owner,U16& text)override{verify();if(malformed.exchange(false)){assert(text.size()>=3);text[0]=65;text[1]=0;text[2]=66;return 3;}if(emit.exchange(false)){const U16 raw{32,9,72,97,108,108,111,33,160};assert(dotty_fake_emit(owner,1,raw.data(),raw.size())==0);}return CRecognizerBackend::poll(owner,text);}
 int close(uint64_t owner)override{verify();++closes;return CRecognizerBackend::close(owner);}
};
}
