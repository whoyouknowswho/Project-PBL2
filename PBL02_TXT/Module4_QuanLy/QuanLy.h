#ifndef QUANLY_H
#define QUANLY_H

#include <memory>
#include <vector>

#include "../Module0_CTDL/BangBam.h"
#include "../Module1_ConNguoi/KhachHang.h"
#include "../Module1_ConNguoi/NhanVien.h"
#include "../Module1_ConNguoi/PhanCong.h"
#include "../Module2_ThucDon/Mon.h"
#include "../Module3_BanHang/Ban.h"
#include "../Module3_BanHang/HoaDon.h"
#include "../Module6_TaiKhoan/TaiKhoan.h"

using namespace std;

// Kho du lieu trong bo nho va 4 chi muc bang bam O(1).
// Toan bo thanh vien de private, chi lop nghiep vu DichVuNhaHang duoc quyen truy cap (friend).
class QuanLy {
    friend class DichVuNhaHang;

    // Danh sach thuc the chinh trong bo nho
    vector<KhachHang> dsKhachHang;
    vector<NhanVien> dsNhanVien;
    vector<unique_ptr<Mon>> dsMon;
    vector<HoaDon> dsHoaDon;
    vector<Ban> dsBan;
    vector<PhanCong> dsPhanCong;

    // Chi muc bang bam (ma -> vi tri trong vector) giup tra cuu O(1) trung binh
    BangBam<string, size_t> chiMucKhachHang;
    BangBam<string, size_t> chiMucNhanVien;
    BangBam<string, size_t> chiMucMon;
    BangBam<string, size_t> chiMucBan;

    // Tai khoan va phien dang nhap hien tai
    QuanLyTaiKhoan quanLyTaiKhoan;
    TaiKhoan taiKhoanHienTai;

    // Cap nhat lai chi muc bang bam sau khi nap hoac xoa du lieu
    void capNhatChiMucKhach();
    void capNhatChiMucNhanVien();
    void capNhatChiMucMon();
    void capNhatChiMucBan();
    void capNhatTatCaChiMuc();

    // Tra cuu doi tuong theo ma trong O(1) trung binh (tra ve nullptr neu khong thay)
    KhachHang* timKhach(const string& maCanTim);
    NhanVien* timNhanVien(const string& maCanTim);
    Mon* timMon(const string& maCanTim);
    Ban* timBan(const string& maCanTim);
};

#endif
