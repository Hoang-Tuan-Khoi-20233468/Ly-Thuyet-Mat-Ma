/* tien_ich.h */
#ifndef TIEN_ICH_H
#define TIEN_ICH_H

#include <stddef.h>
#include <stdint.h>

extern int in_ra;                                   /* 1: in từng trạng thái bên trong thuật toán */

void in_hex(const uint8_t *p, size_t n);
size_t do_dai_chuoi(const char *s);
int so_sanh(const uint8_t *a, const uint8_t *b, size_t n);   /* 0 nếu hai mảng bằng nhau */
void hex_sang_byte(const char *hex, uint8_t *ra);            /* "0a1b" -> {0x0a, 0x1b} */

#endif