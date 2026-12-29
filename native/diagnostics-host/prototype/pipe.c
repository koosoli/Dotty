#define WINVER 0x0A00
#define _WIN32_WINNT 0x0A00
#define NTDDI_VERSION 0x0A000000
#include <windows.h>
#include <bcrypt.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <locale.h>
#include <io.h>
#include <fcntl.h>
// Trusted parent framed transport. No real process runner, account, profile,
// path, socket, network, UI or command execution APIs in this fixture.
static BCRYPT_ALG_HANDLE hmac_alg;
static uint8_t hmac_key[32], expected_digest[32];
static int started=0, authorized=0, allow_tests=0, pending=0, cancelled=0;
static uint32_t equal_fixed(const uint8_t *a,const uint8_t *b,unsigned n) {
    volatile uint32_t diff=0;
    for(unsigned i=0;i<n;i++)diff|=(uint32_t)(a[i]^b[i]);
    return diff==0;
}
static void wipe_auth(void) {
    SecureZeroMemory(hmac_key,sizeof hmac_key);
    SecureZeroMemory(expected_digest,sizeof expected_digest);
    if(hmac_alg){BCryptCloseAlgorithmProvider(hmac_alg,0);hmac_alg=NULL;}
}
static uint32_t sha256(const uint8_t *data,unsigned len,uint8_t out[32]) {
    BCRYPT_ALG_HANDLE alg=NULL;
    if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,NULL,0)<0)return 0;
    NTSTATUS st=BCryptHash(alg,NULL,0,(PUCHAR)data,len,out,32);
    BCryptCloseAlgorithmProvider(alg,0);
    return st>=0;
}
static uint32_t hmac256(BCRYPT_ALG_HANDLE alg,const uint8_t *key,unsigned keylen,const uint8_t *data,unsigned len,uint8_t out[32]) {
    return alg&&BCryptHash(alg,(PUCHAR)key,keylen,(PUCHAR)data,len,out,32)>=0;
}
uint32_t dotty_host_crypto_selftest(void) {
    // RFC 4231 case 1; public standard test vector, never a launch capability.
    uint8_t key[20],digest[32];
    const uint8_t expected[32]={0xb0,0x34,0x4c,0x61,0xd8,0xdb,0x38,0x53,0x5c,0xa8,0xaf,0xce,0xaf,0x0b,0xf1,0x2b,0x88,0x1d,0xc2,0x00,0xc9,0x83,0x3d,0xa7,0x26,0xe9,0x37,0x6c,0x2e,0x32,0xcf,0xf7};
    memset(key,0x0b,sizeof key);
    BCRYPT_ALG_HANDLE alg=NULL;
    if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,NULL,BCRYPT_ALG_HANDLE_HMAC_FLAG)<0)return 0;
    uint32_t ok=hmac256(alg,key,sizeof key,(const uint8_t*)"Hi There",8,digest)&&equal_fixed(digest,expected,32);
    SecureZeroMemory(key,sizeof key);SecureZeroMemory(digest,sizeof digest);
    BCryptCloseAlgorithmProvider(alg,0);return ok;
}
void dotty_host_wipe(uint8_t *bytes,uint64_t n) {
    if(bytes&&n<=24579)SecureZeroMemory(bytes,(SIZE_T)n);
}
uint64_t dotty_host_read_frame(uint8_t *out,uint64_t cap);
static uint64_t frame(uint8_t *out,uint64_t cap,int bootstrap) {
    uint8_t header[12];
    if(fread(header,1,sizeof header,stdin)!=sizeof header)return 0;
    if(memcmp(header,"DTH3",4)||header[5]||header[6]||header[7])return 0;
    unsigned type=header[4];
    uint32_t len=(uint32_t)header[8]|(uint32_t)header[9]<<8|(uint32_t)header[10]<<16|(uint32_t)header[11]<<24;
    if(len>cap||!out)return 0;
    if(bootstrap){
        if(type!=0||len<33||len>161)return 0;
    }else{
        if(type<1||type>6)return 0;
        if((type==2&&len!=18)||(type==3&&len!=8)||(type==4&&len!=1)||(type==5&&len!=0)||(type==6&&len!=8))return 0;
    }
    if(len&&fread(out,1,len,stdin)!=len)return 0;
    if(type==4&&out[0]>3)return 0;
    // The trusted broker supplies exactly one untrusted NDJSON line as a
    // request frame: never let it turn into a host frame or multiline request.
    if(type==1&&memchr(out,'\n',len))return 0;
    return ((uint64_t)(bootstrap?6:type)<<32)|len;
}
uint32_t dotty_host_bootstrap(void) {
    uint8_t buf[161]={0},hex_token[64]={0},pack_digest[32]={0};
    const uint8_t expected_pack[32]={0x88,0x8c,0xde,0xf8,0x30,0x6a,0x45,0x38,0x78,0x12,0xca,0x71,0x20,0xd8,0x48,0x63,0x15,0x64,0x8d,0x46,0x6c,0x30,0x07,0x5c,0x78,0x48,0xb1,0x89,0xb2,0xfe,0x3e,0x4e};
    const uint8_t hex[]="0123456789abcdef";
    uint32_t flags=0;
    if(started)return 0;
    _setmode(_fileno(stdin),_O_BINARY);
    uint64_t meta=frame(buf,sizeof buf,1);
    if(!meta||buf[32]>1)goto done;
    {uint8_t any=0;for(unsigned i=0;i<32;i++)any|=buf[i];if(!any)goto done;}
    // Raw 32 random bytes come only from the trusted parent's private pipe.
    for(unsigned i=0;i<32;i++){hex_token[2*i]=hex[buf[i]>>4];hex_token[2*i+1]=hex[buf[i]&15];}
    if(BCryptOpenAlgorithmProvider(&hmac_alg,BCRYPT_SHA256_ALGORITHM,NULL,BCRYPT_ALG_HANDLE_HMAC_FLAG)<0)goto done;
    if(BCryptGenRandom(NULL,hmac_key,32,BCRYPT_USE_SYSTEM_PREFERRED_RNG)<0)goto done;
    if(!hmac256(hmac_alg,hmac_key,32,hex_token,64,expected_digest))goto done;
    allow_tests=buf[32]!=0;started=1;
    flags=1u|(allow_tests?2u:0u);
    if(sha256(buf+33,(unsigned)(meta&0xffffffffu)-33,pack_digest)&&equal_fixed(pack_digest,expected_pack,32))flags|=4;
done:
    SecureZeroMemory(buf,sizeof buf);SecureZeroMemory(hex_token,sizeof hex_token);SecureZeroMemory(pack_digest,sizeof pack_digest);
    if(!flags)wipe_auth();
    return flags;
}
uint64_t dotty_host_read_frame(uint8_t *out,uint64_t cap) {
    if(!started||cap!=24579)return 0;
    return frame(out,cap,0);
}
uint32_t dotty_host_verify_token(const uint8_t *candidate,uint64_t len) {
    if(!started||authorized||!hmac_alg||!candidate||len!=64)return 0;
    uint8_t digest[32]={0};
    uint32_t ok=hmac256(hmac_alg,hmac_key,32,candidate,64,digest)&&equal_fixed(digest,expected_digest,32);
    SecureZeroMemory(digest,sizeof digest);
    if(ok){authorized=1;wipe_auth();}
    return ok;
}
uint32_t dotty_fixture_writeline(const uint8_t *p,uint64_t n) {
    if(!p||n==0||n>51000)return 0;
    _setmode(_fileno(stdout),_O_BINARY);
    return fwrite(p,1,(size_t)n,stdout)==n && fflush(stdout)==0;
}
// Trusted runner scope is compile-time only; no request-controlled executable,
 // argv, cwd or env. This records the currently approved legacy contract, but
 // deliberately does not resolve or launch that executable in the fixture.
 static const char *const fixed_args[]={
     "--test", "--test-isolation=none",
     "app/tests/dot-bridge.test.cjs","app/tests/project-check.test.cjs","app/tests/protocol.test.cjs"
 };
 static const char *const fixed_env_keys[]={"SystemRoot","TEMP","TMP"};
 static const unsigned timeout_ms=15000;
 uint32_t dotty_host_runner_policy(void) {
     return sizeof fixed_args/sizeof fixed_args[0]==5 &&
       sizeof fixed_env_keys/sizeof fixed_env_keys[0]==3 &&
       !strcmp(fixed_args[0],"--test") &&
       !strcmp(fixed_args[1],"--test-isolation=none") &&
       timeout_ms==15000;
 }
 // Stub is deliberately incapable
