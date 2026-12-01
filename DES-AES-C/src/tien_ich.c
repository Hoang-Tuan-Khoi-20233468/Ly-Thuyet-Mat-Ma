/* tien_ich.c */
#include <stdio.h>
#include "tien_ich.h"

int in_ra = 0;

void in_hex(const uint8_t *p, size_t n)
{
    for (size_t i = 0; i < n; i++)
        printf("%02x", p[i]);
}

size_t do_dai_chuoi(const char *s)
{
    size_t n = 0;
    while (s[n] != '\0')
        n++;
    return n;
}

int so_sanh(const uint8_t *a, const uint8_t *b, size_t n)
{
    for (size_t i = 0; i < n; i++)
        if (a[i] != b[i])
            return 1;
    return 0;
}

static int gia_tri_hex(char c)
{
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
    return c - 'A' + 10;
}

void hex_sang_byte(const char *hex, uint8_t *ra)
{
    for (size_t i = 0; hex[2 * i] != '\0'; i++)
        ra[i] = (uint8_t)(gia_tri_hex(hex[2 * i]) * 16 + gia_tri_hex(hex[2 * i + 1]));
}