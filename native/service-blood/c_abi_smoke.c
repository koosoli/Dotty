/* Compile/link direct C host against generated Blood header. No OS data,
 * no user UI. Static zeroed state and synthetic identities only. */
#include <windows.h>
#include "serviceprobe.h"
static serviceprobe_ServiceState s;
static serviceprobe_Identity root;
static serviceprobe_Binding b;
static serviceprobe_Token t;
void mainCRTStartup(void){
    (void)blood_thread_enter();
    root.a=1;root.b=2;root.c=3;
    if(dotty_service_init(&s,7,9,100,0,&root)!=1)ExitProcess(1);
    b.root.a=1;b.root.b=2;b.root.c=3;
    b.workspace_present=1;b.workspace.a=1;b.workspace.b=2;b.workspace.c=3;
    b.target_present=0;b.kind=0;b.length=3;b.bytes_hash.a=11;b.manifest_hash.a=22;
    if(dotty_service_prepare(&s,7,9,100,123,456,&b)!=1)ExitProcess(2);
    t.generation=s.output.generation;t.serial=s.output.serial;
    t.nonce_a=s.output.nonce_a;t.nonce_b=s.output.nonce_b;t.expiry=s.output.expiry;
    if(dotty_service_approve(&s,7,9,100,&t,1,&b)!=1)ExitProcess(3);
    if(dotty_service_approve(&s,7,9,100,&t,1,&b)!=2)ExitProcess(4);
    if(s.output.serial!=0||s.binding.length!=0||blood_last_trap_code()!=0)ExitProcess(5);
    blood_thread_leave();ExitProcess(0);
}
