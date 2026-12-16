#include <stdio.h>
#include <string.h>

#include "base64.h"

static int failures = 0;

#define CHECK(cond)                                                    \
    do {                                                               \
        if (!(cond)) {                                                 \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);     \
            failures++;                                                \
        }                                                              \
    } while (0)

/* 인코딩 결과가 expected 와 같은지, 다시 디코딩하면 원본이 나오는지 확인 */
static void check_roundtrip(const char *plain, const char *expected) {
    char enc[128];
    unsigned char dec[128];
    size_t enc_len = 0;
    size_t dec_len = 0;
    size_t plain_len = strnlen(plain, sizeof enc);

    CHECK(base64_encode((const unsigned char *)plain, plain_len,
                        enc, sizeof(enc), &enc_len) == BASE64_OK);
    CHECK(enc_len == strlen(expected));
    CHECK(strcmp(enc, expected) == 0);

    CHECK(base64_decode(enc, enc_len, dec, sizeof(dec), &dec_len) == BASE64_OK);
    CHECK(dec_len == plain_len);
    CHECK(memcmp(dec, plain, plain_len) == 0);

    printf("\"%s\" -> \"%s\"\n", plain, enc);
}

int main(void) {
    /* RFC 4648 테스트 벡터 */
    check_roundtrip("", "");
    check_roundtrip("f", "Zg==");
    check_roundtrip("fo", "Zm8=");
    check_roundtrip("foo", "Zm9v");
    check_roundtrip("foob", "Zm9vYg==");
    check_roundtrip("fooba", "Zm9vYmE=");
    check_roundtrip("foobar", "Zm9vYmFy");
    check_roundtrip("Hello, World!", "SGVsbG8sIFdvcmxkIQ==");

    /* 바이너리 데이터 (0x00, 0xFF 포함) */
    {
        const unsigned char bin[] = {0x00, 0xFF, 0x10, 0x80, 0x7F};
        char enc[16];
        unsigned char dec[16];
        size_t enc_len;
        size_t dec_len;

        CHECK(base64_encode(bin, sizeof(bin), enc, sizeof(enc), &enc_len) == BASE64_OK);
        CHECK(strcmp(enc, "AP8QgH8=") == 0);
        CHECK(base64_decode(enc, enc_len, dec, sizeof(dec), &dec_len) == BASE64_OK);
        CHECK(dec_len == sizeof(bin) && memcmp(dec, bin, sizeof(bin)) == 0);
    }

    /* out 을 NULL 로 주면 필요한 크기만 알려준다 */
    {
        size_t need;
        CHECK(base64_encode((const unsigned char *)"foo", 3, NULL, 0, &need) == BASE64_OK);
        CHECK(need == 5); /* "Zm9v" + '\0' */
        CHECK(base64_decode("Zm9vYg==", 8, NULL, 0, &need) == BASE64_OK);
        CHECK(need == 4);
    }

    /* 버퍼 부족 */
    {
        char small[4];
        unsigned char small_dec[2];
        size_t len;
        CHECK(base64_encode((const unsigned char *)"foo", 3, small, sizeof(small), &len) == BASE64_ERR_BUFFER_SMALL);
        CHECK(len == 5);
        CHECK(base64_decode("Zm9v", 4, small_dec, sizeof(small_dec), &len) == BASE64_ERR_BUFFER_SMALL);
        CHECK(len == 3);
    }

    /* 잘못된 입력 */
    {
        unsigned char dec[16];
        size_t len;
        CHECK(base64_decode("Zm9", 3, dec, sizeof(dec), &len) == BASE64_ERR_INVALID_INPUT);  /* 길이가 4의 배수 아님 */
        CHECK(base64_decode("Zm9!", 4, dec, sizeof(dec), &len) == BASE64_ERR_INVALID_INPUT); /* 잘못된 문자 */
        CHECK(base64_decode("Z=9v", 4, dec, sizeof(dec), &len) == BASE64_ERR_INVALID_INPUT); /* 중간에 패딩 */
        CHECK(base64_decode("Z===", 4, dec, sizeof(dec), &len) == BASE64_ERR_INVALID_INPUT); /* 패딩 3개 */
    }

    /* NULL 인자 */
    {
        char enc[8];
        CHECK(base64_encode(NULL, 3, enc, sizeof(enc), NULL) == BASE64_ERR_NULL_ARG);
        CHECK(base64_decode(NULL, 4, NULL, 0, NULL) == BASE64_ERR_NULL_ARG);
    }

    /* 버전 매크로 */
    {
        char expected[32];
        snprintf(expected, sizeof(expected), "%d.%d.%d",
                 BASE64_VERSION_MAJOR, BASE64_VERSION_MINOR, BASE64_VERSION_PATCH);
        CHECK(strcmp(BASE64_VERSION_STRING, expected) == 0);
        CHECK(BASE64_VERSION_NUMBER == BASE64_VERSION_MAJOR * 10000 +
                                       BASE64_VERSION_MINOR * 100 +
                                       BASE64_VERSION_PATCH);
#ifdef BASE64_PROJECT_VERSION
        /* CMake 가 읽은 project() 버전과 헤더 버전이 같은지 */
        CHECK(strcmp(BASE64_VERSION_STRING, BASE64_PROJECT_VERSION) == 0);
#endif
        printf("version %s (%d)\n", BASE64_VERSION_STRING, BASE64_VERSION_NUMBER);
    }

    if (failures == 0) {
        printf("All tests passed.\n");
        return 0;
    }
    printf("%d test(s) failed.\n", failures);
    return 1;
}
