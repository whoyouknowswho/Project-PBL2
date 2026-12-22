#ifndef HOADON_H
#define HOADON_H
#include <string>
#include <vector>

using namespace std;
struct ChiTietHoaDon {
    string maMon, tenMon;
    int soLuong = 0;
    double donGia = 0;
    double thanhTien() const {
        return soLuong * donGia;
    }
};
class HoaDon {
    string maHoaDon, ngayLap, maKhachHang, maNhanVien, maBan;
    vector<ChiTietHoaDon> gioHang;
    double phanTramGiam = 0;

   public:
    HoaDon() = default;
    HoaDon(string maHoaDon, string ngayLap, string maKhachHang, string maNhanVien, string maBan = "");
    const string& getMa() const;
    const string& getNgayLap() const;
    const string& getMaKhachHang() const;
    const string& getMaBan() const { return maBan; }
    void setMaBan(const string& banMoi) { maBan = banMoi; }
    const vector<ChiTietHoaDon>& getGioHang() const;
    void themMon(const ChiTietHoaDon& chiTiet);
    void setGiamGia(double phanTram);
    double getPhanTramGiam() const { return phanTramGiam; }
    double tamTinh() const;
    double tienGiam() const;
    double tongTien() const;
    const string& getMaNhanVien() const { return maNhanVien; }
    vector<string> cacCot() const;
    vector<vector<string>> cacDongChiTiet() const;
    static HoaDon tuCacCot(const vector<string>& cot);
};
#endif
