// Pure source-only fixture body. The separate visual owner itself is not
// shown; tests actual internal DComp hide/close, plus synthetic owner model.
#include "owner-lease.hpp"
#include <psapi.h>
#include <numeric>
struct OwnedSample {uint64_t privateBytes{},workingBytes{};unsigned live{};};
static std::optional<OwnedSample> ownedSample(std::vector<LocalPreviewPort::RetirementProcess> const& group){OwnedSample out{};for(auto const& p:group){auto w=WaitForSingleObject(p.handle,0);if(w==WAIT_OBJECT_0)continue;if(w!=WAIT_TIMEOUT)return{};PROCESS_MEMORY_COUNTERS_EX m{};m.cb=sizeof m;if(!GetProcessMemoryInfo(p.handle,reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&m),sizeof m)){if(WaitForSingleObject(p.handle,0)==WAIT_OBJECT_0)continue;return{};}out.privateBytes+=m.PrivateUsage;out.workingBytes+=m.WorkingSetSize;++out.live;}return out;}
