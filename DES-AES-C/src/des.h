/* des.h */
#ifndef DES_H
#define DES_H

#include <stdint.h>

typedef struct {
    uint64_t khoa_vong[16];                         /* 16 khóa vòng, mỗi khóa 48 bit */
} DesNguCanh;

void des_lap_lich_khoa(DesNguCanh *nc, uint64_t khoa);
void des_ma_khoi(const void *nc, const uint8_t *vao, uint8_t *ra);       /* khối 8 byte */
void des_giai_ma_khoi(const void *nc, const uint8_t *vao, uint8_t *ra);

#endif