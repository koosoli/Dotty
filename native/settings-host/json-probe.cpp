#include <windows.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Data.Json.h>
#include <iostream>
using namespace winrt;
using namespace Windows::Data::Json;
int main(){
 init_apartment(apartment_type::multi_threaded);
 for(auto s:{L"{\"name\":\"\\ud800\",\"size\":1e309}",L"{\"name\":\"\\ud800\",\"size\":1e99}",L"{\"name\":\"\\udc00\"}",L"{\"a\":1,\"a\":2}",L"null",L"[]",L"{\"name\":\"\\u0000\"}"}){
  try{auto v=JsonValue::Parse(s);std::cout<<"type "<<int(v.ValueType());if(v.ValueType()==JsonValueType::Object){auto o=v.GetObject();if(o.HasKey(L"name")){auto n=o.GetNamedString(L"name");std::cout<<" name units "<<n.size();for(auto c:n)std::cout<<" "<<std::hex<<int(c)<<std::dec;}if(o.HasKey(L"size"))std::cout<<" size "<<o.GetNamedNumber(L"size");if(o.HasKey(L"a"))std::cout<<" duplicate "<<o.GetNamedNumber(L"a");}std::cout<<"\n";}
  catch(hresult_error const& e){std::cout<<"reject "<<std::hex<<e.code().value<<std::dec<<"\n";}
 }
 uninit_apartment();
}
