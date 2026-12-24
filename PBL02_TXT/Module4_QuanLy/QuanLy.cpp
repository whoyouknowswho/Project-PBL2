#include "QuanLy.h"

// ==================== Xây dựng lại 4 bảng băm O(1) ====================

void QuanLy::capNhatChiMucKhach() {
    chiMucKhachHang.xoaHet();
    for (size_t i = 0; i < dsKhachHang.size(); i++) {
        chiMucKhachHang.chen(dsKhachHang[i].getMa(), i);
    }
}

void QuanLy::capNhatChiMucNhanVien() {
    chiMucNhanVien.xoaHet();
    for (size_t i = 0; i < dsNhanVien.size(); i++) {
        chiMucNhanVien.chen(dsNhanVien[i].getMa(), i);
    }
}

void QuanLy::capNhatChiMucMon() {
    chiMucMon.xoaHet();
    for (size_t i = 0; i < dsMon.size(); i++) {
        chiMucMon.chen(dsMon[i]->getMa(), i);
    }
}

void QuanLy::capNhatChiMucBan() {
    chiMucBan.xoaHet();
    for (size_t i = 0; i < dsBan.size(); i++) {
        chiMucBan.chen(dsBan[i].maBan, i);
    }
}

void QuanLy::capNhatTatCaChiMuc() {
    capNhatChiMucKhach();
    capNhatChiMucNhanVien();
    capNhatChiMucMon();
    capNhatChiMucBan();
}

// ==================== Tra cứu nhanh theo mã bằng bảng băm ====================

KhachHang* QuanLy::timKhach(const string& maCanTim) {
    size_t* viTri = chiMucKhachHang.tim(maCanTim);
    if (viTri == nullptr || *viTri >= dsKhachHang.size()) return nullptr;
    return &dsKhachHang[*viTri];
}

NhanVien* QuanLy::timNhanVien(const string& maCanTim) {
    size_t* viTri = chiMucNhanVien.tim(maCanTim);
    if (viTri == nullptr || *viTri >= dsNhanVien.size()) return nullptr;
    return &dsNhanVien[*viTri];
}

Ban* QuanLy::timBan(const string& maCanTim) {
    size_t* viTri = chiMucBan.tim(maCanTim);
    if (viTri == nullptr || *viTri >= dsBan.size()) return nullptr;
    return &dsBan[*viTri];
}

Mon* QuanLy::timMon(const string& maCanTim) {
    size_t* viTri = chiMucMon.tim(maCanTim);
    if (viTri == nullptr || *viTri >= dsMon.size()) return nullptr;
    return dsMon[*viTri].get();
}
