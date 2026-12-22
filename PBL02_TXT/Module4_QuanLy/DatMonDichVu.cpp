#include "DichVuNhaHang.h"
#include "../Module0_CTDL/HangDoi.h"

#include <algorithm>
#include <map>
#include <stdexcept>

using namespace std;

// ==================== Chuyen doi du lieu don dat <-> 2 tep TXT (3NF) ====================

// Bang DonDat.txt: maDonDat|ngayDat|maKhachHang|phanTramGiam|trangThai|maHoaDon|maBan
LuuTru::CacDong DichVuNhaHang::noiDungDonDat() const {
    LuuTru::CacDong ketQua;
    for (const DonDatMon& don : cacDonDat) {
        ketQua.push_back({
            don.duTinh.getMa(),
            don.duTinh.getNgayLap(),
            don.duTinh.getMaKhachHang(),
            LuuTru::dinhDangSo(don.duTinh.getPhanTramGiam()),
            don.trangThai,
            don.maHoaDon,
            don.duTinh.getMaBan()
        });
    }
    return ketQua;
}

// Bang ChiTietDonDat.txt: maDonDat|stt|maMon|tenMon|sizeLy|coDa|soLuong|donGia
LuuTru::CacDong DichVuNhaHang::noiDungChiTietDonDat() const {
    LuuTru::CacDong ketQua;
    for (const DonDatMon& don : cacDonDat) {
        const auto& gioHang = don.duTinh.getGioHang();

        for (size_t i = 0; i < don.cacMon.size(); ++i) {
            const YeuCauMon& mon = don.cacMon[i];
            string tenMon = mon.maMon;
            double donGia = 0;
            bool daTimThay = false;

            // Tim lai ten mon va don gia tu ban du tinh (uu tien khop dung size ly)
            for (const ChiTietHoaDon& chiTiet : gioHang) {
                if (chiTiet.maMon != mon.maMon) {
                    continue;
                }
                bool khopSize = chiTiet.tenMon.find("(Size " + mon.sizeLy + ")") != string::npos;
                if (khopSize || !daTimThay) {
                    tenMon = chiTiet.tenMon;
                    donGia = chiTiet.donGia;
                    daTimThay = true;
                }
                if (khopSize) {
                    break;
                }
            }

            ketQua.push_back({
                don.duTinh.getMa(),
                to_string(i + 1),
                mon.maMon,
                tenMon,
                mon.sizeLy,
                to_string(mon.coDa ? 1 : 0),
                to_string(mon.soLuong),
                LuuTru::dinhDangSo(donGia)
            });
        }
    }
    return ketQua;
}

void DichVuNhaHang::docDonDat() {
    vector<DonDatMon> ketQua;
    map<string, size_t> viTriTheoMa;

    // 1. Doc thong tin chung tu DonDat.txt
    for (const auto& dong : LuuTru::doc(LuuTru::DonDat)) {
        if (dong.size() < 6 || dong[0].empty()) {
            continue;
        }
        const string& maDon = dong[0];
        const string& ngayDat = dong[1];
        const string& maKhach = dong[2];
        double phanTramGiam = LuuTru::docSoThuc(dong[3]);
        const string& trangThai = dong[4];
        const string& maHoaDon = dong[5];
        string maBan = (dong.size() >= 7) ? dong[6] : "";

        if (maKhach.empty() || (trangThai != "CHO" && trangThai != "HUY" && trangThai != "XONG")) {
            throw runtime_error("Dữ liệu đơn đặt món không hợp lệ. Hãy kiểm tra dữ liệu.");
        }

        DonDatMon don;
        don.duTinh = HoaDon(maDon, ngayDat, maKhach, "", maBan);
        don.duTinh.setGiamGia(phanTramGiam);
        don.trangThai = trangThai;
        don.maHoaDon = maHoaDon;

        viTriTheoMa[maDon] = ketQua.size();
        ketQua.push_back(don);
    }

    // 2. Doc danh sach mon trong tung don tu ChiTietDonDat.txt
    for (const auto& dong : LuuTru::doc(LuuTru::ChiTietDonDat)) {
        if (dong.size() < 8 || dong[0].empty()) {
            continue;
        }
        auto it = viTriTheoMa.find(dong[0]);
        if (it == viTriTheoMa.end()) {
            continue;
        }

        int soLuong = LuuTru::docSoNguyen(dong[6]);
        if (soLuong < 1 || soLuong > 1000000000) {
            throw runtime_error("Chi tiết đơn đặt món không hợp lệ.");
        }

        YeuCauMon yeuCau;
        yeuCau.maMon = dong[2];
        yeuCau.sizeLy = dong[4].empty() ? "M" : dong[4];
        yeuCau.coDa = LuuTru::docSoNguyen(dong[5]) != 0;
        yeuCau.soLuong = soLuong;

        DonDatMon& don = ketQua[it->second];
        don.cacMon.push_back(yeuCau);
        don.duTinh.themMon({dong[2], dong[3], soLuong, LuuTru::docSoThuc(dong[7])});
    }

    cacDonDat = move(ketQua);
}

