#include "HoaDon.h"
#include "../Module5_LuuTru/LuuTruTxt.h"

HoaDon::HoaDon(string ma, string ngay, string maKhach, string maNV, string maBanMoi)
    : maHoaDon(ma), ngayLap(ngay), maKhachHang(maKhach), maNhanVien(maNV), maBan(maBanMoi) {}

const string& HoaDon::getMa() const { return maHoaDon; }
const string& HoaDon::getNgayLap() const { return ngayLap; }
const string& HoaDon::getMaKhachHang() const { return maKhachHang; }
const vector<ChiTietHoaDon>& HoaDon::getGioHang() const { return gioHang; }

void HoaDon::themMon(const ChiTietHoaDon& moi) {
    for (ChiTietHoaDon& ct : gioHang) {
        if (ct.maMon == moi.maMon && ct.tenMon == moi.tenMon) {
            ct.soLuong += moi.soLuong;
            return;
        }
    }
    gioHang.push_back(moi);
}

void HoaDon::setGiamGia(double phanTram) {
    phanTramGiam = (phanTram >= 0 && phanTram <= 100) ? phanTram : 0;
}

double HoaDon::tamTinh() const {
    double tong = 0;
    for (const ChiTietHoaDon& ct : gioHang) tong += ct.thanhTien();
    return tong;
}

double HoaDon::tienGiam() const { return tamTinh() * phanTramGiam / 100; }
double HoaDon::tongTien() const { return tamTinh() - tienGiam(); }

vector<string> HoaDon::cacCot() const {
    return {maHoaDon, ngayLap, maKhachHang, maNhanVien, LuuTru::dinhDangSo(phanTramGiam), maBan};
}

vector<vector<string>> HoaDon::cacDongChiTiet() const {
    vector<vector<string>> kq;
    for (size_t i = 0; i < gioHang.size(); ++i) {
        const ChiTietHoaDon& ct = gioHang[i];
        kq.push_back({maHoaDon, to_string(i + 1), ct.maMon, ct.tenMon,
                      to_string(ct.soLuong), LuuTru::dinhDangSo(ct.donGia)});
    }
    return kq;
}

HoaDon HoaDon::tuCacCot(const vector<string>& c) {
    if (c.size() < 5) return HoaDon();
    HoaDon hd(c[0], c[1], c[2], c[3], c.size() >= 6 ? c[5] : "");
    if (!c[4].empty()) hd.setGiamGia(LuuTru::docSoThuc(c[4]));
    return hd;
}
