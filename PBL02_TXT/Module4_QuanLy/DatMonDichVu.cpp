#include "DichVuNhaHang.h"
#include "../Module0_CTDL/HangDoi.h"

#include <map>
#include <stdexcept>

using namespace std;

// Gộp các dòng trùng (cùng mã món, cùng size ly, cùng tùy chọn đá)
static vector<YeuCauMon> gopYeuCauMon(const vector<YeuCauMon>& danhSach) {
    vector<YeuCauMon> ketQua;
    for (int i = 0; i < (int)danhSach.size(); i++) {
        const YeuCauMon& muc = danhSach[i];
        bool daGop = false;
        for (int j = 0; j < (int)ketQua.size(); j++) {
            if (ketQua[j].maMon == muc.maMon &&
                ketQua[j].sizeLy == muc.sizeLy &&
                ketQua[j].coDa == muc.coDa) {
                ketQua[j].soLuong += muc.soLuong;
                daGop = true;
                break;
            }
        }
        if (!daGop) ketQua.push_back(muc);
    }
    return ketQua;
}

// Tạo mã đơn đặt mới dạng DM1, DM2, DM3... chưa tồn tại
static string taoMaDonMoi(const vector<DonDatMon>& cacDonDat) {
    for (int stt = 1; ; stt++) {
        string ma = "DM" + to_string(stt);
        bool trung = false;
        for (int i = 0; i < (int)cacDonDat.size(); i++) {
            if (cacDonDat[i].duTinh.getMa() == ma) {
                trung = true;
                break;
            }
        }
        if (!trung) return ma;
    }
}

// ==================== 1. Đọc & ghi 2 tệp DonDat.txt / ChiTietDonDat.txt ====================

LuuTru::CacDong DichVuNhaHang::noiDungDonDat() const {
    LuuTru::CacDong ketQua;
    for (int i = 0; i < (int)cacDonDat.size(); i++) {
        const DonDatMon& don = cacDonDat[i];
        LuuTru::Dong dong = {
            don.duTinh.getMa(),
            don.duTinh.getNgayLap(),
            don.duTinh.getMaKhachHang(),
            LuuTru::dinhDangSo(don.duTinh.getPhanTramGiam()),
            don.trangThai,
            don.maHoaDon,
            don.duTinh.getMaBan()
        };
        ketQua.push_back(dong);
    }
    return ketQua;
}

LuuTru::CacDong DichVuNhaHang::noiDungChiTietDonDat() const {
    LuuTru::CacDong ketQua;
    for (int d = 0; d < (int)cacDonDat.size(); d++) {
        const DonDatMon& don = cacDonDat[d];
        const vector<ChiTietHoaDon>& gioHang = don.duTinh.getGioHang();

        for (int i = 0; i < (int)don.cacMon.size(); i++) {
            const YeuCauMon& mon = don.cacMon[i];
            string tenMon = mon.maMon;
            double donGia = 0;

            // Lấy tên hiển thị và đơn giá tương ứng trong hóa đơn dự tính
            if (i < (int)gioHang.size() && gioHang[i].maMon == mon.maMon) {
                tenMon = gioHang[i].tenMon;
                donGia = gioHang[i].donGia;
            } else {
                for (int j = 0; j < (int)gioHang.size(); j++) {
                    if (gioHang[j].maMon == mon.maMon) {
                        tenMon = gioHang[j].tenMon;
                        donGia = gioHang[j].donGia;
                        break;
                    }
                }
            }

            string coDaChuoi = mon.coDa ? "1" : "0";
            LuuTru::Dong dong = {
                don.duTinh.getMa(),
                to_string(i + 1),
                mon.maMon,
                tenMon,
                mon.sizeLy,
                coDaChuoi,
                to_string(mon.soLuong),
                LuuTru::dinhDangSo(donGia)
            };
            ketQua.push_back(dong);
        }
    }
    return ketQua;
}

