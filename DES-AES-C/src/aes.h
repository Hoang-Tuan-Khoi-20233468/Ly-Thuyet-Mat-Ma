/* aes.h */
#ifndef AES_H
#define AES_H

#include <stdint.h>

typedef struct {
    uint8_t khoa_vong[11][16];                      /* k0 ... k10, mỗi khóa 16 byte xếp theo cột */
} AesNguCanh;

void aes_mo_rong_khoa(AesNguCanh *nc, const uint8_t *khoa);              /* khóa 16 byte */
void aes_ma_khoi(const void *nc, const uint8_t *vao, uint8_t *ra);       /* khối 16 byte */
void aes_giai_ma_khoi(const void *nc, const uint8_t *vao, uint8_t *ra);

#endif