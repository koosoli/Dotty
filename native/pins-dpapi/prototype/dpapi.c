// Narrow Windows-native adapter. No file, network, account/session/key access.
// Only caller-owned bounded buffers and Windows OS-user DPAPI; no machine flag.
#include <windows.h>
#include <wincrypt.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>

#define PIN_MAX 1048576u
#define PIN_ENTROPY 35u

static uint64_t dpapi_operation(
    int encrypt, const uint8_t *input, size_t input_len,
    const uint8_t *entropy, size_t entropy_len,
    uint8_t *output, size_t output_cap)
{
    if (!output || output_cap == 0 || output_cap > PIN_MAX) return 0;
    SecureZeroMemory(output, output_cap);
    if (!input || input_len == 0 || input_len > PIN_MAX ||
        !entropy || entropy_len != PIN_ENTROPY) return 0;
    DATA_BLOB in = {(DWORD)input_len, (BYTE *)input};
    DATA_BLOB optional = {(DWORD)entropy_len, (BYTE *)entropy};
    DATA_BLOB out = {0, NULL};
    BOOL ok;
    if (encrypt) {
        ok = CryptProtectData(&in, NULL, &optional, NULL, NULL,
                              CRYPTPROTECT_UI_FORBIDDEN, &out);
    } else {
        ok = CryptUnprotectData(&in, NULL, &optional, NULL, NULL,
                                CRYPTPROTECT_UI_FORBIDDEN, &out);
    }
    uint64_t result = 0;
    if (ok && out.pbData && out.cbData && out.cbData <= output_cap) {
        memcpy(output, out.pbData, out.cbData);
        result = out.cbData;
    }
    // Always release the OS-allocated output; clear decrypted plaintext even
    // when the caller's capacity is too small. Encryption output is also wiped.
    if (out.pbData) {
        SecureZeroMemory(out.pbData, out.cbData);
        LocalFree(out.pbData);
    }
    return result;
}

uint64_t dotty_pin_dpapi_protect(
    const uint8_t *input, size_t input_len, const uint8_t *entropy, size_t entropy_len,
    uint8_t *output, size_t output_cap)
{
    return dpapi_operation(1,input,input_len,entropy,entropy_len,output,output_cap);
}

uint64_t dotty_pin_dpapi_unprotect(
    const uint8_t *input, size_t input_len, const uint8_t *entropy, size_t entropy_len,
    uint8_t *output, size_t output_cap)
{
    return dpapi_operation(0,input,input_len,entropy,entropy_len,output,output_cap);
}
