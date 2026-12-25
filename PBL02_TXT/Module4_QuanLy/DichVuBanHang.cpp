#include "DichVuNhaHang.h"
#include "DichVuTienIch.h"
#include "../Module0_CTDL/HangDoiUuTien.h"

#include <algorithm>
#include <cmath>
#include <ctime>
#include <iomanip>
#include <map>
#include <sstream>
#include <stdexcept>

using namespace std;
using namespace DichVuTienIch;

// Cấu trúc dùng cho HangDoiUuTien (Max-Heap) để tìm món bán chạy nhất
struct MonThongKe {
    string tenMon;
    int tongSoLuong;
};

struct SoSanhMonBanChay {
    bool operator()(const MonThongKe& a, const MonThongKe& b) const {
        return a.tongSoLuong < b.tongSoLuong;
    }
};

// Bỏ phần "(Size ...)" ở cuối tên nước uống để gom thống kê theo tên món gốc
static string boHauToSize(const string& tenMon) {
    int viTri = (int)tenMon.find(" (Size ");
    if (viTri == -1) return tenMon;
    return tenMon.substr(0, viTri);
}

// Tổng hợp doanh thu và tìm món bán chạy nhất cho 1 danh sách hóa đơn đã lọc
static BaoCaoKinhDoanh tongHopBaoCao(const vector<HoaDon>& dsLoc,
                                     const vector<unique_ptr<Mon>>& dsMon,
                                     const BangBam<string, size_t>& chiMucMon) {
    BaoCaoKinhDoanh ketQua;
    map<string, pair<string, int>> tongBan; // maMon -> {tenGoc, tongSoLuong}

    for (int i = 0; i < (int)dsLoc.size(); i++) {
        const HoaDon& hd = dsLoc[i];
        ketQua.doanhThu += hd.tongTien();
        ketQua.soHoaDon++;
        ketQua.hoaDon.push_back(hd);

        const vector<ChiTietHoaDon>& gio = hd.getGioHang();
        for (int j = 0; j < (int)gio.size(); j++) {
            const ChiTietHoaDon& ct = gio[j];
            string tenGoc = boHauToSize(ct.tenMon);
            const size_t* vt = chiMucMon.tim(ct.maMon);
            if (vt != nullptr && *vt < dsMon.size()) {
                tenGoc = dsMon[*vt]->getTen();
            }
            tongBan[ct.maMon].first = tenGoc;
            tongBan[ct.maMon].second += ct.soLuong;
        }
    }

    // Đẩy tất cả món vào Max-Heap để lấy ra món có số lượng bán cao nhất
    HangDoiUuTien<MonThongKe, SoSanhMonBanChay> heapBanChay;
    for (map<string, pair<string, int>>::iterator it = tongBan.begin(); it != tongBan.end(); it++) {
        MonThongKe m;
        m.tenMon = it->second.first;
        m.tongSoLuong = it->second.second;
        heapBanChay.day(m);
    }

    if (!heapBanChay.rong()) {
        MonThongKe top1 = heapBanChay.lay();
        ketQua.monBanChay = top1.tenMon + " (" + to_string(top1.tongSoLuong) + ")";
    }
    return ketQua;
}

// ==================== 1. Tiện ích giá, tồn kho & giỏ hàng ====================

string DichVuNhaHang::maHoaDonMoi() const {
    time_t bayGio = time(nullptr);
    tm* t = localtime(&bayGio);

    ostringstream tienTo;
    if (t != nullptr) {
        tienTo << "HD" << (t->tm_year + 1900)
               << setfill('0') << setw(2) << (t->tm_mon + 1)
               << setw(2) << t->tm_mday << '-';
    } else {
        tienTo << "HD-";
    }

    for (int stt = 1; ; stt++) {
        string ma = ghepMa(tienTo.str(), stt);
        bool trung = false;
        for (int i = 0; i < (int)duLieu.dsHoaDon.size(); i++) {
            if (duLieu.dsHoaDon[i].getMa() == ma) {
                trung = true;
                break;
            }
        }
        if (!trung) return ma;
    }
}

