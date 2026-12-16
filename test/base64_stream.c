/*
 * 스트리밍 API 테스트
 *
 * 핵심 확인 사항: 입력을 어떤 크기로 나눠 넣어도 한 번에 처리한 결과(base64_encode /
 * base64_decode)와 똑같아야 하고, 각 호출이 문서에 적힌 출력 크기를 넘지 않아야 한다.
 */
#include <stdio.h>
#include <stdlib.h>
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

/* 재현 가능한 의사 난수 (xorshift32) */
static unsigned int rng_state = 2463534242u;
static unsigned int rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

/* 출력 버퍼 뒤에 붙여서 넘침을 잡아내는 감시 바이트 */
#define GUARD_LEN  16
#define GUARD_BYTE 0xA5

static void set_guard(unsigned char *p) { memset(p, GUARD_BYTE, GUARD_LEN); }
static int guard_ok(const unsigned char *p) {
    for (int i = 0; i < GUARD_LEN; i++) {
        if (p[i] != GUARD_BYTE) return 0;
    }
    return 1;
}

/* 조각 크기를 정하는 방식. 0 이면 무작위(1~17), 그 외에는 고정 크기 (호출 쪽에서 최대 64로 자름) */
static size_t next_chunk(size_t mode, size_t remaining) {
    size_t n = mode == 0 ? (size_t)(rng() % 17 + 1) : mode;
    return n < remaining ? n : remaining;
}

/*
 * data 를 mode 방식으로 나눠 스트리밍 인코딩한다. 결과를 out 에 '\0' 과 함께 쓰고 길이를 돌려준다.
 * 호출마다 정확히 BASE64_STREAM_ENCODE_SIZE 만큼의 버퍼만 주고 넘침을 검사한다.
 */
static size_t stream_encode(const unsigned char *data, size_t len, size_t mode, char *out) {
    struct base64_state st;
    unsigned char buf[BASE64_STREAM_ENCODE_SIZE(64) + GUARD_LEN];
    size_t total = 0;
    size_t i = 0;

    base64_stream_encode_init(&st, BASE64_FLAG_NONE);
    while (i < len) {
        size_t n = next_chunk(mode, len - i);
        if (n > 64) n = 64;
        size_t cap = BASE64_STREAM_ENCODE_SIZE(n);
        size_t olen = (size_t)-1;

        set_guard(buf + cap);
        base64_stream_encode(&st, (const char *)data + i, n, (char *)buf, &olen);
        CHECK(olen <= cap);
        CHECK(guard_ok(buf + cap));
        memcpy(out + total, buf, olen);
        total += olen;
        i += n;
    }

    size_t olen = (size_t)-1;
    set_guard(buf + BASE64_STREAM_ENCODE_FINAL_SIZE);
    base64_stream_encode_final(&st, (char *)buf, &olen);
    CHECK(olen == 0 || olen == 4);
    CHECK(guard_ok(buf + BASE64_STREAM_ENCODE_FINAL_SIZE));
    memcpy(out + total, buf, olen);
    total += olen;
    out[total] = '\0';
    return total;
}

/* text 를 mode 방식으로 나눠 스트리밍 디코딩한다. 반환값은 마지막 호출의 결과 코드 */
static int stream_decode(const char *text, size_t len, size_t mode, int flags,
                         unsigned char *out, size_t *out_len, unsigned int *pending) {
    struct base64_state st;
    unsigned char buf[BASE64_STREAM_DECODE_SIZE(64) + GUARD_LEN];
    size_t total = 0;
    size_t i = 0;
    int rc = BASE64_OK;

    base64_stream_decode_init(&st, flags);
    while (i < len) {
        size_t n = next_chunk(mode, len - i);
        if (n > 64) n = 64;
        size_t cap = BASE64_STREAM_DECODE_SIZE(n);
        size_t olen = (size_t)-1;

        set_guard(buf + cap);
        rc = base64_stream_decode(&st, text + i, n, (char *)buf, &olen);
        CHECK(olen <= cap);
        CHECK(guard_ok(buf + cap));
        memcpy(out + total, buf, olen);
        total += olen;
        i += n;
        if (rc != BASE64_OK) break;
    }

    *out_len = total;
    if (pending) *pending = st.bytes;
    return rc;
}