void DichVuNhaHang::docDonDat() {
    vector<DonDatMon> ketQua;
    map<string, int> viTriTheoMa;

    // 1. Đọc thông tin chung từ DonDat.txt
    LuuTru::CacDong bangDon = LuuTru::doc(LuuTru::DonDat);
    for (int i = 0; i < (int)bangDon.size(); i++) {
        const LuuTru::Dong& d = bangDon[i];
        if ((int)d.size() < 6 || d[0].empty()) continue;

        string trangThai = d[4];
        if (trangThai != "CHO" && trangThai != "HUY" && trangThai != "XONG") {
            throw runtime_error("Dữ liệu đơn đặt món không hợp lệ.");
        }
        string maBan = "";
        if ((int)d.size() >= 7) maBan = d[6];

        DonDatMon don;
        don.duTinh = HoaDon(d[0], d[1], d[2], "", maBan);
        don.duTinh.setGiamGia(LuuTru::docSoThuc(d[3]));
        don.trangThai = trangThai;
        don.maHoaDon = d[5];

        viTriTheoMa[d[0]] = (int)ketQua.size();
        ketQua.push_back(don);
    }

    // 2. Đọc chi tiết món từ ChiTietDonDat.txt
    LuuTru::CacDong bangCT = LuuTru::doc(LuuTru::ChiTietDonDat);
    for (int i = 0; i < (int)bangCT.size(); i++) {
        const LuuTru::Dong& d = bangCT[i];
        if ((int)d.size() < 8 || d[0].empty()) continue;
        if (viTriTheoMa.count(d[0]) == 0) continue;

        int soLuong = LuuTru::docSoNguyen(d[6]);
        if (soLuong < 1 || soLuong > 1000000000) {
            throw runtime_error("Chi tiết đơn đặt món không hợp lệ.");
        }

        YeuCauMon yc;
        yc.maMon = d[2];
        yc.sizeLy = d[4];
        yc.coDa = (LuuTru::docSoNguyen(d[5]) != 0);
        yc.soLuong = soLuong;

        DonDatMon& don = ketQua[viTriTheoMa[d[0]]];
        don.cacMon.push_back(yc);
        don.duTinh.themMon({d[2], d[3], soLuong, LuuTru::docSoThuc(d[7])});
    }

    cacDonDat = ketQua;
}

// ==================== 2. Tra cứu & xếp hàng đợi FIFO ====================

DonDatMon& DichVuNhaHang::timDonDat(const string& ma) {
    yeuCauDangNhap();
    string maKH = "";
    if (laKhachHang()) maKH = hoSoCuaToi().getMa();

    for (int i = 0; i < (int)cacDonDat.size(); i++) {
        if (cacDonDat[i].duTinh.getMa() != ma) continue;
        if (laKhachHang() && cacDonDat[i].duTinh.getMaKhachHang() != maKH) break;
        return cacDonDat[i];
    }
    throw runtime_error("Không tìm thấy đơn đặt hoặc bạn không có quyền xem.");
}

// Dùng HangDoi (Queue FIFO) đưa các đơn đang CHO lên đầu theo đúng thứ tự đặt trước - xử lý trước
vector<DonDatMon> DichVuNhaHang::danhSachDonDat() const {
    yeuCauDangNhap();
    string maKH = "";
    if (laKhachHang()) maKH = hoSoCuaToi().getMa();

    HangDoi<DonDatMon> hangCho;
    vector<DonDatMon> donDaXuLy;

    for (int i = 0; i < (int)cacDonDat.size(); i++) {
        const DonDatMon& don = cacDonDat[i];
        if (laKhachHang() && don.duTinh.getMaKhachHang() != maKH) continue;

        if (don.trangThai == "CHO") {
            hangCho.day(don);
        } else {
            donDaXuLy.push_back(don);
        }
    }

    vector<DonDatMon> ketQua;
    while (!hangCho.rong()) {
        ketQua.push_back(hangCho.lay());
    }
    // Đơn đã xong/hủy xếp mới nhất ở trên
    for (int i = (int)donDaXuLy.size() - 1; i >= 0; i--) {
        ketQua.push_back(donDaXuLy[i]);
    }
    return ketQua;
}

// ==================== 3. Đặt món, hủy đơn & thanh toán đơn ====================

