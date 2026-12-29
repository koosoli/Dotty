// Synthetic serialization only, never reads the production mapping.
#include "layout-broker-adapter.cpp"
#include <cassert>
#include <iostream>
int main(){using namespace dotty_layout_diag;Payload p;p.surface=3;p.panel=5;p.windows[0]={exists|visible|hasBounds,-144,20,350,400,144};char buf[2048]{};size_t n=0;
 assert(encode_for_broker(p,buf,sizeof buf,&n)==0&&n>0&&n<=sizeof buf);
 std::string text(buf,n);assert(text.find("\"panel\":\"settings\"")!=std::string::npos&&text.find("\"x\":-144")!=std::string::npos);
 auto bad=p;bad.flags=1024;assert(encode_for_broker(bad,buf,sizeof buf,&n)==3);assert(encode_for_broker(std::nullopt,buf,sizeof buf,&n)==3&&std::string(buf,n)=="{\"available\":false}\n");
 assert(encode_for_broker(p,buf,1,&n)==2&&n==0);assert(encode_for_broker(p,buf,2049,&n)==2&&n==0);assert(encode_for_broker(p,nullptr,2048,&n)==2&&n==0);
 std::cout<<"PASS bounded broker projection synthetic only; no actual mapping read or process/action\n";
}