double DichVuNhaHang::giaTheoSize(const Mon& mon, const string& sizeLy) {
    if (mon.getLoai() != "Nuoc uong") return mon.getGia();
    if (sizeLy == "S") return max(GIA_MON_TOI_THIEU, mon.getGia() - 5000.0);
    if (sizeLy == "L") return mon.getGia() + 5000.0;
    return mon.getGia();
}

string DichVuNhaHang::tenHienThiMon(const Mon& mon, const string& sizeLy, bool coDa) {
    if (mon.getLoai() != "Nuoc uong") return mon.getTen();
    string ghiChuDa = coDa ? ", Có đá)" : ", Không đá)";
    return mon.getTen() + " (Size " + sizeLy + ghiChuDa;
}

int DichVuNhaHang::soLuongDangGiu(const string& maMon, const string& boQuaMaDon) const {
    int tongGiu = 0;
    for (int i = 0; i < (int)cacDonDat.size(); i++) {
        const DonDatMon& don = cacDonDat[i];
        if (don.trangThai != "CHO") continue;
        if (!boQuaMaDon.empty() && don.duTinh.getMa() == boQuaMaDon) continue;

        for (int j = 0; j < (int)don.cacMon.size(); j++) {
            if (don.cacMon[j].maMon == maMon) {
                tongGiu += don.cacMon[j].soLuong;
            }
        }
    }
    return tongGiu;
}

int DichVuNhaHang::tonKhoKhaDung(const string& maMon, const string& boQuaMaDon) const {
    const size_t* viTri = duLieu.chiMucMon.tim(maMon);
    if (viTri == nullptr || *viTri >= duLieu.dsMon.size()) return 0;
    int tonThucTe = duLieu.dsMon[*viTri]->getTonKho();
    int conLai = tonThucTe - soLuongDangGiu(maMon, boQuaMaDon);
    if (conLai < 0) return 0;
    return conLai;
}

bool DichVuNhaHang::coDonChoTheoBan(const string& maBan, const string& boQuaMaDon) const {
    if (maBan.empty()) return false;
    for (int i = 0; i < (int)cacDonDat.size(); i++) {
        const DonDatMon& don = cacDonDat[i];
        if (don.trangThai == "CHO" && don.duTinh.getMaBan() == maBan) {
            if (boQuaMaDon.empty() || don.duTinh.getMa() != boQuaMaDon) {
                return true;
            }
        }
    }
    return false;
}

TongGioHang DichVuNhaHang::tinhTamTinhGio(const vector<YeuCauMon>& gioHang, const string& maKhach) const {
    yeuCauDangNhap();
    TongGioHang ketQua;

    for (int i = 0; i < (int)gioHang.size(); i++) {
        const YeuCauMon& muc = gioHang[i];
        const size_t* viTri = duLieu.chiMucMon.tim(muc.maMon);
        if (viTri != nullptr && *viTri < duLieu.dsMon.size()) {
            double donGia = giaTheoSize(*duLieu.dsMon[*viTri], muc.sizeLy);
            ketQua.tamTinh += donGia * muc.soLuong;
        }
    }

    double phanTramGiam = 0;
    if (laKhachHang()) {
        phanTramGiam = hoSoCuaToi().getPhanTramGiam();
    } else if (!maKhach.empty()) {
        const size_t* viTri = duLieu.chiMucKhachHang.tim(maKhach);
        if (viTri != nullptr && *viTri < duLieu.dsKhachHang.size()) {
            phanTramGiam = duLieu.dsKhachHang[*viTri].getPhanTramGiam();
        }
    }
    ketQua.giamGia = ketQua.tamTinh * phanTramGiam / 100.0;
    return ketQua;
}

// ==================== 2. Hồ sơ & lịch sử hóa đơn ====================

const KhachHang& DichVuNhaHang::hoSoCuaToi() const {
    if (!laKhachHang()) throw runtime_error("Bạn cần đăng nhập tài khoản khách hàng.");
    string ma = phien().maLienKet;
    if (ma.empty()) ma = phien().tenDangNhap;

    const size_t* viTri = duLieu.chiMucKhachHang.tim(ma);
    if (viTri != nullptr && *viTri < duLieu.dsKhachHang.size()) {
        return duLieu.dsKhachHang[*viTri];
    }
    static KhachHang macDinh;
    macDinh = KhachHang(ma, phien().tenDangNhap, "", "Khác", 0, "");
    return macDinh;
}