// of launching the real fixed offline suite. No command, cwd, or env input.
uint32_t dotty_host_runner_start(void) {
    if(!started||!authorized||!allow_tests||pending||!dotty_host_runner_policy())return 0;
    pending=1;cancelled=0;return 1;
}
void dotty_host_runner_cancel(void) {if(pending)cancelled=1;}
uint32_t dotty_host_runner_tick(uint64_t elapsed) {
    // Synthetic trusted monotonic elapsed tick. No wall-clock wait, real job,
    // or subprocess here. Actual production runner must own its 15s timer.
    if(pending&&elapsed>=timeout_ms){cancelled=1;return 1;}return 0;
}
uint32_t dotty_host_runner_finish(uint32_t code) {
    if(!pending||code>3)return 0;
    // Synthetic trusted broker event 3 asks fixture stub to complete using
    // its actual cancellation state. Real child callback would supply 0..2.
    unsigned result=code==3?(cancelled?2:0):code;
    pending=0;cancelled=0;return result+1;
}
void dotty_host_shutdown(void) {
    wipe_auth();pending=0;cancelled=0;authorized=0;allow_tests=0;started=0;
}
// Compare positive normalized decimal against exact midpoint between adjacent
// positive binary64 values indexed by their lower unsigned IEEE754 bit pattern.
// 1e9 limbs suffice for 1075 powers of 5 (752 digits) + 54-bit significand.
static int midpoint_compare(const char *digits,int used,int scientific,uint64_t lower) {
    unsigned exp=(unsigned)((lower>>52)&2047u);
    uint64_t mant=(lower&UINT64_C(0xfffffffffffff))+(exp?UINT64_C(0x10000000000000):0);
    int power=(exp?(int)exp-1023-52:-1074)-1;
    uint64_t numerator=mant*2+1;
    uint32_t limb[128]={0};
    unsigned size=0;
    do {limb[size++]=(uint32_t)(numerator%1000000000u);numerator/=1000000000u;}while(numerator);
    unsigned factor=power<0?5:2,steps=(unsigned)(power<0?-power:power);
    for(unsigned j=0;j<steps;j++){
        uint64_t carry=0;
        for(unsigned i=0;i<size;i++){
            uint64_t m=(uint64_t)limb[i]*factor+carry;
            limb[i]=(uint32_t)(m%1000000000u);carry=m/1000000000u;
        }
        if(carry){if(size>=128)return 2;limb[size++]=(uint32_t)carry;}
    }
    char decimal[1153];
    int count=snprintf(decimal,sizeof decimal,"%u",limb[size-1]);
    if(count<=0)return 2;
    for(unsigned i=size-1;i>0;i--){
        int m=snprintf(decimal+count,sizeof(decimal)-(unsigned)count,"%09u",limb[i-1]);
        if(m!=9)return 2;count+=m;
    }
    int midpoint_sci=count+(power<0?power:0)-1;
    if(scientific<midpoint_sci)return -1;
    if(scientific>midpoint_sci)return 1;
    int max=used>count?used:count;
    for(int i=0;i<max;i++){
        char a=i<used?digits[i]:'0',b=i<count?decimal[i]:'0';
        if(a<b)return -1;if(a>b)return 1;
    }
    return 0;
}
static double exact_correct(const char *digits,int used,int scientific,double estimate,int neg) {
    const uint64_t inf=UINT64_C(0x7ff0000000000000);
    uint64_t u=0;memcpy(&u,&estimate,8);u&=UINT64_C(0x7fffffffffffffff);
    if(u>inf)return NAN;
    for(unsigned iteration=0;iteration<4;iteration++){
        if(u>0){
            int lower=midpoint_compare(digits,used,scientific,u-1);
            if(lower==2)return NAN;
            if(lower<0||(lower==0&&(u&1))){u--;continue;}
        }
        if(u<inf){
            int upper=midpoint_compare(digits,used,scientific,u);
            if(upper==2)return NAN;
            if(upper>0||(upper==0&&(u&1))){u++;continue;}
        }
        if(neg)u|=UINT64_C(0x8000000000000000);
        double result=0.0;memcpy(&result,&u,8);return result;
    }
    return NAN;
}
double dotty_fixture_parse_number(const uint8_t *p,uint64_t n) {
    if(!p||!n||n>8193)return NAN;
    // Normalize already grammar-checked decimal before UCRT. This prevents
    // CRT exponent clamping from misreading many-digit cancelling exponent
    // inputs. 780 significant digits plus sticky exceeds any binary64
    // halfway boundary's finite decimal significant-digit length.
    uint64_t i=0;int neg=0;if(p[i]=='-'){neg=1;i++;}
    int point=0,before=0,zeros=0,seen=0,used=0,sticky=0;
    char digits[781];
    while(i<n&&p[i]!='e'&&p[i]!='E'){
        unsigned ch=p[i++];
        if(ch=='.'){point=1;continue;}
        if(!point)before++;
        if(!seen&&ch=='0'){zeros++;continue;}
        seen=1;
        if(used<780)digits[used++]=(char)ch;
        else if(ch!='0')sticky=1;
    }
    if(!seen)return neg?-0.0:0.0;
    int exponent=0,esign=1;
    if(i<n){
        i++;
        if(i<n&&(p[i]=='+'||p[i]=='-')){if(p[i]=='-')esign=-1;i++;}
        while(i<n){if(exponent<1000000)exponent=exponent*10+(p[i]-'0');i++;}
        exponent*=esign;
    }
    int scientific=exponent+before-zeros-1;
    if(scientific>309)return neg?-INFINITY:INFINITY;
    if(scientific< -325)return neg?-0.0:0.0;
    if(sticky)digits[used++]='1';
    else while(used>1&&digits[used-1]=='0')used--;
    char buf[800];unsigned pos=0;
    if(neg)buf[pos++]='-';
    buf[pos++]=digits[0];
    if(used>1){buf[pos++]='.';memcpy(buf+pos,digits+1,used-1);pos+=used-1;}
    int m=snprintf(buf+pos,sizeof(buf)-pos,"e%d",scientific);
    if(m<0||(unsigned)m>=sizeof(buf)-pos)return NAN;
    _locale_t loc=_create_locale(LC_NUMERIC,"C");
    if(!loc)return NAN;
    double d=_strtod_l(buf,NULL,loc); _free_locale(loc);
    // Exact fast path for integers with <=15 significant decimal digits.
    if(scientific>=0&&scientific<15&&used<=scientific+1)return d;
    return exact_correct(digits,used,scientific,d,neg);
}
static unsigned number_digits(uint64_t m,char *out) {
    char reverse[24]; unsigned n=0;
    do { reverse[n++]=(char)('0'+m%10); m/=10; }while(m);
    for(unsigned i=0;i<n;i++)out[i]=reverse[n-1-i];
    return n;
}
static unsigned exponent_append(int exp,char *out) {
    unsigned n=0;
    if(exp<0){out[n++]='-';exp=-exp;}else out[n++]='+';
    return n+number_digits((uint64_t)exp,out+n);
}
static unsigned decimal_candidate(uint64_t m,int scale,char *out) {
    unsigned n=number_digits(m,out);out[n++]='e';
    n+=exponent_append(scale,out+n);out[n]=0;return n;
}
uint32_t dotty_fixture_format_number(double d,uint8_t *out,uint64_t cap) {
    if(!out||cap<64)return 0;
    if(!isfinite(d)){memcpy(out,"null",4);return 4;}
    if(d==0.0){out[0]='0';return 1;}
    double x=fabs(d);
    _locale_t loc=_create_locale(LC_NUMERIC,"C");
    if(!loc)return 0;
    char sci[64],candidate[64];uint64_t m=0;int scale=0;int found=0;
    for(int p=0;p<=16;p++){
        int n=_snprintf_l(sci,sizeof sci,"%.*e",loc,p,x);
        if(n<=0||n>=(int)sizeof sci)break;
        char *e=strchr(sci,'e');if(!e)break;
        m=0;for(char *c=sci;c<e;c++)if(*c!='.')m=m*10+(unsigned)(*c-'0');
        scale=atoi(e+1)-p;
        if(_strtod_l(sci,NULL,loc)==x){found=1;break;}
        // Decimal precision boundary (1.00eX has predecessor 9.99e(X-1)).
        uint64_t lower=m-1;int lower_scale=scale;
        uint64_t decade=1;for(int j=0;j<p;j++)decade*=10;
        if(m==decade){lower=m*10-1;lower_scale=scale-1;}
        if(lower>0){
            decimal_candidate(lower,lower_scale,candidate);
            if(_strtod_l(candidate,NULL,loc)==x){m=lower;scale=lower_scale;found=1;break;}
        }
        decimal_candidate(m+1,scale,candidate);
        if(_strtod_l(candidate,NULL,loc)==x){m++;found=1;break;}
    }
    _free_locale(loc);
    if(!found)return 0;
    while(m%10==0){m/=10;scale++;}
    char digits[24];int k=(int)number_digits(m,digits),position=k+scale;
    unsigned n=0;
    if(d<0)out[n++]='-';
    if(k<=position&&position<=21){
        memcpy(out+n,digits,k);n+=k;
        for(int i=k;i<position;i++)out[n++]='0';
    }else if(position>0&&position<=21){
        memcpy(out+n,digits,position);n+=position;out[n++]='.';
        memcpy(out+n,digits+position,k-position);n+=k-position;
    }else if(position>-6&&position<=0){
        out[n++]='0';out[n++]='.';
        for(int i=position;i<0;i++)out[n++]='0';
        memcpy(out+n,digits,k);n+=k;
    }else{
        out[n++]=digits[0];
        if(k>1){out[n++]='.';memcpy(out+n,digits+1,k-1);n+=k-1;}
        out[n++]='e';n+=exponent_append(position-1,(char*)out+n);
    }
    return n<=cap?n:0;
}
