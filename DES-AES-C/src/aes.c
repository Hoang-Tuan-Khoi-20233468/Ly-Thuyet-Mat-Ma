/* aes.c */
#include <stdio.h>
#include "aes.h"
#include "tien_ich.h"

static uint8_t SBOX[256], SBOX_NGUOC[256];
static int sbox_xong = 0;
static const uint8_t RCON[10] = {0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80, 0x1B, 0x36};

/* ---------- Số học trong GF(2^8), m(X) = X^8 + X^4 + X^3 + X + 1 ---------- */

static uint8_t nhan_02(uint8_t a)                   /* nhân với X: dịch trái, tràn thì xor 0x1B */
{
    return (uint8_t)((a << 1) ^ ((a & 0x80) ? 0x1B : 0));
}

static uint8_t nhan(uint8_t a, uint8_t b)
{
    uint8_t kq = 0;
    while (b) {
        if (b & 1)
            kq ^= a;
        a = nhan_02(a);
        b >>= 1;
    }
    return kq;
}

static uint8_t nghich_dao(uint8_t x)                /* x^-1 = x^254, quy ước 0^-1 = 0 */
{
    uint8_t kq = 1;
    if (x == 0)
        return 0;
    for (int i = 0; i < 254; i++)
        kq = nhan(kq, x);
    return kq;
}

static uint8_t hop_the(uint8_t x)                   /* S(x) = A u xor c, u = x^-1 (công thức 2.45) */
{
    uint8_t u = nghich_dao(x), y = 0;

    for (int i = 0; i < 8; i++) {
        int bit = ((u >> i) ^ (u >> ((i + 4) % 8)) ^ (u >> ((i + 5) % 8))
                   ^ (u >> ((i + 6) % 8)) ^ (u >> ((i + 7) % 8)) ^ (0x63 >> i)) & 1;
        y |= (uint8_t)(bit << i);
    }
    return y;
}

static void chuan_bi_sbox(void)
{
    if (sbox_xong)
        return;
    for (int x = 0; x < 256; x++) {
        SBOX[x] = hop_the((uint8_t)x);
        SBOX_NGUOC[SBOX[x]] = (uint8_t)x;
    }
    sbox_xong = 1;
}

/* ---------- Các phép biến đổi trên trạng thái: st[r + 4c] = hàng r, cột c ---------- */

static void in_trang_thai(const char *ten, const uint8_t *st)
{
    printf("      %-13s: ", ten);
    in_hex(st, 16);
    printf("\n");
}

static void add_round_key(uint8_t *st, const uint8_t *k)
{
    for (int i = 0; i < 16; i++)
        st[i] ^= k[i];
}

static void sub_bytes(uint8_t *st)
{
    for (int i = 0; i < 16; i++)
        st[i] = SBOX[st[i]];
}

static void inv_sub_bytes(uint8_t *st)
{
    for (int i = 0; i < 16; i++)
        st[i] = SBOX_NGUOC[st[i]];
}

static void shift_rows(uint8_t *st)                 /* hàng r dịch trái r vị trí */
{
    uint8_t t[16];
    for (int c = 0; c < 4; c++)
        for (int r = 0; r < 4; r++)
            t[r + 4 * c] = st[r + 4 * ((c + r) % 4)];
    for (int i = 0; i < 16; i++)
        st[i] = t[i];
}

static void inv_shift_rows(uint8_t *st)             /* hàng r dịch phải r vị trí */
{
    uint8_t t[16];
    for (int c = 0; c < 4; c++)
        for (int r = 0; r < 4; r++)
            t[r + 4 * c] = st[r + 4 * ((c + 4 - r) % 4)];
    for (int i = 0; i < 16; i++)
        st[i] = t[i];
}

static void mix_columns(uint8_t *st)
{
    for (int c = 0; c < 4; c++) {
        uint8_t *a = st + 4 * c;
        uint8_t a0 = a[0], a1 = a[1], a2 = a[2], a3 = a[3];
        a[0] = (uint8_t)(nhan(2, a0) ^ nhan(3, a1) ^ a2 ^ a3);
        a[1] = (uint8_t)(a0 ^ nhan(2, a1) ^ nhan(3, a2) ^ a3);
        a[2] = (uint8_t)(a0 ^ a1 ^ nhan(2, a2) ^ nhan(3, a3));
        a[3] = (uint8_t)(nhan(3, a0) ^ a1 ^ a2 ^ nhan(2, a3));
    }
}

static void inv_mix_columns(uint8_t *st)            /* ma trận 0e 0b 0d 09 (công thức 2.49) */
{
    for (int c = 0; c < 4; c++) {
        uint8_t *a = st + 4 * c;
        uint8_t a0 = a[0], a1 = a[1], a2 = a[2], a3 = a[3];
        a[0] = (uint8_t)(nhan(14, a0) ^ nhan(11, a1) ^ nhan(13, a2) ^ nhan(9, a3));
        a[1] = (uint8_t)(nhan(9, a0) ^ nhan(14, a1) ^ nhan(11, a2) ^ nhan(13, a3));
        a[2] = (uint8_t)(nhan(13, a0) ^ nhan(9, a1) ^ nhan(14, a2) ^ nhan(11, a3));
        a[3] = (uint8_t)(nhan(11, a0) ^ nhan(13, a1) ^ nhan(9, a2) ^ nhan(14, a3));
    }
}