// ==================== Tra cuu & sap xep don dat mon ====================

DonDatMon& DichVuNhaHang::timDonDat(const string& ma) {
    yeuCauDangNhap();
    string maKH = laKhachHang() ? hoSoCuaToi().getMa() : "";

    for (DonDatMon& don : cacDonDat) {
        if (don.duTinh.getMa() != ma) {
            continue;
        }
        if (laKhachHang() && don.duTinh.getMaKhachHang() != maKH) {
            break;
        }
        return don;
    }
    throw runtime_error("Không tìm thấy đơn đặt hoặc bạn không có quyền xem đơn này.");
}

// Dung HangDoi (Queue FIFO) uu tien xep cac don dang CHO len dau theo dung thu tu dat truoc - phuc vu truoc
vector<DonDatMon> DichVuNhaHang::danhSachDonDat() const {
    yeuCauDangNhap();
    string maKH = laKhachHang() ? hoSoCuaToi().getMa() : "";

    HangDoi<DonDatMon> hangCho;
    vector<DonDatMon> donDaXuLy;

    for (const DonDatMon& don : cacDonDat) {
        if (laKhachHang() && don.duTinh.getMaKhachHang() != maKH) {
            continue;
        }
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
    for (const DonDatMon& don : donDaXuLy) {
        ketQua.push_back(don);
    }
    return ketQua;
}

// ==================== Gui, huy va thanh toan don dat mon ====================

HoaDon DichVuNhaHang::duTinhDatMon(const vector<YeuCauMon>& gioHang) {
    return lapDuTinh("", "", hoSoCuaToi().getMa(), gioHang);
}

string DichVuNhaHang::datMon(const string& ngay, const vector<YeuCauMon>& gioHang, const string& maBan) {
    if (!maBan.empty() && duLieu.timBan(maBan) == nullptr) {
        throw runtime_error("Bàn được chọn không tồn tại.");
    }

    HoaDon duTinh = duTinhDatMon(gioHang);
    if (!ngayDatHopLe(ngay)) {
        throw runtime_error("Ngày đặt không hợp lệ (dd/mm/yyyy).");
    }

    // Sinh ma don dat mon duy nhat dang DM1, DM2, DM3...
    string maDon = "DM1";
    for (unsigned long long stt = 1; ; ++stt) {
        string maUngVien = "DM" + to_string(stt);
        bool daTrung = any_of(cacDonDat.begin(), cacDonDat.end(),
                              [&](const DonDatMon& d) { return d.duTinh.getMa() == maUngVien; });
        if (!daTrung) {
            maDon = maUngVien;
            break;
        }
    }

    DonDatMon donMoi;
    donMoi.duTinh = HoaDon(maDon, ngay, hoSoCuaToi().getMa(), "", maBan);
    for (const ChiTietHoaDon& chiTiet : duTinh.getGioHang()) {
        donMoi.duTinh.themMon(chiTiet);
    }
    donMoi.duTinh.setGiamGia(hoSoCuaToi().getPhanTramGiam());
    donMoi.cacMon = gioHang;

    // Luu ban sao du phong de khoi phuc neu ghi tep gap loi
    vector<DonDatMon> banSaoCu = cacDonDat;
    try {
        cacDonDat.push_back(donMoi);
        if (!maBan.empty()) {
            if (Ban* ban = duLieu.timBan(maBan)) {
                ban->trangThai = "CO_NGUOI";
            }
        }
        luuThayDoi();
    } catch (...) {
        cacDonDat = banSaoCu;
        throw;
    }
    return maDon;
}

void DichVuNhaHang::huyDonDat(const string& ma) {
    if (!laKhachHang()) {
        yeuCauNhanVien();
    }

    DonDatMon& don = timDonDat(ma);
    if (don.trangThai != "CHO") {
        throw runtime_error("Chỉ có thể hủy đơn đang chờ.");
    }

    vector<DonDatMon> banSaoCu = cacDonDat;
    don.trangThai = "HUY";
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
    if (don.trangThai != "CHO") {
        throw runtime_error("Đơn này đã hủy hoặc đã thanh toán.");
    }
    return xemTruocHoaDon(
        "HD_" + ma,
        ngay,
        don.duTinh.getMaKhachHang(),
        nhanVien,
        don.cacMon,
        don.duTinh.getMaBan()
    );
}

HoaDon DichVuNhaHang::thanhToanDonDat(const string& ma, const string& ngay, const string& nhanVien) {
    HoaDon hoaDon = xemTruocDonDat(ma, ngay, nhanVien);
    vector<DonDatMon> banSaoCu = cacDonDat;
    DonDatMon& don = timDonDat(ma);

    hoanTatThanhToan(hoaDon, don.cacMon);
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
