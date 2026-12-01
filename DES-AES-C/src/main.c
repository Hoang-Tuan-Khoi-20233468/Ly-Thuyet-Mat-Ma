#include <stdio.h>
#include "tien_ich.h"
#include "des.h"
#include "aes.h"
#include "che_do.h"

#define MAX_VB 4096

static int kiem_tra(const char *ten, const uint8_t *tinh_duoc, const uint8_t *mong_doi, size_t n)
{
    int khop = (so_sanh(tinh_duoc, mong_doi, n) == 0);
    printf("  %-46s -> %s\n", ten, khop ? "KHOP" : "KHONG KHOP");
    return khop ? 0 : 1;
}

/* ---------- Phần 1: kiểm định từng khối, in từng trạng thái ---------- */

static int kiem_dinh_khoi(void)
{
    int loi = 0;
    uint8_t ro[16], mong[16], ma[16], lai[16], khoa[16];
    DesNguCanh nd;
    AesNguCanh na;

    printf("===== 1. KIEM DINH TUNG KHOI =====\n");
    in_ra = 1;

    printf("\n--- DES: khoa 133457799BBCDFF1, ban ro 0123456789ABCDEF (sach, Vi du 2.35) ---\n");
    hex_sang_byte("0123456789ABCDEF", ro);
    hex_sang_byte("85E813540F0AB405", mong);
    des_lap_lich_khoa(&nd, 0x133457799BBCDFF1ULL);
    des_ma_khoi(&nd, ro, ma);
    loi += kiem_tra("DES ma hoa = 85E813540F0AB405", ma, mong, 8);
    des_giai_ma_khoi(&nd, ma, lai);
    loi += kiem_tra("DES giai ma = 0123456789ABCDEF", lai, ro, 8);

    printf("\n--- AES-128: FIPS-197 C.1 (sach, Vi du 2.45) ---\n");
    hex_sang_byte("000102030405060708090a0b0c0d0e0f", khoa);
    hex_sang_byte("00112233445566778899aabbccddeeff", ro);
    hex_sang_byte("69c4e0d86a7b0430d8cdb78070b4c55a", mong);
    aes_mo_rong_khoa(&na, khoa);
    aes_ma_khoi(&na, ro, ma);
    loi += kiem_tra("AES ma hoa = 69c4e0d86a7b0430d8cdb78070b4c55a", ma, mong, 16);
    aes_giai_ma_khoi(&na, ma, lai);
    loi += kiem_tra("AES giai ma = 00112233445566778899aabbccddeeff", lai, ro, 16);

    printf("\n--- AES-128: vi du tren bang 1, khoa 0, p = 0x...0011 (vong 1 phai ra e0e138d9 01000000 01000000 01000000) ---\n");
    hex_sang_byte("00000000000000000000000000000000", khoa);
    hex_sang_byte("00000000000000000000000000000011", ro);
    aes_mo_rong_khoa(&na, khoa);
    aes_ma_khoi(&na, ro, ma);

    printf("\n--- AES-128: vi du tren bang 2, khoa 0, p = 0x...1111 (vong 1 phai ra e0e138d9 e038d9e1 01000000 01000000) ---\n");
    hex_sang_byte("00000000000000000000000000001111", ro);
    aes_ma_khoi(&na, ro, ma);

    in_ra = 0;
    printf("\n--- Kiem dinh them (khong in tung buoc) ---\n");
    hex_sang_byte("2b7e151628aed2a6abf7158809cf4f3c", khoa);
    hex_sang_byte("3243f6a8885a308d313198a2e0370734", ro);
    hex_sang_byte("3925841d02dc09fbdc118597196a0b32", mong);
    aes_mo_rong_khoa(&na, khoa);
    aes_ma_khoi(&na, ro, ma);
    loi += kiem_tra("AES FIPS-197 Phu luc B ma hoa", ma, mong, 16);
    aes_giai_ma_khoi(&na, ma, lai);
    loi += kiem_tra("AES FIPS-197 Phu luc B giai ma", lai, ro, 16);
    return loi;
}

