/* che_do.h */
#ifndef CHE_DO_H
#define CHE_DO_H

#include <stddef.h>
#include <stdint.h>

#define KHOI_TOI_DA 16

/* Giao diện chung cho một mã khối (DES: 8 byte, AES: 16 byte) */
typedef struct {
    int kich_thuoc_khoi;
    void (*ma_khoi)(const void *ngu_canh, const uint8_t *vao, uint8_t *ra);
    void (*giai_ma_khoi)(const void *ngu_canh, const uint8_t *vao, uint8_t *ra);
    const void *ngu_canh;                           /* khóa đã mở rộng */
} MaKhoi;

/* CBC: có đệm PKCS#7. Giải mã trả về độ dài bản rõ, hoặc -1 nếu đệm sai */
size_t cbc_ma_hoa(const MaKhoi *m, const uint8_t *iv, const uint8_t *vao, size_t n, uint8_t *ra);
long cbc_giai_ma(const MaKhoi *m, const uint8_t *iv, const uint8_t *vao, size_t n, uint8_t *ra);

/* CTR: không đệm, bản mã dài bằng bản rõ */
void ctr_ma_hoa(const MaKhoi *m, const uint8_t *bo_dem0, const uint8_t *vao, size_t n, uint8_t *ra);
void ctr_giai_ma(const MaKhoi *m, const uint8_t *bo_dem0, const uint8_t *vao, size_t n, uint8_t *ra);

#endif