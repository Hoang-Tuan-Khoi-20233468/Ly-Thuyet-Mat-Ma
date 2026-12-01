/* des.c */
#include <stdio.h>
#include "des.h"
#include "tien_ich.h"

/* Các bảng theo FIPS 46-3 (Bảng 2.8, 2.9 của giáo trình), đánh số bit từ 1 */
static const uint8_t IP[64] = {
    58, 50, 42, 34, 26, 18, 10, 2,
    60, 52, 44, 36, 28, 20, 12, 4,
    62, 54, 46, 38, 30, 22, 14, 6,
    64, 56, 48, 40, 32, 24, 16, 8,
    57, 49, 41, 33, 25, 17, 9, 1,
    59, 51, 43, 35, 27, 19, 11, 3,
    61, 53, 45, 37, 29, 21, 13, 5,
    63, 55, 47, 39, 31, 23, 15, 7
};

static const uint8_t E[48] = {
    32, 1, 2, 3, 4, 5,
    4, 5, 6, 7, 8, 9,
    8, 9, 10, 11, 12, 13,
    12, 13, 14, 15, 16, 17,
    16, 17, 18, 19, 20, 21,
    20, 21, 22, 23, 24, 25,
    24, 25, 26, 27, 28, 29,
    28, 29, 30, 31, 32, 1
};

static const uint8_t P[32] = {
    16, 7, 20, 21, 29, 12, 28, 17,
    1, 15, 23, 26, 5, 18, 31, 10,
    2, 8, 24, 14, 32, 27, 3, 9,
    19, 13, 30, 6, 22, 11, 4, 25
};

static const uint8_t PC1[56] = {
    57, 49, 41, 33, 25, 17, 9,
    1, 58, 50, 42, 34, 26, 18,
    10, 2, 59, 51, 43, 35, 27,
    19, 11, 3, 60, 52, 44, 36,
    63, 55, 47, 39, 31, 23, 15,
    7, 62, 54, 46, 38, 30, 22,
    14, 6, 61, 53, 45, 37, 29,
    21, 13, 5, 28, 20, 12, 4
};

static const uint8_t PC2[48] = {
    14, 17, 11, 24, 1, 5,
    3, 28, 15, 6, 21, 10,
    23, 19, 12, 4, 26, 8,
    16, 7, 27, 20, 13, 2,
    41, 52, 31, 37, 47, 55,
    30, 40, 51, 45, 33, 48,
    44, 49, 39, 56, 34, 53,
    46, 42, 50, 36, 29, 32
};

static const uint8_t DICH[16] = {1, 1, 2, 2, 2, 2, 2, 2, 1, 2, 2, 2, 2, 2, 2, 1};