/* ---------- Phần 2: kiểm định hai chế độ bằng vector chuẩn ---------- */

static int kiem_dinh_che_do(void)
{
    int loi = 0;
    uint8_t khoa[16], iv[16], ro[64], mong[64], ma[96];
    AesNguCanh na;
    DesNguCanh nd;
    MaKhoi am, dm;

    printf("\n===== 2. KIEM DINH CHE DO CBC, CTR BANG VECTOR CHUAN =====\n");
    in_ra = 0;
    hex_sang_byte("2b7e151628aed2a6abf7158809cf4f3c", khoa);
    aes_mo_rong_khoa(&na, khoa);
    am.kich_thuoc_khoi = 16; am.ma_khoi = aes_ma_khoi; am.giai_ma_khoi = aes_giai_ma_khoi; am.ngu_canh = &na;
    hex_sang_byte("6bc1bee22e409f96e93d7e117393172aae2d8a571e03ac9c9eb76fac45af8e51"
                  "30c81c46a35ce411e5fbc1191a0a52eff69f2445df4f9b17ad2b417be66c3710", ro);

    hex_sang_byte("000102030405060708090a0b0c0d0e0f", iv);
    hex_sang_byte("7649abac8119b246cee98e9b12e9197d5086cb9b507219ee95db113a917678b2"
                  "73bed6b8e3c1743b7116e69e222295163ff1caa1681fac09120eca307586e1a7", mong);
    cbc_ma_hoa(&am, iv, ro, 64, ma);
    loi += kiem_tra("AES-CBC, NIST SP 800-38A F.2.1 (64 byte dau)", ma, mong, 64);

    hex_sang_byte("f0f1f2f3f4f5f6f7f8f9fafbfcfdfeff", iv);
    hex_sang_byte("874d6191b620e3261bef6864990db6ce9806f66b7970fdff8617187bb9fffdff"
                  "5ae4df3edbd5d35e5b4f09020db03eab1e031dda2fbe03d1792170a0f3009cee", mong);
    ctr_ma_hoa(&am, iv, ro, 64, ma);
    loi += kiem_tra("AES-CTR, NIST SP 800-38A F.5.1", ma, mong, 64);

    des_lap_lich_khoa(&nd, 0x0123456789ABCDEFULL);
    dm.kich_thuoc_khoi = 8; dm.ma_khoi = des_ma_khoi; dm.giai_ma_khoi = des_giai_ma_khoi; dm.ngu_canh = &nd;
    hex_sang_byte("4e6f77206973207468652074696d6520666f7220616c6c20", ro);     /* "Now is the time for all " */
    hex_sang_byte("1234567890abcdef", iv);
    hex_sang_byte("e5c7cdde872bf27c43e934008c389c0f683788499a7c05f6", mong);
    cbc_ma_hoa(&dm, iv, ro, 24, ma);
    loi += kiem_tra("DES-CBC, FIPS 81 (24 byte dau)", ma, mong, 24);
    return loi;
}

/* ---------- Phần 3: chuỗi text bất kỳ, hai chế độ, hai mã khối ---------- */

