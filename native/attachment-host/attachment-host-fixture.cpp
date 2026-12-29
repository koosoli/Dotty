#define NOMINMAX
#include "attachment-host.hpp"
#include <cassert>
#include <iostream>
#include <map>
#include <thread>
using namespace dotty_attachment;
Bytes wire(std::vector<std::wstring> const& paths){Bytes b{'D','P','K','1',uint8_t(paths.size()),0,0,0};for(auto const& p:paths){b.push_back(1);b.push_back(0);b.push_back(uint8_t(p.size()));b.push_back(uint8_t(p.size()>>8));for(auto c:p){b.push_back(uint8_t(c));b.push_back(uint8_t(c>>8));}}return b;}
template<class F> F symbol(HMODULE m,char const* name){auto p=GetProcAddress(m,name);assert(p);return reinterpret_cast<F>(p);}
int main(){assert(CoInitializeEx(nullptr,COINIT_MULTITHREADED)>=0);assert(blood_thread_enter()==0);
 // Test ONLY: original disabled picker wire validator is pure and already
 // verified. Never resolve/call picker_open or load real enabled picker.
 wchar_t exe[32768]{};auto n=GetModuleFileNameW(nullptr,exe,32768);assert(n&&n<32768);std::wstring full(exe,n);auto dir=full.substr(0,full.find_last_of(L"\\/"));auto second=LoadLibraryExW((dir+L"\\picker-disabled.dll").c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);assert(second);auto enter=symbol<int32_t(*)()>(second,"blood_thread_enter");auto trap=symbol<int32_t(*)()>(second,"blood_last_trap_code");auto validator=symbol<uint32_t(*)(uint32_t,const uint8_t*,size_t)>(second,"dotty_picker_wire_valid");assert(enter()==0);
 auto pure=LoadLibraryExW((dir+L"\\attachmentwire.dll").c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);assert(pure);auto pure_enter=symbol<int32_t(*)()>(pure,"blood_thread_enter");auto pure_trap=symbol<int32_t(*)()>(pure,"blood_last_trap_code");auto pure_validate=symbol<uint32_t(*)(uint32_t,const uint8_t*,size_t)>(pure,"dotty_attachment_picker_wire");assert(pure_enter()==0);
 WireCheck check=[&](uint32_t p,std::span<const uint8_t> b){auto a=validator(p,b.data(),b.size());auto v=pure_validate(p,b.data(),b.size());assert(trap()==0&&pure_trap()==0&&a==v);return v==1;};
 const Bytes png{137,80,78,71,13,10,26,10,0,0,0,13,73,72,68,82,0,0,0,32,0,0,0,24,8,6,0,0,0,155,83,255,52,0,0,0,44,73,68,65,84,120,156,237,206,33,1,0,0,8,3,48,50,145,137,32,132,34,32,49,110,38,230,87,211,183,73,37,32,32,32,32,32,32,32,32,32,32,144,14,60,25,243,94,76,216,2,74,75,0,0,0,0,73,69,78,68,174,66,96,130};
 const std::wstring pp=L"C:\\synthetic\\alpha.png",doc=L"C:\\synthetic\\notes.txt",dup=L"D:\\synthetic\\ALPHA.PNG",large=L"C:\\synthetic\\huge.png",link=L"C:\\synthetic\\link.png",other=L"C:\\synthetic\\other.png";
 auto meta=[&](std::wstring p,uint64_t id,uint64_t size,bool safe=true){return Meta{p,basename(p),{1,id,1},size,10,20,true,true,safe,true};};
 std::map<std::wstring,Meta> files{{pp,meta(pp,1,png.size())},{doc,meta(doc,2,512ULL*1024*1024)},{dup,meta(dup,3,png.size())},{large,meta(large,4,20ULL*1024*1024+1)},{link,meta(link,5,png.size(),false)},{other,meta(other,6,png.size())}};
 View live{10,20,30,1,1,100,1,Panel::reply,true,true,false,false};size_t probes=0,reads=0,views=0,checks=0;uint64_t clock=100,serial=0;bool changed_read=false;
 ReadView view=[&]()->std::optional<View>{views++;return live;};Probe probe=[&](auto const& path)->std::optional<Meta>{probes++;auto i=files.find(path);return i==files.end()?std::nullopt:std::optional<Meta>(i->second);};BoundedRead read=[&](Meta const& expected,size_t cap)->std::optional<ReadResult>{reads++;if(cap!=MaxRead||expected.size!=png.size())return {};auto it=files.find(expected.path);if(it==files.end())return {};auto after=it->second;if(changed_read)after.changed++;return ReadResult{it->second,after,png};};
 Host host(live,clock,view,check,probe,read);auto t=[&](bool ok){assert(ok);checks++;};auto g=[&](Action a,uint64_t id=0){return Gesture{live,++serial,a,id,true};};auto begin=[&](Action a=Action::pick_attachments){return host.begin(g(a),++clock,123,456);};
 for(uint32_t purpose=0;purpose<=8;purpose++){auto sample=wire({pp});for(size_t i=0;i<sample.size();i++){auto m=sample;m[i]^=0x5a;check(purpose,m);checks++;}check(purpose,sample);checks++;}
 auto forged=g(Action::pick_attachments);forged.native_owner_input=false;t(!host.begin(forged,++clock,1,2));
 auto foreign=g(Action::pick_attachments);auto before=views;std::optional<PickerTicket> no;std::thread thread([&]{no=host.begin(foreign,clock,1,2);});thread.join();t(!no&&views==before);
 auto ticket=begin();t(bool(ticket));auto wrong=*ticket;wrong.nonce_a++;t(host.complete(wrong,1,wire({pp}),++clock)==Result::stale);t(host.complete(*ticket,2,{},++clock)==Result::cancelled&&host.summaries().empty());t(host.complete(*ticket,1,wire({pp}),++clock)==Result::stale);
 ticket=begin();t(bool(ticket));t(host.complete(*ticket,1,wire({pp,doc}),++clock)==Result::selected);auto summary=host.summaries();t(summary.size()==2&&summary[0].name==L"alpha.png"&&summary[1].size==512ULL*1024*1024&&reads==0);auto id=summary[0].id;
 for(auto const& path:std::vector<std::wstring>{dup,large,link,L"C:\\synthetic\\x:stream",L"\\\\server\\x.png",L"C:\\synthetic\\..\\x.png"}){ticket=begin();t(bool(ticket));t(host.complete(*ticket,1,wire({path}),++clock)==Result::denied&&host.summaries()==summary);}
 ticket=begin();t(bool(ticket));auto malformed=wire({other});malformed.pop_back();t(host.complete(*ticket,1,malformed,++clock)==Result::denied&&host.summaries()==summary);
 auto preview_g=g(Action::preview,id);auto preview=host.preview(preview_g,++clock);t(bool(preview)&&preview->size==Size{32,24});t(!host.preview(preview_g,++clock));auto url=host.display_url(*preview);t(bool(url)&&url->starts_with("data:image/png;base64,"));auto tampered=*preview;tampered.png_hash.a++;t(!host.display_url(tampered));
 files[pp].modified++;t(!host.display_url(*preview)&&!host.copy(g(Action::copy,id),++clock));files[pp].modified--;changed_read=true;t(!host.copy(g(Action::copy,id),++clock));changed_read=false;auto copy=host.copy(g(Action::copy,id),++clock);t(copy&&copy->size==Size{32,24});t(!host.copy(g(Action::copy,summary[1].id),++clock));
 ticket=begin(Action::pick_png);t(bool(ticket));t(host.complete(*ticket,1,wire({other}),++clock)==Result::selected);auto local=host.local_summary();t(local&&host.summaries()==summary&&host.copy(g(Action::copy,local->id),++clock));
 auto review=host.begin_upload(g(Action::upload_review),++clock,9,10);t(review&&review->files==summary);auto altered=*review;altered.files[0].size++;t(host.resolve_upload(g(Action::upload_accept),altered,true,++clock)==Result::stale);t(host.resolve_upload(g(Action::upload_cancel),*review,false,++clock)==Result::cancelled);t(host.resolve_upload(g(Action::upload_accept),*review,true,++clock)==Result::stale);
 review=host.begin_upload(g(Action::upload_review),++clock,9,10);t(bool(review));auto reads_before=reads;files[doc].changed++;t(host.resolve_upload(g(Action::upload_accept),*review,true,++clock)==Result::denied&&reads==reads_before);files[doc].changed--;
 review=host.begin_upload(g(Action::upload_review),++clock,9,10);t(review&&host.resolve_upload(g(Action::upload_accept),*review,true,++clock)==Result::approved_no_remote_io&&reads==reads_before);
 ticket=begin();t(bool(ticket));live.reply_sequence++;t(host.complete(*ticket,1,wire({other}),++clock)==Result::stale);t(host.update(live,++clock)&&host.summaries().empty()&&!host.display_url(*preview));
 ticket=begin();t(bool(ticket));clock=ticket->expiry+1;t(host.tick(clock)&&host.complete(*ticket,1,wire({pp}),++clock)==Result::stale);host.close();t(!begin());
 std::cout<<"Native attachment host synthetic checks "<<checks<<"; fake metadata probes "<<probes<<", fake bounded image reads "<<reads<<"; actual in-memory WIC preview/copy; no dialogs/files/remote IO.\n";CoUninitialize();return 0;
}
