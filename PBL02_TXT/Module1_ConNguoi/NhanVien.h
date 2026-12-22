#ifndef NHANVIEN_H
#define NHANVIEN_H
#include "Nguoi.h"

using namespace std;
class NhanVien : public Nguoi {
    string chucVu;
    double luongCoBan = 0, phuCap = 0;
    int soNgayCong = 26, soNgayNghi = 0;

   public:
    NhanVien() = default;
    NhanVien(string maNhanVien, string hoTen, string dienThoai, string gioiTinh,
             string chucVu, double luong, double phuCap = 0,
             int ngayCong = 26, int ngayNghi = 0);
    const string& getChucVu() const;
    double getLuongCoBan() const;
    double getPhuCap() const;
    int getSoNgayCong() const;
    int getSoNgayNghi() const;
    double tinhLuong() const;
    vector<string> cacCot() const override;
};
#endif