static int chay_che_do(const char *ten, const MaKhoi *m, const uint8_t *iv, const uint8_t *bo_dem,
                       const uint8_t *vb, size_t n)
{
    uint8_t ma[MAX_VB + 16], lai[MAX_VB + 16];
    size_t bs = (size_t)m->kich_thuoc_khoi;
    size_t nm;
    long nl;
    int loi_cbc, loi_ctr;

    printf("\n######## %s - CHE DO CBC ########\n", ten);
    printf("IV = ");
    in_hex(iv, bs);
    printf("\n--- Ma hoa ---");
    nm = cbc_ma_hoa(m, iv, vb, n, ma);
    printf("\nBan ma CBC (%zu byte) = ", nm);
    in_hex(ma, nm);
    printf("\n--- Giai ma ---");
    nl = cbc_giai_ma(m, iv, ma, nm, lai);
    if (nl >= 0)
        lai[nl] = '\0';
    printf("\nBan ro sau giai ma = \"%s\"\n", nl >= 0 ? (const char *)lai : "(loi dem)");
    loi_cbc = (nl == (long)n && so_sanh(lai, vb, n) == 0) ? 0 : 1;
    printf("  %-46s -> %s\n", "CBC: giai ma ra dung chuoi ban dau", loi_cbc ? "KHONG KHOP" : "KHOP");

    printf("\n######## %s - CHE DO CTR ########\n", ten);
    printf("Bo dem khoi dau = ");
    in_hex(bo_dem, bs);
    printf("\n--- Ma hoa ---");
    ctr_ma_hoa(m, bo_dem, vb, n, ma);
    printf("\nBan ma CTR (%zu byte) = ", n);
    in_hex(ma, n);
    printf("\n--- Giai ma ---");
    ctr_giai_ma(m, bo_dem, ma, n, lai);
    lai[n] = '\0';
    printf("\nBan ro sau giai ma = \"%s\"\n", (const char *)lai);
    loi_ctr = (so_sanh(lai, vb, n) == 0) ? 0 : 1;
    printf("  %-46s -> %s\n", "CTR: giai ma ra dung chuoi ban dau", loi_ctr ? "KHONG KHOP" : "KHOP");
    return loi_cbc + loi_ctr;
}

static int demo_van_ban(const char *van_ban)
{
    uint8_t vb[MAX_VB], khoa[16], iv[16], bd[16];
    size_t n = do_dai_chuoi(van_ban);
    DesNguCanh nd;
    AesNguCanh na;
    MaKhoi dm, am;
    int loi = 0;

    printf("\n===== 3. MA HOA CHUOI TEXT BAT KY =====\n");
    if (n > MAX_VB - 16) {
        printf("Chuoi qua dai (toi da %d byte)\n", MAX_VB - 16);
        return 1;
    }
    for (size_t i = 0; i < n; i++)
        vb[i] = (uint8_t)van_ban[i];
    printf("Chuoi = \"%s\" (%zu byte)\nHex   = ", van_ban, n);
    in_hex(vb, n);
    printf("\n");
    in_ra = 1;

    printf("\n>>>>>>>>>> DES (khoa 133457799BBCDFF1) <<<<<<<<<<\n");
    des_lap_lich_khoa(&nd, 0x133457799BBCDFF1ULL);
    dm.kich_thuoc_khoi = 8;
    dm.ma_khoi = des_ma_khoi;
    dm.giai_ma_khoi = des_giai_ma_khoi;
    dm.ngu_canh = &nd;
    hex_sang_byte("1234567890abcdef", iv);
    hex_sang_byte("f0f1f2f3f4f5f6f7", bd);
    loi += chay_che_do("DES", &dm, iv, bd, vb, n);

    printf("\n>>>>>>>>>> AES-128 (khoa 2b7e151628aed2a6abf7158809cf4f3c) <<<<<<<<<<\n");
    hex_sang_byte("2b7e151628aed2a6abf7158809cf4f3c", khoa);
    aes_mo_rong_khoa(&na, khoa);
    am.kich_thuoc_khoi = 16;
    am.ma_khoi = aes_ma_khoi;
    am.giai_ma_khoi = aes_giai_ma_khoi;
    am.ngu_canh = &na;
    hex_sang_byte("000102030405060708090a0b0c0d0e0f", iv);
    hex_sang_byte("f0f1f2f3f4f5f6f7f8f9fafbfcfdfeff", bd);
    loi += chay_che_do("AES-128", &am, iv, bd, vb, n);
    in_ra = 0;
    return loi;
}

int main(int argc, char **argv)
{
    const char *van_ban = (argc > 1) ? argv[1] : "Mat ma DES va AES 2026";
    int loi = 0;

    loi += kiem_dinh_khoi();
    loi += kiem_dinh_che_do();
    loi += demo_van_ban(van_ban);
    printf("\n===== TONG KET: %d loi =====\n", loi);
    return loi != 0;
}