/* 한 번에 처리한 결과와 여러 방식으로 나눠 처리한 결과가 같은지 확인 */
static void check_equivalence(const unsigned char *data, size_t len) {
    static const size_t modes[] = {1, 2, 3, 4, 5, 7, 64, 0, 0, 0};
    char *expected = malloc(len / 3 * 4 + 8);
    char *enc = malloc(len / 3 * 4 + 8);
    unsigned char *dec = malloc(len + 8);
    size_t exp_len;

    CHECK(base64_encode(data, len, expected, len / 3 * 4 + 8, &exp_len) == BASE64_OK);

    for (size_t m = 0; m < sizeof(modes) / sizeof(modes[0]); m++) {
        size_t enc_len = stream_encode(data, len, modes[m], enc);
        CHECK(enc_len == exp_len);
        CHECK(memcmp(enc, expected, exp_len) == 0);

        for (size_t dm = 0; dm < sizeof(modes) / sizeof(modes[0]); dm += 3) {
            size_t dec_len = 0;
            unsigned int pending = 99;
            CHECK(stream_decode(enc, enc_len, modes[dm], BASE64_FLAG_NONE,
                                dec, &dec_len, &pending) == BASE64_OK);
            CHECK(dec_len == len);
            CHECK(memcmp(dec, data, len) == 0);
            CHECK(pending == 0);
        }
    }

    free(expected);
    free(enc);
    free(dec);
}

/* 한 번의 호출로 디코딩하고 결과 코드를 돌려준다 */
static int decode_once(const char *text, int flags, unsigned char *out, size_t *out_len,
                       unsigned int *pending) {
    return stream_decode(text, strnlen(text, 64), 64, flags, out, out_len, pending);
}

