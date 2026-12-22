#include "QuanLy.h"

namespace {

// Dung lai bang bam (ma -> chi so trong vector) cho mot danh sach bat ky
template <typename DanhSach, typename HamLayMa>
void xayDungChiMuc(const DanhSach& ds, BangBam<string, size_t>& chiMuc, HamLayMa layMa) {
    chiMuc.xoaHet();
    for (size_t i = 0; i < ds.size(); ++i) {
        chiMuc.chen(layMa(ds[i]), i);
    }
}

// Tra cuu con tro phan tu trong vector thong qua chi muc bang bam O(1)
template <typename DoiTuong>
DoiTuong* timTheoChiMuc(vector<DoiTuong>& ds, BangBam<string, size_t>& chiMuc, const string& maCanTim) {
    size_t* viTri = chiMuc.tim(maCanTim);
    if (viTri == nullptr || *viTri >= ds.size()) {
        return nullptr;
    }
    return &ds[*viTri];
}

}  // namespace

// ==================== Cap nhat chi muc bang bam ====================

void QuanLy::capNhatChiMucKhach() {
    xayDungChiMuc(dsKhachHang, chiMucKhachHang, [](const KhachHang& khach) {
        return khach.getMa();
    });
}

void QuanLy::capNhatChiMucNhanVien() {
    xayDungChiMuc(dsNhanVien, chiMucNhanVien, [](const NhanVien& nhanVien) {
        return nhanVien.getMa();
    });
}

void QuanLy::capNhatChiMucMon() {
    xayDungChiMuc(dsMon, chiMucMon, [](const unique_ptr<Mon>& mon) {
        return mon->getMa();
    });
}

void QuanLy::capNhatChiMucBan() {
    xayDungChiMuc(dsBan, chiMucBan, [](const Ban& ban) {
        return ban.maBan;
    });
}

void QuanLy::capNhatTatCaChiMuc() {
    capNhatChiMucKhach();
    capNhatChiMucNhanVien();
    capNhatChiMucMon();
    capNhatChiMucBan();
}

// ==================== Tra cuu O(1) theo ma ====================

KhachHang* QuanLy::timKhach(const string& maCanTim) {
    return timTheoChiMuc(dsKhachHang, chiMucKhachHang, maCanTim);
}

NhanVien* QuanLy::timNhanVien(const string& maCanTim) {
    return timTheoChiMuc(dsNhanVien, chiMucNhanVien, maCanTim);
}

Ban* QuanLy::timBan(const string& maCanTim) {
    return timTheoChiMuc(dsBan, chiMucBan, maCanTim);
}

Mon* QuanLy::timMon(const string& maCanTim) {
    size_t* viTri = chiMucMon.tim(maCanTim);
    if (viTri == nullptr || *viTri >= dsMon.size()) {
        return nullptr;
    }
    return dsMon[*viTri].get();
}
