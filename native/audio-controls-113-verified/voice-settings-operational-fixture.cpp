#include "audio-capability-projection.hpp"
#include <cassert>
#include <iostream>
extern "C" int32_t blood_thread_enter(void);
extern "C" void blood_thread_leave(void);
using namespace dotty_audio_preferences;
static dotty_voice_host::U16 u(std::u16string_view t){return {t.begin(),t.end()};}
static dotty_voice_host::Voice v(std::u16string_view label,std::u16string_view locale){return {u(label),u(locale)};}
int main(){assert(blood_thread_enter()==0);using dotty_voice_host::select;using dotty_voice_host::CatalogProof;
 CatalogProof catalog{{v(u"German Desktop",u"de-DE"),v(u"English HD",u"en-US"),v(u"German Natural",u"de-DE"),v(u"German Other",u"de-DE"),v(u"English Desktop",u"en-US"),v(u"German Neural",u"de-AT")},41,6000};
 dotty_voice_host::VoiceSettings s{};s.revision=41;s.language=1;s.engine=2;s.read_button=true;
 auto chosen=select(s,catalog,1000);assert(chosen&&*chosen==catalog.voices[2]); // German HD first stable rank over English HD.
 s.language=0;chosen=select(s,catalog,1000);assert(chosen&&*chosen==catalog.voices[1]);
 s.preferred=u(u"German Desktop");chosen=select(s,catalog,1000);assert(chosen&&*chosen==catalog.voices[0]); // explicit selection outranks language/HD.
 s.preferred.clear();s.language=1;CatalogProof fallback{{v(u"French HD",u"fr-FR"),v(u"English Desktop",u"en-US"),v(u"English Neural",u"en-GB")},41,6000};chosen=select(s,fallback,1000);assert(chosen&&*chosen==fallback.voices[2]);
 // The UI's requested voice is selection intent only, not a local audio grant.
 Receipts p;p.native_owner=p.actor_thread=true;p.windows_worker=true;auto caps=project(p,catalog,41,1000);assert(caps.audio.catalog&&!caps.audio.windows&&!caps.audio.read&&!caps.audio.sample&&!caps.audio.writable);
 auto options=choices(catalog,41,1000);assert(options&&options->size()==catalog.voices.size());for(size_t i=0;i<options->size();++i)assert((*options)[i].name==catalog.voices[i].label&&(*options)[i].locale==catalog.voices[i].locale&&(*options)[i].selectable);
 auto duplicate=catalog;duplicate.voices.push_back(duplicate.voices[2]);chosen=select(s,duplicate,1000);assert(!chosen);auto q=choices(duplicate,41,1000);assert(q&&!(*q)[2].selectable&&!q->back().selectable);
 assert(!select(s,catalog,6000));++s.revision;assert(!select(s,catalog,1000));assert(!choices(catalog,s.revision,1000));blood_thread_leave();std::cout<<"OK:actual unified Blood HD language preference, English fallback, explicit override, exact stale/duplicate proof, no implicit device consent\n";}
