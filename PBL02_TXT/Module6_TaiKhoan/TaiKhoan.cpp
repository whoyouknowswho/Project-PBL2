#include "TaiKhoan.h"
#include "../Module5_LuuTru/LuuTruTxt.h"
#include <cctype>
#include <stdexcept>

// Tên đăng nhập: 4-32 ký tự, chỉ gồm chữ không dấu, số, '_' hoặc '-'
static bool tenHopLe(const string& ten) {
    if ((int)ten.size() < 4 || (int)ten.size() > 32) return false;
    for (int i = 0; i < (int)ten.size(); i++) {
        unsigned char c = (unsigned char)ten[i];
        if (!isalnum(c) && c != '_' && c != '-') return false;
    }
    return true;
}

// Mật khẩu: 6-128 ký tự, không chứa khoảng trắng hay dấu '|'
static void kiemTraMatKhauMoi(const string& mk) {
    if ((int)mk.size() < 6 || (int)mk.size() > 128) {
        throw runtime_error("Mật khẩu cần từ 6 đến 128 ký tự.");
    }
    for (int i = 0; i < (int)mk.size(); i++) {
        char c = mk[i];
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '|') {
            throw runtime_error("Mật khẩu không được chứa khoảng trắng hoặc ký tự '|'.");
        }
    }
}

// Dựng lại bảng băm (tên đăng nhập -> vị trí trong danhSach) để tìm nhanh O(1)
void QuanLyTaiKhoan::capNhatChiMuc() {
    chiMucTaiKhoan.xoaHet();
    for (size_t i = 0; i < danhSach.size(); i++) {
        chiMucTaiKhoan.chen(danhSach[i].tenDangNhap, i);
    }
}

// Đọc danh sách tài khoản từ DuLieu/TaiKhoan.txt
bool QuanLyTaiKhoan::docDuLieu() {
    danhSach.clear();
    LuuTru::CacDong cacDong = LuuTru::doc(LuuTru::TaiKhoan);
    for (int i = 0; i < (int)cacDong.size(); i++) {
        const LuuTru::Dong& c = cacDong[i];
        if ((int)c.size() >= 3 && !c[0].empty()) {
            TaiKhoan tk = {c[0], c[1], c[2], ""};
            danhSach.push_back(tk);
        }
    }
    capNhatChiMuc();
    return !danhSach.empty();
}

const TaiKhoan* QuanLyTaiKhoan::tim(const string& ten) const {
    const size_t* vt = chiMucTaiKhoan.tim(ten);
    if (vt != nullptr && *vt < danhSach.size()) {
        return &danhSach[*vt];
    }
    return nullptr;
}

bool QuanLyTaiKhoan::kiemTraMatKhau(const string& ten, const string& mk) const {
    const TaiKhoan* tk = tim(ten);
    if (tk == nullptr) return false;
    return tk->matKhau == mk;
}

vector<vector<string>> QuanLyTaiKhoan::cacDongTaiKhoan(const vector<TaiKhoan>& ds) const {
    vector<vector<string>> kq;
    for (int i = 0; i < (int)ds.size(); i++) {
        kq.push_back({ds[i].tenDangNhap, ds[i].matKhau, ds[i].vaiTro});
    }
    return kq;
}

void QuanLyTaiKhoan::luu(const vector<TaiKhoan>& ds) const {
    LuuTru::luu({{LuuTru::TaiKhoan, cacDongTaiKhoan(ds)}});
}

// Kiểm tra dữ liệu hợp lệ rồi trả về đối tượng TaiKhoan mới
TaiKhoan QuanLyTaiKhoan::chuanBi(const string& ten, const string& mk,
                                 const string& vaiTro, const string& maLienKet) const {
    if (!tenHopLe(ten)) {
        throw runtime_error("Tên đăng nhập: 4-32 ký tự, chỉ gồm chữ không dấu, chữ số, _ hoặc -.");
    }
    if (tim(ten) != nullptr) {
        throw runtime_error("Tên đăng nhập đã tồn tại.");
    }
    if (vaiTro != "QUANLY" && vaiTro != "NHANVIEN" && vaiTro != "KHACHHANG") {
        throw runtime_error("Vai trò không hợp lệ.");
    }

    if ((vaiTro == "KHACHHANG" || vaiTro == "NHANVIEN") && !maLienKet.empty()) {
        for (int i = 0; i < (int)danhSach.size(); i++) {
            if (danhSach[i].vaiTro == vaiTro && danhSach[i].maLienKet == maLienKet) {
                if (vaiTro == "KHACHHANG") throw runtime_error("Khách hàng này đã có tài khoản.");
                throw runtime_error("Nhân viên này đã có tài khoản.");
            }
        }
    }

    kiemTraMatKhauMoi(mk);
    TaiKhoan moi = {ten, mk, vaiTro, maLienKet};
    return moi;
}

// Tạo tài khoản mới và lưu xuống file TaiKhoan.txt
void QuanLyTaiKhoan::tao(const string& ten, const string& mk,
                         const string& vaiTro, const string& maLienKet) {
    vector<TaiKhoan> banMoi = danhSach;
    banMoi.push_back(chuanBi(ten, mk, vaiTro, maLienKet));
    luu(banMoi);
    danhSach = banMoi;
    capNhatChiMuc();
}

// Đổi mật khẩu và lưu xuống file TaiKhoan.txt
void QuanLyTaiKhoan::doiMatKhau(const string& ten, const string& mkMoi) {
    kiemTraMatKhauMoi(mkMoi);
    vector<TaiKhoan> banMoi = danhSach;
    for (int i = 0; i < (int)banMoi.size(); i++) {
        if (banMoi[i].tenDangNhap == ten) {
            banMoi[i].matKhau = mkMoi;
            luu(banMoi);
            danhSach = banMoi;
            return;
        }
    }
    throw runtime_error("Không tìm thấy tài khoản.");
}
