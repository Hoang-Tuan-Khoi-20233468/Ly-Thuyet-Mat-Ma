/* che_do.c */
#include <stdio.h>
#include "che_do.h"
#include "tien_ich.h"

static void sao_chep(uint8_t *dich, const uint8_t *nguon, size_t n)
{
    for (size_t i = 0; i < n; i++)
        dich[i] = nguon[i];
}

static void xor_vao(uint8_t *a, const uint8_t *b, size_t n)
{
    for (size_t i = 0; i < n; i++)
        a[i] ^= b[i];
}

static void in_nhan(const char *nhan, const uint8_t *p, size_t n)
{
    printf("%s", nhan);
    in_hex(p, n);
    printf("\n");
}

/* ---------- CBC ---------- */

size_t cbc_ma_hoa(const MaKhoi *m, const uint8_t *iv, const uint8_t *vao, size_t n, uint8_t *ra)
{
    size_t bs = (size_t)m->kich_thuoc_khoi;
    size_t so_dem = bs - n % bs;                    /* luôn từ 1 đến bs byte */
    size_t tong = n + so_dem;
    uint8_t khoi[KHOI_TOI_DA], truoc[KHOI_TOI_DA];

    sao_chep(truoc, iv, bs);                        /* C_0 = IV */
    for (size_t i = 0; i < tong; i += bs) {
        for (size_t j = 0; j < bs; j++)             /* P_i, khối cuối được đệm PKCS#7 */
            khoi[j] = (i + j < n) ? vao[i + j] : (uint8_t)so_dem;
        if (in_ra) {
            printf("\n[CBC ma hoa] Khoi %zu\n", i / bs + 1);
            in_nhan("  P_i           = ", khoi, bs);
            in_nhan("  C_(i-1)       = ", truoc, bs);
        }
        xor_vao(khoi, truoc, bs);                   /* P_i xor C_(i-1) */
        if (in_ra)
            in_nhan("  P_i ^ C_(i-1) = ", khoi, bs);
        m->ma_khoi(m->ngu_canh, khoi, ra + i);      /* C_i = E(P_i xor C_(i-1)) */
        if (in_ra)
            in_nhan("  C_i           = ", ra + i, bs);
        sao_chep(truoc, ra + i, bs);
    }
    return tong;
}

long cbc_giai_ma(const MaKhoi *m, const uint8_t *iv, const uint8_t *vao, size_t n, uint8_t *ra)
{
    size_t bs = (size_t)m->kich_thuoc_khoi;
    uint8_t truoc[KHOI_TOI_DA];

    if (n == 0 || n % bs != 0)
        return -1;
    sao_chep(truoc, iv, bs);
    for (size_t i = 0; i < n; i += bs) {
        if (in_ra) {
            printf("\n[CBC giai ma] Khoi %zu\n", i / bs + 1);
            in_nhan("  C_i           = ", vao + i, bs);
            in_nhan("  C_(i-1)       = ", truoc, bs);
        }
        m->giai_ma_khoi(m->ngu_canh, vao + i, ra + i);   /* D(C_i) */
        if (in_ra)
            in_nhan("  D(C_i)        = ", ra + i, bs);
        xor_vao(ra + i, truoc, bs);                      /* P_i = D(C_i) xor C_(i-1) */
        if (in_ra)
            in_nhan("  P_i           = ", ra + i, bs);
        sao_chep(truoc, vao + i, bs);
    }
    size_t so_dem = ra[n - 1];                           /* gỡ đệm PKCS#7 */
    if (so_dem < 1 || so_dem > bs)
        return -1;
    for (size_t j = 0; j < so_dem; j++)
        if (ra[n - 1 - j] != so_dem)
            return -1;
    return (long)(n - so_dem);
}

/* ---------- CTR ---------- */

static void tang_bo_dem(uint8_t *bo_dem, size_t bs)      /* +1 trên cả khối, byte đầu là byte cao */
{
    for (size_t i = bs; i > 0; i--) {
        bo_dem[i - 1]++;
        if (bo_dem[i - 1] != 0)
            break;
    }
}

static void ctr_xor(const MaKhoi *m, const uint8_t *bo_dem0, const uint8_t *vao, size_t n,
                    uint8_t *ra, const char *ten)
{
    size_t bs = (size_t)m->kich_thuoc_khoi;
    uint8_t bo_dem[KHOI_TOI_DA], dong_khoa[KHOI_TOI_DA];

    sao_chep(bo_dem, bo_dem0, bs);
    for (size_t i = 0; i < n; i += bs) {
        if (in_ra) {
            printf("\n[CTR %s] Khoi %zu\n", ten, i / bs + 1);
            in_nhan("  bo dem        = ", bo_dem, bs);
        }
        m->ma_khoi(m->ngu_canh, bo_dem, dong_khoa);      /* luồng khóa = E(bộ đếm): chỉ dùng chiều MÃ HÓA */
        size_t con_lai = (n - i < bs) ? n - i : bs;      /* khối cuối có thể ngắn hơn */
        for (size_t j = 0; j < con_lai; j++)
            ra[i + j] = vao[i + j] ^ dong_khoa[j];
        if (in_ra) {
            in_nhan("  luong khoa    = ", dong_khoa, bs);
            in_nhan("  vao           = ", vao + i, con_lai);
            in_nhan("  ra            = ", ra + i, con_lai);
        }
        tang_bo_dem(bo_dem, bs);
    }
}

void ctr_ma_hoa(const MaKhoi *m, const uint8_t *bo_dem0, const uint8_t *vao, size_t n, uint8_t *ra)
{
    ctr_xor(m, bo_dem0, vao, n, ra, "ma hoa");
}

void ctr_giai_ma(const MaKhoi *m, const uint8_t *bo_dem0, const uint8_t *vao, size_t n, uint8_t *ra)
{
    ctr_xor(m, bo_dem0, vao, n, ra, "giai ma");          /* P = C xor luồng khóa: cùng phép với mã hóa */
}