int main(void) {
    /* RFC 4648 테스트 벡터를 1바이트씩, 한 번에 */
    {
        static const char *vectors[][2] = {
            {"", ""}, {"f", "Zg=="}, {"fo", "Zm8="}, {"foo", "Zm9v"},
            {"foob", "Zm9vYg=="}, {"fooba", "Zm9vYmE="}, {"foobar", "Zm9vYmFy"},
        };
        for (size_t i = 0; i < sizeof(vectors) / sizeof(vectors[0]); i++) {
            const char *plain = vectors[i][0];
            const char *b64 = vectors[i][1];
            size_t plain_len = strnlen(plain, 16);
            size_t b64_len = strnlen(b64, 16);
            char enc[32];
            unsigned char dec[32];
            size_t dec_len;

            CHECK(stream_encode((const unsigned char *)plain, plain_len, 1, enc) == b64_len);
            CHECK(strcmp(enc, b64) == 0);
            CHECK(stream_encode((const unsigned char *)plain, plain_len, 64, enc) == b64_len);
            CHECK(strcmp(enc, b64) == 0);

            CHECK(stream_decode(b64, b64_len, 1, BASE64_FLAG_NONE, dec, &dec_len, NULL) == BASE64_OK);
            CHECK(dec_len == plain_len && memcmp(dec, plain, dec_len) == 0);
        }
    }

    /* 길이 0~300 의 무작위 데이터, 여러 방식으로 나눠 넣기 */
    {
        unsigned char data[300];
        for (size_t len = 0; len <= sizeof(data); len++) {
            for (size_t i = 0; i < len; i++) data[i] = (unsigned char)rng();
            check_equivalence(data, len);
        }
    }

    /* 큰 데이터 (1 MiB) */
    {
        size_t len = 1u << 20;
        unsigned char *data = malloc(len);
        for (size_t i = 0; i < len; i++) data[i] = (unsigned char)rng();
        check_equivalence(data, len);
        free(data);
    }

    /* '=' 패딩이 조각 경계에 걸리는 경우 */
    {
        struct base64_state st;
        char out[8];
        size_t n1;
        size_t n2;

        base64_stream_decode_init(&st, BASE64_FLAG_NONE);
        CHECK(base64_stream_decode(&st, "Zg=", 3, out, &n1) == BASE64_OK);
        CHECK(st.bytes != 0);                                    /* 아직 '=' 하나가 모자람 */
        CHECK(base64_stream_decode(&st, "=", 1, out + n1, &n2) == BASE64_OK);
        CHECK(n1 + n2 == 1 && out[0] == 'f');
        CHECK(st.bytes == 0);

        base64_stream_decode_init(&st, BASE64_FLAG_NONE);
        CHECK(base64_stream_decode(&st, "Zm8", 3, out, &n1) == BASE64_OK);
        CHECK(n1 == 0);
        CHECK(base64_stream_decode(&st, "=", 1, out, &n2) == BASE64_OK);
        CHECK(n2 == 2 && memcmp(out, "fo", 2) == 0);
    }

    /* 줄바꿈된 입력 (MIME: 76글자마다 \r\n) */
    {
        unsigned char data[200];
        char enc[300];
        char wrapped[400];
        unsigned char dec[256];
        size_t enc_len;
        size_t w = 0;
        size_t dec_len;

        for (size_t i = 0; i < sizeof(data); i++) data[i] = (unsigned char)rng();
        CHECK(base64_encode(data, sizeof(data), enc, sizeof(enc), &enc_len) == BASE64_OK);
        for (size_t i = 0; i < enc_len; i++) {
            if (i > 0 && i % 76 == 0) { wrapped[w++] = '\r'; wrapped[w++] = '\n'; }
            wrapped[w++] = enc[i];
        }
        wrapped[w++] = '\r';
        wrapped[w++] = '\n';                                   /* 패딩 뒤의 줄바꿈도 허용 */

        for (size_t mode = 0; mode <= 5; mode++) {
            CHECK(stream_decode(wrapped, w, mode, BASE64_FLAG_SKIP_WHITESPACE,
                                dec, &dec_len, NULL) == BASE64_OK);
            CHECK(dec_len == sizeof(data) && memcmp(dec, data, sizeof(data)) == 0);
        }

        /* 플래그가 없으면 줄바꿈은 잘못된 입력 */
        CHECK(stream_decode(wrapped, w, 64, BASE64_FLAG_NONE, dec, &dec_len, NULL)
              == BASE64_ERR_INVALID_INPUT);

        /* 공백과 탭도 무시 */
        CHECK(decode_once(" Zm 9v\tYm\nFy ", BASE64_FLAG_SKIP_WHITESPACE, dec, &dec_len, NULL) == BASE64_OK);
        CHECK(dec_len == 6 && memcmp(dec, "foobar", 6) == 0);
    }

    /* 잘못된 입력 */
    {
        unsigned char dec[64];
        size_t len;

        CHECK(decode_once("Zm9!", 0, dec, &len, NULL) == BASE64_ERR_INVALID_INPUT);    /* 잘못된 문자 */
        CHECK(decode_once("=AAA", 0, dec, &len, NULL) == BASE64_ERR_INVALID_INPUT);    /* 첫째 자리 '=' */
        CHECK(decode_once("A=AA", 0, dec, &len, NULL) == BASE64_ERR_INVALID_INPUT);    /* 둘째 자리 '=' */
        CHECK(decode_once("Z===", 0, dec, &len, NULL) == BASE64_ERR_INVALID_INPUT);    /* 패딩 3개 */
        CHECK(decode_once("Zg=A", 0, dec, &len, NULL) == BASE64_ERR_INVALID_INPUT);    /* '=' 다음 데이터 */
        CHECK(decode_once("Zg===", 0, dec, &len, NULL) == BASE64_ERR_INVALID_INPUT);   /* '=' 가 하나 더 */
        CHECK(decode_once("Zm8==", 0, dec, &len, NULL) == BASE64_ERR_INVALID_INPUT);
        CHECK(decode_once("Zg==Zg==", 0, dec, &len, NULL) == BASE64_ERR_INVALID_INPUT); /* 패딩 뒤에 데이터 */
        CHECK(decode_once("Zm8=Zm8=", 0, dec, &len, NULL) == BASE64_ERR_INVALID_INPUT);
        CHECK(decode_once("Zg== \n", 0, dec, &len, NULL) == BASE64_ERR_INVALID_INPUT); /* 플래그 없는 공백 */

        /* 오류 직전까지 디코딩한 바이트는 출력된다 */
        CHECK(decode_once("Zm9vYg!!", 0, dec, &len, NULL) == BASE64_ERR_INVALID_INPUT);
        CHECK(len == 3 && memcmp(dec, "foo", 3) == 0);

        /* 한 번 오류가 나면 init 전까지 계속 오류 */
        struct base64_state st;
        char out[16];
        base64_stream_decode_init(&st, BASE64_FLAG_NONE);
        CHECK(base64_stream_decode(&st, "Zm9!", 4, out, &len) == BASE64_ERR_INVALID_INPUT);
        CHECK(base64_stream_decode(&st, "Zm9v", 4, out, &len) == BASE64_ERR_INVALID_INPUT);
        CHECK(len == 0);
        base64_stream_decode_init(&st, BASE64_FLAG_NONE);
        CHECK(base64_stream_decode(&st, "Zm9v", 4, out, &len) == BASE64_OK);
        CHECK(len == 3);
    }

    /* 입력이 덜 끝난 경우: 반환값은 OK 이지만 state.bytes 로 알 수 있다 */
    {
        unsigned char dec[16];
        size_t len;
        unsigned int pending;

        CHECK(decode_once("Zm9", 0, dec, &len, &pending) == BASE64_OK);
        CHECK(len == 0 && pending == 3);
        CHECK(decode_once("Zm9vY", 0, dec, &len, &pending) == BASE64_OK);
        CHECK(len == 3 && pending == 1);
        CHECK(decode_once("Zg=", 0, dec, &len, &pending) == BASE64_OK);
        CHECK(pending != 0);
        CHECK(decode_once("Zg==", 0, dec, &len, &pending) == BASE64_OK);
        CHECK(pending == 0);
    }

    /* 인코딩: final 뒤에 같은 state 를 다시 쓰기, 남은 바이트가 없을 때 final */
    {
        struct base64_state st;
        char out[16];
        size_t n1;
        size_t n2;

        base64_stream_encode_init(&st, BASE64_FLAG_NONE);
        base64_stream_encode(&st, "foo", 3, out, &n1);
        base64_stream_encode_final(&st, out + n1, &n2);
        CHECK(n1 == 4 && n2 == 0 && memcmp(out, "Zm9v", 4) == 0);

        base64_stream_encode(&st, "f", 1, out, &n1);              /* final 이 state 를 비웠으므로 새 스트림 */
        base64_stream_encode_final(&st, out + n1, &n2);
        CHECK(n1 == 0 && n2 == 4 && memcmp(out, "Zg==", 4) == 0);
    }

    /* NULL 인자 */
    {
        struct base64_state st;
        char out[16];
        size_t len = 99;

        base64_stream_encode_init(NULL, 0);                       /* 아무 일도 안 일어나야 함 */
        base64_stream_decode_init(NULL, 0);

        base64_stream_encode_init(&st, BASE64_FLAG_NONE);
        base64_stream_encode(&st, NULL, 0, out, &len);           /* 길이 0 이면 src 는 NULL 가능 */
        CHECK(len == 0);
        len = 99;
        base64_stream_encode(&st, NULL, 3, out, &len);
        CHECK(len == 0);
        base64_stream_encode(NULL, "foo", 3, out, &len);
        base64_stream_encode(&st, "foo", 3, NULL, &len);
        base64_stream_encode(&st, "foo", 3, out, NULL);
        base64_stream_encode_final(NULL, out, &len);
        base64_stream_encode_final(&st, NULL, &len);
        base64_stream_encode_final(&st, out, NULL);

        base64_stream_decode_init(&st, BASE64_FLAG_NONE);
        CHECK(base64_stream_decode(&st, NULL, 0, out, &len) == BASE64_OK);
        CHECK(len == 0);
        CHECK(base64_stream_decode(NULL, "Zm9v", 4, out, &len) == BASE64_ERR_NULL_ARG);
        CHECK(base64_stream_decode(&st, NULL, 4, out, &len) == BASE64_ERR_NULL_ARG);
        CHECK(base64_stream_decode(&st, "Zm9v", 4, NULL, &len) == BASE64_ERR_NULL_ARG);
        CHECK(base64_stream_decode(&st, "Zm9v", 4, out, NULL) == BASE64_ERR_NULL_ARG);
    }

    if (failures == 0) {
        printf("All stream tests passed.\n");
        return 0;
    }
    printf("%d stream test(s) failed.\n", failures);
    return 1;
}
