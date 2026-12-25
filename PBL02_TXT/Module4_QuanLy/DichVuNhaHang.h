#ifndef DICHVU_NHAHANG_H
#define DICHVU_NHAHANG_H

#include "QuanLy.h"
#include "../Module5_LuuTru/LuuTruTxt.h"
#include <map>

using namespace std;

// ==================== Cac cau truc du lieu truyen nhan (DTO) ====================
// Thuan C++14, hoan toan khong chua thanh phan giao dien hay Win32 API.

// Thong tin bieu mau them/sua mot mon trong thuc don
struct DuLieuMon {
    string ma;
    string ten;
    string loai = "Mon an";
    string monKem = "Không";
    string toppingKem = "Không";
    string hinhAnh;
    double gia = 0;
    int tonKho = 0;
    bool monChay = false;
    bool coCon = false;
};

// Mot dong lua chon mon trong gio hang hoac don dat mon
struct YeuCauMon {
    string maMon;
    string sizeLy = "M";
    int soLuong = 1;
    bool coDa = false;
};

// Ket qua tinh tam tinh va chiet khau cho gio hang hien tai
struct TongGioHang {
    double tamTinh = 0;
    double giamGia = 0;
    double thanhToan() const { return tamTinh - giamGia; }
};

// Ket qua thong ke doanh thu trong mot ky bao cao
struct BaoCaoKinhDoanh {
    double doanhThu = 0;
    int soHoaDon = 0;
    string monBanChay = "Chưa có dữ liệu";
    vector<HoaDon> hoaDon;
};

// Ket qua thong ke doanh thu 12 thang trong mot nam (dung cho bieu do cot)
struct DoanhThuNam {
    vector<double> cacThang = vector<double>(12, 0.0);
    vector<int> cacNam;
    double tongTien = 0;
    int soHoaDon = 0;
};

// Don dat mon do khach hang gui len (trang thai: CHO / XONG / HUY)
struct DonDatMon {
    HoaDon duTinh;
    vector<YeuCauMon> cacMon;
    string trangThai = "CHO";
    string maHoaDon;
};

// ==================== Lop dich vu nghiep vu trung tam ====================

class DichVuNhaHang {
    QuanLy duLieu;
    bool canThietLap = false;
    vector<DonDatMon> cacDonDat;
    map<string, string> lienKetTaiKhoanDoc;  // tenDangNhap -> maKH / maNV doc tu tep

    // ---- Doc/ghi va dong bo du lieu noi bo ----
    void docDuLieuTxt();
    void dongBoLienKetTaiKhoan();
    void docDonDat();
    LuuTru::CacDong noiDungDonDat() const;
    LuuTru::CacDong noiDungChiTietDonDat() const;
    void luuThayDoi(bool kemTaiKhoan = false);

    // ---- Kiem tra phan quyen (nem ngoai le neu khong du quyen) ----
    void yeuCauDangNhap() const;
    void yeuCauQuanLy() const;
    void yeuCauNhanSu() const;
    void yeuCauNhanVien() const;

    // ---- Ho tro nghiep vu noi bo ----
    bool ngayDatHopLe(const string& ngay) const;
    bool coDonChoTheoBan(const string& maBan, const string& boQuaMaDon = "") const;
    DonDatMon& timDonDat(const string& ma);
    string taoHoSoVaTaiKhoanKhach(const string& tenDangNhap, const string& matKhau, const string& xacNhan,
                                  const string& hoTen, const string& dienThoai, const string& gioiTinh,
                                  const string& email);
    HoaDon lapDuTinh(const string& ma, const string& ngay, const string& khach,
                     const vector<YeuCauMon>& gioHang, const string& boQuaMaDon = "");
    HoaDon xemTruocHoaDonNoiBo(const string& ma, const string& ngay, const string& khach,
                               const string& nhanVien, const vector<YeuCauMon>& gioHang,
                               const string& maBan, const string& boQuaMaDon);
    void hoanTatThanhToan(const HoaDon& hoaDon, const vector<YeuCauMon>& gioHang,
                          const string& boQuaMaDon = "");
    void xoaTaiKhoanLienKet(const string& vaiTro, const string& maHoSo);

public:
    // ---- 1. Khoi tao & tien ich nghiep vu ----
    bool khoiTao();  // Tra ve true neu chua co tai khoan nao (can thiet lap quan ly dau tien)
    static string ngayHomNay();
    static double giaTheoSize(const Mon& mon, const string& sizeLy);
    static string tenHienThiMon(const Mon& mon, const string& sizeLy, bool coDa);
    string maHoaDonMoi() const;
    string maMonMoi(const string& loai) const;
    int soLuongDangGiu(const string& maMon, const string& boQuaMaDon = "") const;
    int tonKhoKhaDung(const string& maMon, const string& boQuaMaDon = "") const;
    TongGioHang tinhTamTinhGio(const vector<YeuCauMon>& gioHang, const string& maKhach = "") const;

