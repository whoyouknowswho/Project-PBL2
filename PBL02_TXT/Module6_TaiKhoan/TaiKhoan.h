#ifndef TAIKHOAN_H
#define TAIKHOAN_H

#include "../Module0_CTDL/BangBam.h"
#include <string>
#include <vector>

using namespace std;

struct TaiKhoan {
    string tenDangNhap;
    string matKhau;
    string vaiTro;    // QUANLY, NHANVIEN hoac KHACHHANG
    string maLienKet; // Ma nhan vien (NV...) hoac Ma khach hang (KH...)
};

class QuanLyTaiKhoan {
    friend class DichVuNhaHang;
    vector<TaiKhoan> danhSach;
    BangBam<string, size_t> chiMucTaiKhoan;
    void capNhatChiMuc();
    TaiKhoan chuanBi(const string& ten, const string& matKhau,
                     const string& vaiTro, const string& maLienKet) const;
    vector<vector<string>> cacDongTaiKhoan(const vector<TaiKhoan>& duLieu) const;
    void luu(const vector<TaiKhoan>& duLieu) const;

public:
    bool docDuLieu();
    const TaiKhoan* tim(const string& tenDangNhap) const;
    bool kiemTraMatKhau(const string& tenDangNhap, const string& matKhau) const;
    void tao(const string& tenDangNhap, const string& matKhau,
             const string& vaiTro, const string& maLienKet);
    void doiMatKhau(const string& tenDangNhap, const string& matKhauMoi);
};

#endif