vector<HoaDon> DichVuNhaHang::hoaDonCuaToi() const {
    string maKH = hoSoCuaToi().getMa();
    vector<HoaDon> ketQua;
    for (int i = 0; i < (int)duLieu.dsHoaDon.size(); i++) {
        if (duLieu.dsHoaDon[i].getMaKhachHang() == maKH) {
            ketQua.push_back(duLieu.dsHoaDon[i]);
        }
    }
    return ketQua;
}

vector<HoaDon> DichVuNhaHang::hoaDonCuaNhanVien() const {
    yeuCauNhanVien();
    string maNV = phien().maLienKet;
    if (maNV.empty()) maNV = phien().tenDangNhap;

    vector<HoaDon> ketQua;
    for (int i = 0; i < (int)duLieu.dsHoaDon.size(); i++) {
        if (duLieu.dsHoaDon[i].getMaNhanVien() == maNV) {
            ketQua.push_back(duLieu.dsHoaDon[i]);
        }
    }
    return ketQua;
}

HoaDon DichVuNhaHang::hoaDonDuocXem(const string& maHoaDon) const {
    yeuCauDangNhap();
    string maKH = "";
    if (laKhachHang()) maKH = hoSoCuaToi().getMa();
    string maNV = phien().maLienKet;
    if (maNV.empty()) maNV = phien().tenDangNhap;

    for (int i = 0; i < (int)duLieu.dsHoaDon.size(); i++) {
        const HoaDon& hd = duLieu.dsHoaDon[i];
        if (hd.getMa() != maHoaDon) continue;

        bool duocXem = laQuanLy() ||
                       (laKhachHang() && hd.getMaKhachHang() == maKH) ||
                       (!laKhachHang() && hd.getMaNhanVien() == maNV);
        if (duocXem) return hd;
        break;
    }
    throw runtime_error("Không tìm thấy hóa đơn hoặc bạn không có quyền xem.");
}

// ==================== 3. Lập dự tính & Thanh toán ====================

HoaDon DichVuNhaHang::lapDuTinh(const string& ma, const string& ngay, const string& khach,
                                const vector<YeuCauMon>& gioHang, const string& boQuaMaDon) {
    if (gioHang.empty() || (int)gioHang.size() > SO_DONG_GIO_TOI_DA) {
        throw runtime_error("Giỏ hàng cần có từ 1 đến 200 món.");
    }
    KhachHang* hoSoKhach = duLieu.timKhach(khach);
    if (!khach.empty() && hoSoKhach == nullptr) {
        throw runtime_error("Khách hàng đã bị xóa. Hãy chọn lại.");
    }

    HoaDon hoaDon(ma, ngay, khach, "");
    map<string, int> tongTheoMon;

    for (int i = 0; i < (int)gioHang.size(); i++) {
        const YeuCauMon& muc = gioHang[i];
        Mon* mon = duLieu.timMon(muc.maMon);
        if (mon == nullptr || muc.soLuong < 1 || muc.soLuong > DIEM_TOI_DA) {
            throw runtime_error("Món hoặc số lượng trong giỏ không hợp lệ.");
        }
        int conLai = tonKhoKhaDung(muc.maMon, boQuaMaDon) - tongTheoMon[muc.maMon];
        if (muc.soLuong > conLai) {
            if (conLai < 0) conLai = 0;
            throw runtime_error("Không đủ tồn kho cho món: " + mon->getTen() + " (còn " + to_string(conLai) + ").");
        }
        tongTheoMon[muc.maMon] += muc.soLuong;

        if (mon->getLoai() == "Nuoc uong" && muc.sizeLy != "S" && muc.sizeLy != "M" && muc.sizeLy != "L") {
            throw runtime_error("Size nước uống không hợp lệ.");
        }

        ChiTietHoaDon ct;
        ct.maMon = muc.maMon;
        ct.tenMon = tenHienThiMon(*mon, muc.sizeLy, muc.coDa);
        ct.soLuong = muc.soLuong;
        ct.donGia = giaTheoSize(*mon, muc.sizeLy);
        hoaDon.themMon(ct);
    }

    if (hoSoKhach != nullptr) hoaDon.setGiamGia(hoSoKhach->getPhanTramGiam());
    if (hoaDon.tamTinh() <= 0) throw runtime_error("Hóa đơn cần có tổng tiền lớn hơn 0.");
    if (hoSoKhach != nullptr && hoaDon.tongTien() / TIEN_MOI_DIEM > DIEM_TOI_DA - hoSoKhach->getDiemTichLuy()) {
        throw runtime_error("Điểm tích lũy vượt giới hạn.");
    }
    return hoaDon;
}

