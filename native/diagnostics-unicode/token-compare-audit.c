typedef unsigned char uint8_t; typedef unsigned int uint32_t; typedef unsigned long long uint64_t;
uint32_t dotty_fixture_token_equal(const uint8_t *a,uint64_t alen,const uint8_t *b,uint64_t blen) {
    if(!a||!b||alen!=64||blen!=64)return 0;
    volatile uint32_t difference=0;
    for(uint32_t i=0;i<64;i++)difference |= (uint32_t)(a[i]^b[i]);
    return difference==0;
}