    // ---- 2. Phien dang nhap & quan ly tai khoan ----
    bool dangNhap(const string& ten, const string& matKhau);
    void dangXuat();
    bool daDangNhap() const;
    bool laQuanLy() const;
    bool laKhachHang() const;
    const TaiKhoan& phien() const;

    void taoTaiKhoan(const string& ten, const string& matKhau,
                     const string& xacNhan, const string& vaiTro, const string& maHoSo = "");
    string taoTaiKhoanNhanVien(const string& tenDangNhap, const string& matKhau, const string& xacNhan,
                               const string& hoTen, const string& dienThoai, const string& gioiTinh,
                               const string& chucVu, double luong, double phuCap);
    string taoTaiKhoanKhachHang(const string& tenDangNhap, const string& matKhau, const string& xacNhan,
                                const string& hoTen, const string& dienThoai, const string& gioiTinh,
                                const string& email);
    string dangKyKhachHang(const string& hoTen, const string& dienThoai, const string& email,
                           const string& gioiTinh, const string& tenDangNhap,
                           const string& matKhau, const string& xacNhan);
    void doiMatKhau(const string& cu, const string& moi, const string& xacNhan);

    // ---- 3. Quan ly khach hang & nhan vien ----
    const vector<KhachHang>& khachHang() const;
    const vector<NhanVien>& nhanVien() const;
    void luuKhachHang(const KhachHang& khach, bool themMoi);
    void luuNhanVien(const NhanVien& nhanVien, bool themMoi);
    void xoaKhachHang(const string& ma);
    void xoaNhanVien(const string& ma);

    // ---- 4. Quan ly thuc don & ton kho ----
    const vector<unique_ptr<Mon>>& thucDon() const;
    string luuMon(const DuLieuMon& mon, bool themMoi);
    void xoaMon(const string& ma);
    void nhapKho(const string& ma, int soLuong);

    // ---- 5. Danh sach ban an ----
    const vector<Ban>& danhSachBan() const;
    string themBan(int soGhe);
    void doiTrangThaiBan(const string& maBan, const string& trangThaiMoi);

    // ---- 6. Ban hang tai quay & ho so khach hang ----
    const KhachHang& hoSoCuaToi() const;
    vector<HoaDon> hoaDonCuaToi() const;
    vector<HoaDon> hoaDonCuaNhanVien() const;
    HoaDon hoaDonDuocXem(const string& maHoaDon) const;
    HoaDon xemTruocHoaDon(const string& ma, const string& ngay, const string& khach,
                          const string& nhanVien, const vector<YeuCauMon>& gioHang, const string& maBan = "");
    HoaDon thanhToan(const string& ma, const string& ngay, const string& khach,
                     const string& nhanVien, const vector<YeuCauMon>& gioHang, const string& maBan = "");

    // ---- 7. Dat mon truc tiep (DatMonDichVu.cpp) ----
    HoaDon duTinhDatMon(const vector<YeuCauMon>& gioHang);
    string datMon(const string& ngay, const vector<YeuCauMon>& gioHang, const string& maBan = "");
    vector<DonDatMon> danhSachDonDat() const;
    void huyDonDat(const string& ma);
    HoaDon xemTruocDonDat(const string& ma, const string& ngay, const string& nhanVien);
    HoaDon thanhToanDonDat(const string& ma, const string& ngay, const string& nhanVien);

    // ---- 8. Bao cao & thong ke doanh thu ----
    BaoCaoKinhDoanh baoCao(const string& phamVi) const;
    BaoCaoKinhDoanh baoCaoTheoKhoang(const string& tuNgay, const string& denNgay) const;
    DoanhThuNam doanhThuTheoNam(int nam) const;
};

#endif
