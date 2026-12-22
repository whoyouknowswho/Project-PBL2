#include "TaiKhoan.h"
#include "../Module5_LuuTru/LuuTruTxt.h"
#include <cctype>
#include <stdexcept>

namespace {
bool tenHopLe(const string& ten) {
    if (ten.size() < 4 || ten.size() > 32) return false;
    for (unsigned char c : ten)
        if (!isalnum(c) && c != '_' && c != '-') return false;
    return true;
}

void kiemTraMatKhauMoi(const string& mk) {
    if (mk.size() < 6 || mk.size() > 128)
        throw runtime_error("Mật khẩu cần từ 6 đến 128 ký tự.");
    if (mk.find_first_of(" \t\r\n") != string::npos)
        throw runtime_error("Mật khẩu không được chứa khoảng trắng.");
}
}  // namespace

void QuanLyTaiKhoan::capNhatChiMuc() {
    chiMucTaiKhoan.xoaHet();
    for (size_t i = 0; i < danhSach.size(); ++i) chiMucTaiKhoan.chen(danhSach[i].tenDangNhap, i);
}

bool QuanLyTaiKhoan::docDuLieu() {
    danhSach.clear();
    for (const auto& c : LuuTru::doc(LuuTru::TaiKhoan))
        if (c.size() >= 3 && !c[0].empty()) danhSach.push_back({c[0], c[1], c[2], ""});
    capNhatChiMuc();
    return !danhSach.empty();
}

const TaiKhoan* QuanLyTaiKhoan::tim(const string& ten) const {
    const size_t* vt = chiMucTaiKhoan.tim(ten);
    return (vt && *vt < danhSach.size()) ? &danhSach[*vt] : nullptr;
}

bool QuanLyTaiKhoan::kiemTraMatKhau(const string& ten, const string& mk) const {
    const TaiKhoan* tk = tim(ten);
    return tk && tk->matKhau == mk;
}

vector<vector<string>> QuanLyTaiKhoan::cacDongTaiKhoan(const vector<TaiKhoan>& ds) const {
    vector<vector<string>> kq;
    for (const TaiKhoan& tk : ds) kq.push_back({tk.tenDangNhap, tk.matKhau, tk.vaiTro});
    return kq;
}

void QuanLyTaiKhoan::luu(const vector<TaiKhoan>& ds) const {
    LuuTru::luu({{LuuTru::TaiKhoan, cacDongTaiKhoan(ds)}});
}

TaiKhoan QuanLyTaiKhoan::chuanBi(const string& ten, const string& mk,
                                 const string& vaiTro, const string& maLienKet) const {
    if (!tenHopLe(ten))
        throw runtime_error("Tên đăng nhập: 4-32 ký tự, chỉ gồm chữ không dấu, chữ số, _ hoặc -.");
    if (tim(ten)) throw runtime_error("Tên đăng nhập đã tồn tại.");
    if (vaiTro != "QUANLY" && vaiTro != "NHANVIEN" && vaiTro != "KHACHHANG")
        throw runtime_error("Vai trò không hợp lệ.");
    if ((vaiTro == "KHACHHANG" || vaiTro == "NHANVIEN") && !maLienKet.empty()) {
        for (const TaiKhoan& cu : danhSach)
            if (cu.vaiTro == vaiTro && cu.maLienKet == maLienKet)
                throw runtime_error(vaiTro == "KHACHHANG" ? "Khách hàng này đã có tài khoản."
                                                          : "Nhân viên này đã có tài khoản.");
    }
    kiemTraMatKhauMoi(mk);
    return {ten, mk, vaiTro, maLienKet};
}

void QuanLyTaiKhoan::tao(const string& ten, const string& mk,
                         const string& vaiTro, const string& maLienKet) {
    vector<TaiKhoan> banMoi = danhSach;
    banMoi.push_back(chuanBi(ten, mk, vaiTro, maLienKet));
    luu(banMoi);
    danhSach = move(banMoi);
    capNhatChiMuc();
}

void QuanLyTaiKhoan::doiMatKhau(const string& ten, const string& mkMoi) {
    kiemTraMatKhauMoi(mkMoi);
    vector<TaiKhoan> banMoi = danhSach;
    for (TaiKhoan& tk : banMoi) {
        if (tk.tenDangNhap == ten) {
            tk.matKhau = mkMoi;
            luu(banMoi);
            danhSach = move(banMoi);
            return;
        }
    }
    throw runtime_error("Không tìm thấy tài khoản.");
}