/* ---------- Mở rộng khóa: công thức (2.51) đến (2.53), Nk = 4 ---------- */

void aes_mo_rong_khoa(AesNguCanh *nc, const uint8_t *khoa)
{
    uint8_t w[176];                                 /* 44 từ, mỗi từ 4 byte */

    chuan_bi_sbox();
    for (int i = 0; i < 16; i++)
        w[i] = khoa[i];
    for (int i = 4; i < 44; i++) {
        uint8_t t[4];
        for (int j = 0; j < 4; j++)
            t[j] = w[4 * (i - 1) + j];
        if (i % 4 == 0) {                           /* RotWord, SubWord, xor Rcon[i/4] */
            uint8_t dau = t[0];
            t[0] = (uint8_t)(SBOX[t[1]] ^ RCON[i / 4 - 1]);
            t[1] = SBOX[t[2]];
            t[2] = SBOX[t[3]];
            t[3] = SBOX[dau];
        }
        for (int j = 0; j < 4; j++)
            w[4 * i + j] = (uint8_t)(w[4 * (i - 4) + j] ^ t[j]);
    }
    for (int r = 0; r < 11; r++)
        for (int j = 0; j < 16; j++)
            nc->khoa_vong[r][j] = w[16 * r + j];
    if (in_ra) {
        printf("  [AES] Mo rong khoa: khoa = ");
        in_hex(khoa, 16);
        printf("\n");
        for (int r = 0; r < 11; r++) {
            printf("    k%-2d = ", r);
            in_hex(nc->khoa_vong[r], 16);
            printf("\n");
        }
    }
}

/* ---------- Mã hóa và giải mã một khối (Thuật toán 2.41) ---------- */

void aes_ma_khoi(const void *nc, const uint8_t *vao, uint8_t *ra)
{
    const AesNguCanh *k = (const AesNguCanh *)nc;
    uint8_t st[16];

    chuan_bi_sbox();
    for (int i = 0; i < 16; i++)
        st[i] = vao[i];
    if (in_ra) {
        printf("  [AES] Ma hoa khoi: vao = ");
        in_hex(vao, 16);
        printf("\n");
    }
    add_round_key(st, k->khoa_vong[0]);
    if (in_ra)
        in_trang_thai("p ^ k0", st);
    for (int v = 1; v <= 10; v++) {
        if (in_ra)
            printf("    Vong %d\n", v);
        sub_bytes(st);
        if (in_ra)
            in_trang_thai("Sau SubBytes", st);
        shift_rows(st);
        if (in_ra)
            in_trang_thai("Sau ShiftRows", st);
        if (v < 10) {                               /* vòng cuối bỏ MixColumns */
            mix_columns(st);
            if (in_ra)
                in_trang_thai("Sau MixColumns", st);
        }
        if (in_ra)
            in_trang_thai("Khoa vong", k->khoa_vong[v]);
        add_round_key(st, k->khoa_vong[v]);
        if (in_ra)
            in_trang_thai("Het vong", st);
    }
    for (int i = 0; i < 16; i++)
        ra[i] = st[i];
    if (in_ra) {
        printf("  [AES] ra = ");
        in_hex(ra, 16);
        printf("\n");
    }
}

void aes_giai_ma_khoi(const void *nc, const uint8_t *vao, uint8_t *ra)
{
    const AesNguCanh *k = (const AesNguCanh *)nc;
    uint8_t st[16];

    chuan_bi_sbox();
    for (int i = 0; i < 16; i++)
        st[i] = vao[i];
    if (in_ra) {
        printf("  [AES] Giai ma khoi: vao = ");
        in_hex(vao, 16);
        printf("\n");
    }
    add_round_key(st, k->khoa_vong[10]);
    if (in_ra)
        in_trang_thai("c ^ k10", st);
    for (int v = 9; v >= 0; v--) {
        if (in_ra)
            printf("    Vong %d (nguoc)\n", 10 - v);
        inv_shift_rows(st);
        if (in_ra)
            in_trang_thai("InvShiftRows", st);
        inv_sub_bytes(st);
        if (in_ra)
            in_trang_thai("InvSubBytes", st);
        add_round_key(st, k->khoa_vong[v]);
        if (in_ra)
            in_trang_thai("Sau AddKey", st);
        if (v > 0) {                                /* vòng cuối (về k0) không có InvMixColumns */
            inv_mix_columns(st);
            if (in_ra)
                in_trang_thai("InvMixColumns", st);
        }
    }
    for (int i = 0; i < 16; i++)
        ra[i] = st[i];
    if (in_ra) {
        printf("  [AES] ra = ");
        in_hex(ra, 16);
        printf("\n");
    }
}