#include "brain-draft.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <thread>
namespace fs=std::filesystem;
using namespace dotty_brain;
std::wstring exe_dir(){wchar_t b[32768]{};auto n=GetModuleFileNameW(nullptr,b,32768);assert(n&&n<32768);std::wstring s(b,n);s.resize(s.find_last_of(L"\\/"));return s;}
std::string read_fixture(fs::path const& p){std::ifstream f(p,std::ios::binary);assert(f);return {std::istreambuf_iterator<char>(f),{}};}
void write_fixture(fs::path const& p,std::string const& s){std::ofstream f(p,std::ios::binary);assert(f);f.write(s.data(),s.size());assert(f.good());}
template<class F>bool refuses(F f){try{f();return false;}catch(...){return true;}}
fs::path latest_file(fs::path const& anchor){
 auto dir=anchor/"DottyNativePreviewBrain"/"DottyPreviewSettings";fs::path latest;
 for(auto const& e:fs::directory_iterator(dir)){auto n=e.path().filename().wstring();if(n.starts_with(L"PreviewSettings-")&&n.ends_with(L".json")&&(latest.empty()||n>latest.filename().wstring()))latest=e.path();}
 return latest;
}
int main(){
 auto fixture=fs::path(exe_dir())/"fixtures";assert(fs::create_directory(fixture));
 auto root=fixture/"trusted-anchor",weak=fixture/"weak-anchor",stale=fixture/"stale-anchor";
 for(auto p:{root,weak,stale})assert(fs::create_directory(p));
 uint64_t owner=77;int tests=0;auto verify=[&](bool ok){assert(ok);++tests;};
 Text sample=L" \u00a0Private synthetic draft \u00f6 \r\n";Text expected=L"Private synthetic draft \u00f6";
 verify(instruction(sample)==expected);
 verify(instruction(Text(8001,L'x')).size()==8000);
 auto lone=Text(1,wchar_t(0xd800));Id id{11,22,33};auto raw=seal(1,lone,id);
 RawRecord record{1,{},dotty_private_record::sha(raw),raw};verify(open_record(record,id)==lone);
 verify(refuses([&]{open_record(record,Id{11,22,34});}));
 verify(refuses([&]{auto bad=record;bad.sequence=2;open_record(bad,id);}));
 verify(refuses([&]{auto bad=record;bad.ciphertext.back()^=1;open_record(bad,id);}));
 verify(refuses([&]{auto bad=encode(1,lone);bad.push_back(0);parse(bad,1);}));
 verify(prepare_share(sample,false)==L"My instructions for our work together:\n\n"+expected);
 verify(prepare_share(L"  test  ",true)==L"Meine Arbeitsanweisung für unsere Zusammenarbeit:\n\ntest");
 verify(!prepare_share(L" \t ",false)&&!prepare_share(lone,false)&&!prepare_share(L"\u202eabc",false));
 verify(!prepare_share(Text(8000,L'x'),false));
 auto full=Text(8000-Text(L"My instructions for our work together:\n\n").size(),L'x');
 verify(prepare_share(full,false)->size()==8000);
 {
  Store inactive(root.wstring(),owner,false);verify(inactive.state()==State::inactive&&!inactive.read(owner,true).ok&&!fs::exists(root/"DottyNativePreviewBrain"));
  assert(fs::create_directory(weak/"DottyNativePreviewBrain"));Store blocked(weak.wstring(),owner,true);verify(blocked.state()==State::blocked&&!blocked.read(owner,true).ok);
 }
 {
  Store s(root.wstring(),owner,true);verify(s.state()==State::empty&&s.read(owner,true).ok&&s.read(owner,true).text.empty()&&s.read(owner,true).sequence==0&&latest_file(root).empty());
  Store second(root.wstring(),owner,true);verify(second.state()==State::blocked);
  verify(!s.read(owner,false).ok&&!s.read(owner+1,true).ok);
  bool wrong_thread=false;std::thread t([&]{wrong_thread=!s.read(owner,true).ok&&!s.save(owner,sample,0,true).saved;});t.join();verify(wrong_thread);
  verify(!s.save(owner,sample,0,false).saved&&!s.save(owner+1,sample,0,true).saved&&latest_file(root).empty());
  verify(!s.save(owner,sample,1,true).saved);
  auto saved=s.save(owner,sample,0,true);verify(saved.saved&&saved.changed&&saved.sequence==1&&s.read(owner,true).text==expected);
  auto encrypted=read_fixture(latest_file(root));verify(encrypted.starts_with("DBRP1")&&encrypted.find("Private synthetic draft")==std::string::npos);
  verify(!s.save(owner,L"stale",0,true).saved);
  verify(s.save(owner,expected,1,true).saved&&!s.save(owner,expected,1,true).changed);
  verify(s.save(owner,lone,1,true).saved&&s.read(owner,true).text==lone);
  s.close(owner);
 }
 {
  Store s(root.wstring(),owner,true);verify(s.state()==State::ready&&s.read(owner,true).text==lone&&s.read(owner,true).sequence==2);
  // Empty draft is an explicit valid Save, not automatic deletion.
  verify(s.save(owner,L" \t ",2,true).saved&&s.read(owner,true).text.empty());
  for(int n=0;n<10;n++){auto read=s.read(owner,true);auto result=s.save(owner,L"Revision "+std::to_wstring(n),read.sequence,true,true);verify(result.saved&&!result.retention_failed);}
  verify(s.read(owner,true).text==L"Revision 9");
  s.close(owner);
 }
 auto dir=root/"DottyNativePreviewBrain"/"DottyPreviewSettings";std::vector<fs::path> retained;
 for(auto const& e:fs::directory_iterator(dir))if(e.path().filename().wstring().starts_with(L"PreviewSettings-")&&e.path().extension()==L".json")retained.push_back(e.path());
 std::sort(retained.begin(),retained.end());verify(retained.size()==3);
 auto bad=retained.back();auto corrupted=read_fixture(bad);corrupted.back()^=1;write_fixture(bad,corrupted);
 {
  Store s(root.wstring(),owner,true);verify(s.state()==State::corrupt&&!s.read(owner,true).ok&&!s.save(owner,L"never overwrite",13,true).saved);
  // Previous retained sequence is 12, exact local review and explicit recovery.
  verify(!s.review_older(owner,12,false));auto prior=s.review_older(owner,12,true);verify(prior&&prior->text==L"Revision 8");
  verify(!s.recover_older(owner,*prior,13,false).saved);
  auto forged=*prior;forged.text+=L" altered";verify(!s.recover_older(owner,forged,13,true).saved);
  auto recovered=s.recover_older(owner,*prior,13,true);verify(recovered.saved&&recovered.sequence==14&&s.read(owner,true).text==L"Revision 8"&&read_fixture(bad)==corrupted);
 }
 {
  Store s(stale.wstring(),owner,true);verify(s.save(owner,L"Original",0,true).saved);
  auto f=latest_file(stale);auto b=read_fixture(f);b.back()^=1;write_fixture(f,b);
  verify(!s.read(owner,true).ok&&s.state()==State::blocked&&!s.save(owner,L"Overwrite",1,true).saved);
 }
 verify(!fs::exists(root/"DottyNativePreview")&&!fs::exists(root/"DottyNativePreviewPreferences")&&!fs::exists(root/"DottyNativePreviewConsent"));
 std::cout<<"PASS: "<<tests<<" private Brain draft exact UTF16, DPAPI, save/reopen, stale/recovery and bounded ordinary share\n";
}
