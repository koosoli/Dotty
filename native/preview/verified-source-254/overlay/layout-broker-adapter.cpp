// Fixed C ABI for the authenticated native diagnostics broker. Same read-only
// mapping as --layout-status, no shell/process, path, HWND, arbitrary args,
// command or user data. Broker supplies its own bounded output buffer.
#include "local-layout-diagnostic.hpp"
#include <cstddef>
#include <cstring>
namespace dotty_layout_diag{
inline uint32_t encode_for_broker(std::optional<Payload> const& p,char* out,size_t cap,size_t* actual)noexcept{
 if(!actual)return 2;*actual=0;if(!out||!cap||cap>2048)return 2;
 try{auto text=public_json(p);if(text.empty()||text.size()>cap||text.size()>2048)return 2;std::memcpy(out,text.data(),text.size());*actual=text.size();return text=="{\"available\":false}\n"?3u:0u;}catch(...){return 2;}
}
}
extern "C" uint32_t dotty_read_layout_status(char* out,size_t capacity,size_t* actual)noexcept{
 try{return dotty_layout_diag::encode_for_broker(dotty_layout_diag::read(),out,capacity,actual);}
 catch(...){if(actual)*actual=0;return 2;}
}