static const uint8_t SBOX[8][4][16] = {
    {{14, 4, 13, 1, 2, 15, 11, 8, 3, 10, 6, 12, 5, 9, 0, 7},
     {0, 15, 7, 4, 14, 2, 13, 1, 10, 6, 12, 11, 9, 5, 3, 8},
     {4, 1, 14, 8, 13, 6, 2, 11, 15, 12, 9, 7, 3, 10, 5, 0},
     {15, 12, 8, 2, 4, 9, 1, 7, 5, 11, 3, 14, 10, 0, 6, 13}},
    {{15, 1, 8, 14, 6, 11, 3, 4, 9, 7, 2, 13, 12, 0, 5, 10},
     {3, 13, 4, 7, 15, 2, 8, 14, 12, 0, 1, 10, 6, 9, 11, 5},
     {0, 14, 7, 11, 10, 4, 13, 1, 5, 8, 12, 6, 9, 3, 2, 15},
     {13, 8, 10, 1, 3, 15, 4, 2, 11, 6, 7, 12, 0, 5, 14, 9}},
    {{10, 0, 9, 14, 6, 3, 15, 5, 1, 13, 12, 7, 11, 4, 2, 8},
     {13, 7, 0, 9, 3, 4, 6, 10, 2, 8, 5, 14, 12, 11, 15, 1},
     {13, 6, 4, 9, 8, 15, 3, 0, 11, 1, 2, 12, 5, 10, 14, 7},
     {1, 10, 13, 0, 6, 9, 8, 7, 4, 15, 14, 3, 11, 5, 2, 12}},
    {{7, 13, 14, 3, 0, 6, 9, 10, 1, 2, 8, 5, 11, 12, 4, 15},
     {13, 8, 11, 5, 6, 15, 0, 3, 4, 7, 2, 12, 1, 10, 14, 9},
     {10, 6, 9, 0, 12, 11, 7, 13, 15, 1, 3, 14, 5, 2, 8, 4},
     {3, 15, 0, 6, 10, 1, 13, 8, 9, 4, 5, 11, 12, 7, 2, 14}},
    {{2, 12, 4, 1, 7, 10, 11, 6, 8, 5, 3, 15, 13, 0, 14, 9},
     {14, 11, 2, 12, 4, 7, 13, 1, 5, 0, 15, 10, 3, 9, 8, 6},
     {4, 2, 1, 11, 10, 13, 7, 8, 15, 9, 12, 5, 6, 3, 0, 14},
     {11, 8, 12, 7, 1, 14, 2, 13, 6, 15, 0, 9, 10, 4, 5, 3}},
    {{12, 1, 10, 15, 9, 2, 6, 8, 0, 13, 3, 4, 14, 7, 5, 11},
     {10, 15, 4, 2, 7, 12, 9, 5, 6, 1, 13, 14, 0, 11, 3, 8},
     {9, 14, 15, 5, 2, 8, 12, 3, 7, 0, 4, 10, 1, 13, 11, 6},
     {4, 3, 2, 12, 9, 5, 15, 10, 11, 14, 1, 7, 6, 0, 8, 13}},
    {{4, 11, 2, 14, 15, 0, 8, 13, 3, 12, 9, 7, 5, 10, 6, 1},
     {13, 0, 11, 7, 4, 9, 1, 10, 14, 3, 5, 12, 2, 15, 8, 6},
     {1, 4, 11, 13, 12, 3, 7, 14, 10, 15, 6, 8, 0, 5, 9, 2},
     {6, 11, 13, 8, 1, 4, 10, 7, 9, 5, 0, 15, 14, 2, 3, 12}},
    {{13, 2, 8, 4, 6, 15, 11, 1, 10, 9, 3, 14, 5, 0, 12, 7},
     {1, 15, 13, 8, 10, 3, 7, 4, 12, 5, 6, 11, 0, 14, 9, 2},
     {7, 11, 4, 1, 9, 12, 14, 2, 0, 6, 10, 13, 15, 3, 5, 8},
     {2, 1, 14, 7, 4, 10, 8, 13, 15, 12, 9, 0, 3, 5, 6, 11}}
};

static uint8_t IP_INV[64];
static int ip_inv_xong = 0;

static void lap_bang_nguoc(void)                    /* Thuật toán 2.38: IP_INV[IP[j]] = j */
{
    if (ip_inv_xong)
        return;
    for (int j = 0; j < 64; j++)
        IP_INV[IP[j] - 1] = (uint8_t)(j + 1);
    ip_inv_xong = 1;
}

/* Thuật toán 2.37: bit thứ j của kết quả là bit thứ T[j] của x (đếm từ trái, từ 1) */
static uint64_t hoan_vi_bit(uint64_t x, const uint8_t *T, int n_ra, int n_vao)
{
    uint64_t y = 0;
    for (int j = 0; j < n_ra; j++) {
        uint64_t b = (x >> (n_vao - T[j])) & 1;
        y = (y << 1) | b;
    }
    return y;
}

static uint32_t dich_vong_trai(uint32_t x, int s)   /* x có 28 bit */
{
    return ((x << s) | (x >> (28 - s))) & 0x0FFFFFFFu;
}

void des_lap_lich_khoa(DesNguCanh *nc, uint64_t khoa)
{
    uint64_t v = hoan_vi_bit(khoa, PC1, 56, 64);    /* 64 -> 56 bit */
    uint32_t C = (uint32_t)(v >> 28);
    uint32_t D = (uint32_t)(v & 0x0FFFFFFFu);

    if (in_ra) {
        printf("  [DES] Lap lich khoa: khoa = %016llX\n", (unsigned long long)khoa);
        printf("    C0 = %07X  D0 = %07X\n", C, D);
    }
    for (int i = 0; i < 16; i++) {
        C = dich_vong_trai(C, DICH[i]);
        D = dich_vong_trai(D, DICH[i]);
        nc->khoa_vong[i] = hoan_vi_bit(((uint64_t)C << 28) | D, PC2, 48, 56);
        if (in_ra)
            printf("    Vong %2d: C = %07X  D = %07X  K = %012llX\n",
                   i + 1, C, D, (unsigned long long)nc->khoa_vong[i]);
    }
}