HoaDon DichVuNhaHang::duTinhDatMon(const vector<YeuCauMon>& gioHang) {
    return lapDuTinh("", "", hoSoCuaToi().getMa(), gioHang);
}

string DichVuNhaHang::datMon(const string& ngay, const vector<YeuCauMon>& gioHang, const string& maBan) {
    const KhachHang& khach = hoSoCuaToi();
    if (!maBan.empty()) {
        Ban* ban = duLieu.timBan(maBan);
        if (ban == nullptr) throw runtime_error("Bàn được chọn không tồn tại.");
        if (ban->trangThai == "CO_NGUOI") throw runtime_error("Bàn đang có người. Hãy chọn bàn trống khác.");
        if (coDonChoTheoBan(maBan)) throw runtime_error("Bàn được chọn đã có đơn đặt đang chờ.");
    }

    vector<YeuCauMon> gioGop = gopYeuCauMon(gioHang);
    HoaDon duTinh = duTinhDatMon(gioGop);
    if (!ngayDatHopLe(ngay)) {
        throw runtime_error("Ngày đặt không hợp lệ (dd/mm/yyyy và không sau hôm nay).");
    }

    string maDon = taoMaDonMoi(cacDonDat);
    DonDatMon donMoi;
    donMoi.duTinh = HoaDon(maDon, ngay, khach.getMa(), "", maBan);
    const vector<ChiTietHoaDon>& dsCT = duTinh.getGioHang();
    for (int i = 0; i < (int)dsCT.size(); i++) {
        donMoi.duTinh.themMon(dsCT[i]);
    }
    donMoi.duTinh.setGiamGia(khach.getPhanTramGiam());
    donMoi.cacMon = gioGop;

    vector<DonDatMon> banSaoCu = cacDonDat;
    try {
        cacDonDat.push_back(donMoi);
        if (!maBan.empty()) {
            Ban* ban = duLieu.timBan(maBan);
            if (ban != nullptr) ban->trangThai = "CO_NGUOI";
        }
        luuThayDoi();
    } catch (...) {
        cacDonDat = banSaoCu;
        throw;
    }
    return maDon;
}

void DichVuNhaHang::huyDonDat(const string& ma) {
    if (!laKhachHang()) yeuCauNhanVien();

    DonDatMon& don = timDonDat(ma);
    if (don.trangThai != "CHO") throw runtime_error("Chỉ có thể hủy đơn đang chờ.");

    vector<DonDatMon> banSaoCu = cacDonDat;
    don.trangThai = "HUY";
    string maBan = don.duTinh.getMaBan();
    if (!maBan.empty() && !coDonChoTheoBan(maBan, ma)) {
        Ban* ban = duLieu.timBan(maBan);
        if (ban != nullptr) ban->trangThai = "TRONG";
    }

    try {
        luuThayDoi();
    } catch (...) {
        cacDonDat = banSaoCu;
        throw;
    }
}

HoaDon DichVuNhaHang::xemTruocDonDat(const string& ma, const string& ngay, const string& nhanVien) {
    yeuCauNhanVien();
    const DonDatMon& don = timDonDat(ma);
    if (don.trangThai != "CHO") throw runtime_error("Đơn này đã hủy hoặc đã thanh toán.");

    return xemTruocHoaDonNoiBo("HD_" + ma, ngay, don.duTinh.getMaKhachHang(),
                               nhanVien, don.cacMon, don.duTinh.getMaBan(), ma);
}

HoaDon DichVuNhaHang::thanhToanDonDat(const string& ma, const string& ngay, const string& nhanVien) {
    HoaDon hoaDon = xemTruocDonDat(ma, ngay, nhanVien);
    vector<DonDatMon> banSaoCu = cacDonDat;
    DonDatMon& don = timDonDat(ma);

    hoanTatThanhToan(hoaDon, don.cacMon, ma);
    don.trangThai = "XONG";
    don.maHoaDon = hoaDon.getMa();

    try {
        luuThayDoi();
    } catch (...) {
        cacDonDat = banSaoCu;
        throw;
    }
    return hoaDon;
}