HoaDon DichVuNhaHang::xemTruocHoaDonNoiBo(const string& ma, const string& ngay, const string& khach,
                                          const string&, const vector<YeuCauMon>& gioHang,
                                          const string& maBan, const string& boQuaMaDon) {
    yeuCauNhanVien();
    kiemTraChuoi(ma, "Mã hóa đơn", true);
    if (!ngayHopLe(ngay)) throw runtime_error("Ngày phải có dạng dd/mm/yyyy.");
    if (!ngayDatHopLe(ngay)) throw runtime_error("Ngày lập hóa đơn không được sau hôm nay.");

    if (!maBan.empty()) {
        if (duLieu.timBan(maBan) == nullptr) throw runtime_error("Mã bàn không tồn tại.");
        if (boQuaMaDon.empty() && coDonChoTheoBan(maBan)) {
            throw runtime_error("Bàn " + maBan + " đang có đơn chờ xử lý tại mục Đơn khách đặt.");
        }
    }
    for (int i = 0; i < (int)duLieu.dsHoaDon.size(); i++) {
        if (duLieu.dsHoaDon[i].getMa() == ma) throw runtime_error("Mã hóa đơn đã tồn tại.");
    }

    string nguoiBan = phien().maLienKet;
    if (nguoiBan.empty()) nguoiBan = phien().tenDangNhap;
    HoaDon duTinh = lapDuTinh(ma, ngay, khach, gioHang, boQuaMaDon);

    HoaDon hoaDon(ma, ngay, khach, nguoiBan, maBan);
    const vector<ChiTietHoaDon>& gio = duTinh.getGioHang();
    for (int i = 0; i < (int)gio.size(); i++) {
        hoaDon.themMon(gio[i]);
    }
    if (KhachHang* hoSoKhach = duLieu.timKhach(khach)) {
        hoaDon.setGiamGia(hoSoKhach->getPhanTramGiam());
    }
    return hoaDon;
}

HoaDon DichVuNhaHang::xemTruocHoaDon(const string& ma, const string& ngay, const string& khach,
                                     const string& nhanVien, const vector<YeuCauMon>& gioHang, const string& maBan) {
    return xemTruocHoaDonNoiBo(ma, ngay, khach, nhanVien, gioHang, maBan, "");
}

void DichVuNhaHang::hoanTatThanhToan(const HoaDon& hoaDon, const vector<YeuCauMon>& gioHang,
                                     const string& boQuaMaDon) {
    // Trừ tồn kho từng món
    for (int i = 0; i < (int)gioHang.size(); i++) {
        duLieu.timMon(gioHang[i].maMon)->truTonKho(gioHang[i].soLuong);
    }
    // Cộng điểm tích lũy cho khách hàng thành viên
    if (KhachHang* khach = duLieu.timKhach(hoaDon.getMaKhachHang())) {
        int diemCong = (int)(hoaDon.tongTien() / TIEN_MOI_DIEM);
        khach->congDiem(diemCong);
    }
    // Trả bàn về TRONG nếu không còn đơn chờ nào khác
    if (!hoaDon.getMaBan().empty() && !coDonChoTheoBan(hoaDon.getMaBan(), boQuaMaDon)) {
        Ban* ban = duLieu.timBan(hoaDon.getMaBan());
        if (ban != nullptr) ban->trangThai = "TRONG";
    }
    duLieu.dsHoaDon.push_back(hoaDon);
}