static uint32_t ham_vong(uint64_t ki, uint32_t R)
{
    uint64_t u = hoan_vi_bit(R, E, 48, 32) ^ ki;    /* EP(R) xor k_i */
    uint32_t s = 0;

    for (int j = 0; j < 8; j++) {
        uint32_t nhom = (uint32_t)(u >> (42 - 6 * j)) & 0x3F;   /* nhóm 6 bit thứ j */
        uint32_t hang = ((nhom >> 4) & 2) | (nhom & 1);         /* bit đầu và bit cuối */
        uint32_t cot = (nhom >> 1) & 0xF;                       /* 4 bit giữa */
        s = (s << 4) | SBOX[j][hang][cot];
    }
    uint32_t f = (uint32_t)hoan_vi_bit(s, P, 32, 32);
    if (in_ra)
        printf("      E(R)^K = %012llX  S = %08X  f = %08X\n", (unsigned long long)u, s, f);
    return f;
}

static uint64_t des_khoi(uint64_t x, const uint64_t *khoa)
{
    lap_bang_nguoc();
    x = hoan_vi_bit(x, IP, 64, 64);
    uint32_t L = (uint32_t)(x >> 32);
    uint32_t R = (uint32_t)(x & 0xFFFFFFFFu);

    if (in_ra)
        printf("    Sau IP = %016llX  L0 = %08X  R0 = %08X\n", (unsigned long long)x, L, R);
    for (int i = 0; i < 16; i++) {
        uint32_t moi = L ^ ham_vong(khoa[i], R);    /* R_i = L_(i-1) xor f(k_i, R_(i-1)) */
        L = R;                                      /* L_i = R_(i-1) */
        R = moi;
        if (in_ra)
            printf("    Vong %2d: L = %08X  R = %08X\n", i + 1, L, R);
    }
    uint64_t truoc = ((uint64_t)R << 32) | L;       /* đổi chỗ: R16 || L16 */
    if (in_ra)
        printf("    R16||L16 (truoc IP^-1) = %016llX\n", (unsigned long long)truoc);
    return hoan_vi_bit(truoc, IP_INV, 64, 64);
}

static uint64_t byte_sang_u64(const uint8_t *b)     /* 8 byte big-endian -> số 64 bit */
{
    uint64_t x = 0;
    for (int i = 0; i < 8; i++)
        x = (x << 8) | b[i];
    return x;
}

static void u64_sang_byte(uint64_t x, uint8_t *b)
{
    for (int i = 0; i < 8; i++)
        b[i] = (uint8_t)(x >> (56 - 8 * i));
}

void des_ma_khoi(const void *nc, const uint8_t *vao, uint8_t *ra)
{
    const DesNguCanh *k = (const DesNguCanh *)nc;

    if (in_ra) {
        printf("  [DES] Ma hoa khoi: vao = ");
        in_hex(vao, 8);
        printf("\n");
    }
    u64_sang_byte(des_khoi(byte_sang_u64(vao), k->khoa_vong), ra);
    if (in_ra) {
        printf("  [DES] ra = ");
        in_hex(ra, 8);
        printf("\n");
    }
}

void des_giai_ma_khoi(const void *nc, const uint8_t *vao, uint8_t *ra)
{
    const DesNguCanh *k = (const DesNguCanh *)nc;
    uint64_t dao[16];

    for (int i = 0; i < 16; i++)
        dao[i] = k->khoa_vong[15 - i];              /* giải mã = đảo thứ tự khóa vòng */
    if (in_ra) {
        printf("  [DES] Giai ma khoi: vao = ");
        in_hex(vao, 8);
        printf("\n");
    }
    u64_sang_byte(des_khoi(byte_sang_u64(vao), dao), ra);
    if (in_ra) {
        printf("  [DES] ra = ");
        in_hex(ra, 8);
        printf("\n");
    }
}