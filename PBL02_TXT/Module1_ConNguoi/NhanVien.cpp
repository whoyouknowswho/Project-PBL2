#include "NhanVien.h"
#include "../Module5_LuuTru/LuuTruTxt.h"
#include <cmath>

NhanVien::NhanVien(string maNV, string hoTen, string dienThoai, string gioiTinhMoi,
                   string chucVuMoi, double luong, double tienPhuCap, int ngayCong, int ngayNghi)
    : Nguoi(maNV, hoTen, dienThoai, gioiTinhMoi),
      chucVu(chucVuMoi), luongCoBan(luong), phuCap(tienPhuCap),
      soNgayCong(ngayCong), soNgayNghi(ngayNghi) {}

const string& NhanVien::getChucVu() const { return chucVu; }
double NhanVien::getLuongCoBan() const { return luongCoBan; }
double NhanVien::getPhuCap() const { return phuCap; }
int NhanVien::getSoNgayCong() const { return soNgayCong; }
int NhanVien::getSoNgayNghi() const { return soNgayNghi; }
double NhanVien::tinhLuong() const {
    if (soNgayCong <= 0) return 0;
    return round(luongCoBan * soNgayCong / 26.0) + phuCap;
}

vector<string> NhanVien::cacCot() const {
    return {ma, ten, soDienThoai, gioiTinh, chucVu, LuuTru::dinhDangSo(luongCoBan),
            LuuTru::dinhDangSo(phuCap), to_string(soNgayCong), to_string(soNgayNghi)};
}
