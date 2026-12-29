#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <locale.h>
#include <io.h>
#include <fcntl.h>
// Fixture-only stdio, no network/child/file/profile or user data API.
uint32_t dotty_fixture_readline(uint8_t *out, uint64_t cap) {
    if(cap!=24579 || !out)return 0;
    _setmode(_fileno(stdin),_O_BINARY);
    uint64_t n=0; int c; int excess=0;
    while ((c=fgetc(stdin))!=EOF) {
        if(c=='\n')return excess?24581:(uint32_t)n+1;
        if(n==cap)excess=1; else out[n++]=(uint8_t)c;
    }
    return 0;
}
uint32_t dotty_fixture_writeline(const uint8_t *p,uint64_t n) {
    if(!p||n==0||n>51000)return 0;
    _setmode(_fileno(stdout),_O_BINARY);
    return fwrite(p,1,(size_t)n,stdout)==n && fflush(stdout)==0;
}
uint32_t dotty_fixture_allow_tests(void) {
    return __argc==2 && !strcmp(__argv[1],"--allow-offline-tests");
}
uint32_t dotty_fixture_token_equal(const uint8_t *a,uint64_t alen,const uint8_t *b,uint64_t blen) {
    if(!a||!b||alen!=64||blen!=64)return 0;
    volatile uint32_t difference=0;
    for(uint32_t i=0;i<64;i++)difference |= (uint32_t)(a[i]^b[i]);
    return difference==0;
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
