#include <stdio.h>
#include <string.h>

#include "base64.h"

int main(void) {
    const char *text = "Hello, World!";
    char encoded[32];
    unsigned char decoded[32];
    size_t enc_len, dec_len;

    if (base64_encode((const unsigned char *)text, strlen(text),
                      encoded, sizeof(encoded), &enc_len) != BASE64_OK ||
        strcmp(encoded, "SGVsbG8sIFdvcmxkIQ==") != 0) {
        printf("encode failed\n");
        return 1;
    }

    if (base64_decode(encoded, enc_len, decoded, sizeof(decoded), &dec_len) != BASE64_OK ||
        dec_len != strlen(text) || memcmp(decoded, text, dec_len) != 0) {
        printf("decode failed\n");
        return 1;
    }

    printf("consumer OK: %s\n", encoded);
    return 0;
}