HoaDon DichVuNhaHang::thanhToan(const string& ma, const string& ngay, const string& khach,
                                const string& nhanVien, const vector<YeuCauMon>& gioHang, const string& maBan) {
    HoaDon hoaDon = xemTruocHoaDonNoiBo(ma, ngay, khach, nhanVien, gioHang, maBan, "");
    hoanTatThanhToan(hoaDon, gioHang);
    luuThayDoi();
    return hoaDon;
}

// ==================== 4. Báo cáo doanh thu & món bán chạy ====================

BaoCaoKinhDoanh DichVuNhaHang::baoCao(const string& phamVi) const {
    yeuCauQuanLy();
    if (!phamVi.empty()) {
        string ngayKT = phamVi;
        if ((int)phamVi.size() == 7) ngayKT = "01/" + phamVi;
        if (!ngayHopLe(ngayKT)) throw runtime_error("Bộ lọc là dd/mm/yyyy, mm/yyyy hoặc để trống.");
    }

    vector<HoaDon> dsLoc;
    for (int i = 0; i < (int)duLieu.dsHoaDon.size(); i++) {
        const HoaDon& hd = duLieu.dsHoaDon[i];
        bool khop = false;
        if (phamVi.empty()) {
            khop = true;
        } else if ((int)phamVi.size() == 7 && (int)hd.getNgayLap().size() == 10) {
            khop = (hd.getNgayLap().substr(3) == phamVi); // lọc theo tháng mm/yyyy
        } else {
            khop = (hd.getNgayLap() == phamVi); // lọc theo ngày dd/mm/yyyy
        }
        if (khop) dsLoc.push_back(hd);
    }
    return tongHopBaoCao(dsLoc, duLieu.dsMon, duLieu.chiMucMon);
}

BaoCaoKinhDoanh DichVuNhaHang::baoCaoTheoKhoang(const string& tuNgayRaw, const string& denNgayRaw) const {
    yeuCauQuanLy();
    string tuNgay = catKhoang(tuNgayRaw);
    string denNgay = catKhoang(denNgayRaw);

    if (tuNgay.empty()) return baoCao(denNgay);
    if (denNgay.empty()) return baoCao(tuNgay);

    if (!ngayHopLe(tuNgay) || !ngayHopLe(denNgay)) {
        throw runtime_error("Từ ngày và Đến ngày phải đúng định dạng dd/mm/yyyy.");
    }
    int mocTu = khoaNgay(tuNgay);
    int mocDen = khoaNgay(denNgay);
    if (mocTu > mocDen) throw runtime_error("Từ ngày không được sau Đến ngày.");

    vector<HoaDon> dsLoc;
    for (int i = 0; i < (int)duLieu.dsHoaDon.size(); i++) {
        const HoaDon& hd = duLieu.dsHoaDon[i];
        if (!ngayHopLe(hd.getNgayLap())) continue;
        int moc = khoaNgay(hd.getNgayLap());
        if (moc >= mocTu && moc <= mocDen) {
            dsLoc.push_back(hd);
        }
    }
    return tongHopBaoCao(dsLoc, duLieu.dsMon, duLieu.chiMucMon);
}

DoanhThuNam DichVuNhaHang::doanhThuTheoNam(int nam) const {
    yeuCauQuanLy();
    if (nam < 1900 || nam > 9999) throw runtime_error("Năm báo cáo không hợp lệ.");

    DoanhThuNam kq;
    kq.cacNam.push_back(nam);

    for (int i = 0; i < (int)duLieu.dsHoaDon.size(); i++) {
        const HoaDon& hd = duLieu.dsHoaDon[i];
        const string& ngay = hd.getNgayLap();
        double tien = hd.tongTien();
        if (!ngayHopLe(ngay) || !isfinite(tien) || tien < 0) continue;

        int thang = stoi(ngay.substr(3, 2));
        int namDon = stoi(ngay.substr(6, 4));
        kq.cacNam.push_back(namDon);
        if (namDon == nam && thang >= 1 && thang <= 12) {
            kq.cacThang[thang - 1] += tien;
            kq.tongTien += tien;
            kq.soHoaDon++;
        }
    }

    sort(kq.cacNam.begin(), kq.cacNam.end(), greater<int>());
    kq.cacNam.erase(unique(kq.cacNam.begin(), kq.cacNam.end()), kq.cacNam.end());
    return kq;
}
