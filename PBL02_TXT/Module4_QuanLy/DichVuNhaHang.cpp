#include "DichVuNhaHang.h"
#include "../Module0_CTDL/HangDoiUuTien.h"
#include "../Module0_CTDL/SapXepNhanh.h"
#include "../Module2_ThucDon/MonAn.h"
#include "../Module2_ThucDon/NuocUong.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cmath>
#include <ctime>
#include <functional>
#include <iomanip>
#include <map>
#include <sstream>
#include <stdexcept>

using namespace std;

namespace {

// ==================== Hang so gioi han nghiep vu ====================

const double GIA_MON_TOI_THIEU = 1000;
const double GIA_MON_TOI_DA = 10000000;
const int TON_KHO_TOI_DA = 100000;
const double LUONG_TOI_THIEU = 1000000;
const double LUONG_TOI_DA = 100000000;
const double PHU_CAP_TOI_DA = 20000000;
const int DIEM_TOI_DA = 1000000000;
const double TIEN_MOI_DIEM = 10000;
const size_t SO_DONG_GIO_TOI_DA = 200;

// ==================== Cac ham kiem tra & chuan hoa du lieu ====================

// Cat bo khoang trang va tab o hai dau chuoi
string catKhoang(const string& chuoi) {
    size_t dau = chuoi.find_first_not_of(" \t");
    if (dau == string::npos) {
        return "";
    }
    size_t cuoi = chuoi.find_last_not_of(" \t");
    return chuoi.substr(dau, cuoi - dau + 1);
}

// Dem so ky tu UTF-8 (khong dem cac byte tiep noi 10xxxxxx)
size_t demKyTuUtf8(const string& chuoi) {
    size_t dem = 0;
    for (unsigned char c : chuoi) {
        if ((c & 0xC0) != 0x80) {
            dem++;
        }
    }
    return dem;
}

string doiChuThuongAscii(string chuoi) {
    for (char& c : chuoi) {
        c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
    }
    return chuoi;
}

void kiemTraChuoi(const string& giaTri, const string& tenTruong, bool laMa = false) {
    bool saiDoDai = giaTri.empty() || giaTri.size() > 160;
    bool chuaKyTuCam = giaTri.find_first_of("|;,\r\n") != string::npos;
    if (saiDoDai || chuaKyTuCam) {
        throw runtime_error(tenTruong + ": không để trống, tối đa 160 byte và không chứa | ; , hoặc xuống dòng.");
    }
    if (!laMa) {
        return;
    }
    for (unsigned char c : giaTri) {
        if (!isalnum(c) && c != '_' && c != '-') {
            throw runtime_error(tenTruong + " chỉ gồm chữ không dấu, chữ số, _ hoặc -.");
        }
    }
}

void kiemTraKhoang(double giaTri, double nhoNhat, double lonNhat,
                   const string& tenTruong, const string& moTaKhoang) {
    if (!isfinite(giaTri) || giaTri < nhoNhat || giaTri > lonNhat) {
        throw runtime_error(tenTruong + " phải nằm trong khoảng " + moTaKhoang + ".");
    }
}

bool dienThoaiHopLe(const string& sdt) {
    if (sdt.size() != 10 || sdt[0] != '0') {
        return false;
    }
    return all_of(sdt.begin(), sdt.end(), [](unsigned char c) {
        return isdigit(c) != 0;
    });
}

bool emailHopLe(const string& email) {
    if (email.size() < 6 || email.size() > 100) {
        return false;
    }
    size_t viTriAt = email.find('@');
    if (viTriAt == string::npos || viTriAt == 0 || email.find('@', viTriAt + 1) != string::npos) {
        return false;
    }

    string phanTen = email.substr(0, viTriAt);
    string tenMien = email.substr(viTriAt + 1);

    // Kiem tra phan truoc '@'
    if (phanTen.front() == '.' || phanTen.back() == '.' || phanTen.find("..") != string::npos) {
        return false;
    }
    for (unsigned char c : phanTen) {
        bool hopLe = isalnum(c) || c == '.' || c == '_' || c == '%' || c == '+' || c == '-';
        if (!hopLe) {
            return false;
        }
    }

    // Kiem tra ten mien sau '@'
    size_t viTriCham = tenMien.rfind('.');
    if (viTriCham == string::npos || viTriCham == 0 || tenMien.size() - viTriCham - 1 < 2) {
        return false;
    }
    if (tenMien.front() == '-' || tenMien.find("..") != string::npos ||
        tenMien.find(".-") != string::npos || tenMien.find("-.") != string::npos) {
        return false;
    }
    for (unsigned char c : tenMien) {
        if (!isalnum(c) && c != '.' && c != '-') {
            return false;
        }
    }
    for (size_t i = viTriCham + 1; i < tenMien.size(); ++i) {
        if (!isalpha(static_cast<unsigned char>(tenMien[i]))) {
            return false;
        }
    }
    return true;
}

void kiemTraHoTen(const string& hoTen, const string& tenTruong = "Họ và tên") {
    kiemTraChuoi(hoTen, tenTruong);
    size_t soKyTu = demKyTuUtf8(hoTen);
    if (soKyTu < 2 || soKyTu > 50) {
        throw runtime_error(tenTruong + " cần từ 2 đến 50 ký tự.");
    }
    for (unsigned char c : hoTen) {
        if (c < 0x80 && !isalpha(c) && c != ' ') {
            throw runtime_error(tenTruong + " chỉ gồm chữ cái và khoảng trắng (không chứa số hay ký hiệu).");
        }
    }
    if (hoTen.find("  ") != string::npos) {
        throw runtime_error(tenTruong + " không có hai khoảng trắng liền nhau.");
    }
}

void kiemTraGioiTinh(const string& gioiTinh) {
    if (gioiTinh != "Nam" && gioiTinh != "Nữ" && gioiTinh != "Nu" && gioiTinh != "Khác") {
        throw runtime_error("Hãy chọn giới tính hợp lệ (Nam, Nữ hoặc Khác).");
    }
}

void kiemTraChucVu(const string& chucVu) {
    kiemTraChuoi(chucVu, "Chức vụ");
    size_t soKyTu = demKyTuUtf8(chucVu);
    if (soKyTu < 2 || soKyTu > 50) {
        throw runtime_error("Chức vụ cần từ 2 đến 50 ký tự.");
    }
    for (unsigned char c : chucVu) {
        if (isdigit(c)) {
            throw runtime_error("Chức vụ không được chứa chữ số.");
        }
    }
}

// Sinh ma tu dong dang <tienTo>0001, <tienTo>0002... sao cho chua ton tai
string taoMaTuDong(const string& tienTo, const function<bool(const string&)>& daTonTai) {
    for (int stt = 1; stt < 1000000; ++stt) {
        ostringstream s;
        s << tienTo << setfill('0') << setw(4) << stt;
        if (!daTonTai(s.str())) {
            return s.str();
        }
    }
    return tienTo + "0001";
}

// Doi ngay dd/mm/yyyy sang so nguyen yyyymmdd de so sanh nhanh
long long khoaNgay(const string& ngay) {
    long long nam = stoll(ngay.substr(6));
    long long thang = stoll(ngay.substr(3, 2));
    long long ngayTrongThang = stoll(ngay.substr(0, 2));
    return nam * 10000 + thang * 100 + ngayTrongThang;
}

// Kiem tra dinh dang dd/mm/yyyy va ton tai thuc te tren lich (co tinh nam nhuan)
bool ngayHopLe(const string& ngay) {
    if (ngay.size() != 10 || ngay[2] != '/' || ngay[5] != '/') {
        return false;
    }
    for (size_t i = 0; i < 10; ++i) {
        if (i != 2 && i != 5 && !isdigit(static_cast<unsigned char>(ngay[i]))) {
            return false;
        }
    }

    int d = stoi(ngay.substr(0, 2));
    int m = stoi(ngay.substr(3, 2));
    int y = stoi(ngay.substr(6));
    if (y < 1900 || y > 9999 || m < 1 || m > 12) {
        return false;
    }

    int soNgayTrongThang[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    bool laNamNhuan = (y % 400 == 0) || (y % 4 == 0 && y % 100 != 0);
    if (laNamNhuan) {
        soNgayTrongThang[1] = 29;
    }
    return d >= 1 && d <= soNgayTrongThang[m - 1];
}

KhachHang chuanHoaKhach(const KhachHang& khach, const vector<KhachHang>& dsKhach,
                        const string& boQuaMa, bool kiemTraDinhDangSdt) {
    KhachHang hoSoSach(
        khach.getMa(),
        catKhoang(khach.getTen()),
        catKhoang(khach.getSoDienThoai()),
        khach.getGioiTinh(),
        khach.getDiemTichLuy(),
        catKhoang(khach.getEmail())
    );

    kiemTraHoTen(hoSoSach.getTen());
    kiemTraChuoi(hoSoSach.getSoDienThoai(), "Điện thoại");
    if (kiemTraDinhDangSdt && !dienThoaiHopLe(hoSoSach.getSoDienThoai())) {
        throw runtime_error("Số điện thoại phải gồm đúng 10 chữ số và bắt đầu bằng 0.");
    }
    if (hoSoSach.getEmail().empty()) {
        throw runtime_error("Email không được để trống.");
    }
    if (!emailHopLe(hoSoSach.getEmail())) {
        throw runtime_error("Email không hợp lệ (ví dụ đúng: ten@gmail.com).");
    }
    kiemTraGioiTinh(hoSoSach.getGioiTinh());
    kiemTraKhoang(hoSoSach.getDiemTichLuy(), 0, DIEM_TOI_DA, "Điểm tích lũy", "0 đến 1.000.000.000");

    // Kiem tra trung so dien thoai va email voi khach khac
    for (const KhachHang& khac : dsKhach) {
        if (khac.getMa() == boQuaMa) {
            continue;
        }
        if (khac.getSoDienThoai() == hoSoSach.getSoDienThoai()) {
            throw runtime_error("Số điện thoại đã được khách hàng " + khac.getMa() + " sử dụng.");
        }
        if (doiChuThuongAscii(khac.getEmail()) == doiChuThuongAscii(hoSoSach.getEmail())) {
            throw runtime_error("Email đã được khách hàng " + khac.getMa() + " sử dụng.");
        }
    }
    return hoSoSach;
}

NhanVien chuanHoaNhanVien(const NhanVien& nv, const vector<NhanVien>& dsNhanVien,
                          const string& boQuaMa, bool kiemTraDinhDangSdt) {
    NhanVien hoSoSach(
        nv.getMa(),
        catKhoang(nv.getTen()),
        catKhoang(nv.getSoDienThoai()),
        nv.getGioiTinh(),
        catKhoang(nv.getChucVu()),
        nv.getLuongCoBan(),
        nv.getPhuCap(),
        nv.getSoNgayCong(),
        nv.getSoNgayNghi()
    );

    kiemTraHoTen(hoSoSach.getTen());
    kiemTraChuoi(hoSoSach.getSoDienThoai(), "Điện thoại");
    if (kiemTraDinhDangSdt && !dienThoaiHopLe(hoSoSach.getSoDienThoai())) {
        throw runtime_error("Số điện thoại phải gồm đúng 10 chữ số và bắt đầu bằng 0.");
    }
    kiemTraGioiTinh(hoSoSach.getGioiTinh());
    kiemTraChucVu(hoSoSach.getChucVu());
    kiemTraKhoang(hoSoSach.getLuongCoBan(), LUONG_TOI_THIEU, LUONG_TOI_DA, "Lương cơ bản", "1.000.000 đến 100.000.000 đ");
    kiemTraKhoang(hoSoSach.getPhuCap(), 0, PHU_CAP_TOI_DA, "Phụ cấp", "0 đến 20.000.000 đ");
    kiemTraKhoang(hoSoSach.getSoNgayCong(), 0, 31, "Số ngày công", "0 đến 31 ngày");
    kiemTraKhoang(hoSoSach.getSoNgayNghi(), 0, 31, "Số ngày nghỉ", "0 đến 31 ngày");

    // Kiem tra trung so dien thoai voi nhan vien khac
    for (const NhanVien& khac : dsNhanVien) {
        if (khac.getMa() != boQuaMa && khac.getSoDienThoai() == hoSoSach.getSoDienThoai()) {
            throw runtime_error("Số điện thoại đã được nhân viên " + khac.getMa() + " sử dụng.");
        }
    }
    return hoSoSach;
}

// Xoa phan tu co ma khop trong vector; nem ngoai le neu khong tim thay
template <typename DanhSach, typename HamLayMa>
void xoaTheoMa(DanhSach& ds, const string& maCanXoa, HamLayMa layMa, const char* loiKhongThay) {
    auto it = find_if(ds.begin(), ds.end(), [&](const typename DanhSach::value_type& phanTu) {
        return layMa(phanTu) == maCanXoa;
    });
    if (it == ds.end()) {
        throw runtime_error(loiKhongThay);
    }
    ds.erase(it);
}

// Thong ke doanh thu cho tap hoa don thoa dieu kien loc va tim mon ban chay bang Max-Heap
BaoCaoKinhDoanh thongKeBaoCao(const vector<HoaDon>& dsHoaDon,
                              const function<bool(const HoaDon&)>& thoaDieuKien) {
    BaoCaoKinhDoanh ketQua;
    map<string, pair<string, int>> tongBanTheoMon;  // maMon -> {tenMon, tongSoLuong}

    for (const HoaDon& hoaDon : dsHoaDon) {
        if (!thoaDieuKien(hoaDon)) {
            continue;
        }
        ketQua.doanhThu += hoaDon.tongTien();
        ketQua.soHoaDon++;
        ketQua.hoaDon.push_back(hoaDon);

        for (const ChiTietHoaDon& chiTiet : hoaDon.getGioHang()) {
            tongBanTheoMon[chiTiet.maMon].first = chiTiet.tenMon;
            tongBanTheoMon[chiTiet.maMon].second += chiTiet.soLuong;
        }
    }

    // Dung HangDoiUuTien (Binary Max-Heap O(log N)) de lay ra mon ban chay nhat
    struct MonThongKe {
        string tenMon;
        int tongSoLuong;
    };
    auto soSanhSoLuong = [](const MonThongKe& a, const MonThongKe& b) {
        return a.tongSoLuong < b.tongSoLuong;
    };
    HangDoiUuTien<MonThongKe, decltype(soSanhSoLuong)> heapBanChay(soSanhSoLuong);

    for (const auto& muc : tongBanTheoMon) {
        heapBanChay.day({muc.second.first, muc.second.second});
    }
    if (!heapBanChay.rong()) {
        MonThongKe monDauBang = heapBanChay.lay();
        ketQua.monBanChay = monDauBang.tenMon + " (" + to_string(monDauBang.tongSoLuong) + ")";
    }
    return ketQua;
}

}  // namespace

// ==================== 1. Khoi tao & tien ich nghiep vu ====================

bool DichVuNhaHang::khoiTao() {
    docDuLieuTxt();
    docDonDat();
    canThietLap = !duLieu.quanLyTaiKhoan.docDuLieu();
    dongBoLienKetTaiKhoan();
    return canThietLap;
}

string DichVuNhaHang::ngayHomNay() {
    time_t bayGio = time(nullptr);
    tm* thoiGian = localtime(&bayGio);
    if (thoiGian == nullptr) {
        return "01/01/1970";
    }
    ostringstream s;
    s << setfill('0')
      << setw(2) << thoiGian->tm_mday << '/'
      << setw(2) << (thoiGian->tm_mon + 1) << '/'
      << setw(4) << (thoiGian->tm_year + 1900);
    return s.str();
}

string DichVuNhaHang::maHoaDonMoi() const {
    time_t bayGio = time(nullptr);
    tm* thoiGian = localtime(&bayGio);

    ostringstream tienTo;
    if (thoiGian != nullptr) {
        tienTo << "HD"
               << (thoiGian->tm_year + 1900)
               << setfill('0') << setw(2) << (thoiGian->tm_mon + 1)
               << setw(2) << thoiGian->tm_mday << '-';
    } else {
        tienTo << "HD-";
    }

    long long mocThoiGian = chrono::duration_cast<chrono::milliseconds>(
                                chrono::steady_clock::now().time_since_epoch())
                                .count();

    for (long long bu = 0; ; ++bu) {
        string maUngVien = tienTo.str() + to_string(mocThoiGian + bu);
        bool daTrung = any_of(duLieu.dsHoaDon.begin(), duLieu.dsHoaDon.end(),
                              [&](const HoaDon& hd) { return hd.getMa() == maUngVien; });
        if (!daTrung) {
            return maUngVien;
        }
    }
}

string DichVuNhaHang::maMonMoi(const string& loai) const {
    string tienTo = (loai == "Nuoc uong" || loai == "NUOC") ? "NU" : "MA";
    return taoMaTuDong(tienTo, [&](const string& ma) {
        return any_of(duLieu.dsMon.begin(), duLieu.dsMon.end(),
                      [&](const unique_ptr<Mon>& mon) { return mon->getMa() == ma; });
    });
}

TongGioHang DichVuNhaHang::tinhTamTinhGio(const vector<YeuCauMon>& gioHang, const string& maKhach) const {
    yeuCauDangNhap();
    TongGioHang ketQua;

    // Cong tien tung mon trong gio bang chi muc bang bam O(1)
    for (const YeuCauMon& muc : gioHang) {
        const size_t* viTri = duLieu.chiMucMon.tim(muc.maMon);
        if (viTri != nullptr && *viTri < duLieu.dsMon.size()) {
            ketQua.tamTinh += duLieu.dsMon[*viTri]->getGia() * muc.soLuong;
        }
    }

    // Xac dinh % giam gia theo hang thanh vien VIP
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

bool DichVuNhaHang::ngayDatHopLe(const string& ngay) const {
    return ngayHopLe(ngay) && khoaNgay(ngay) <= khoaNgay(ngayHomNay());
}

// ==================== 2. Phien dang nhap & phan quyen ====================

bool DichVuNhaHang::daDangNhap() const {
    return !duLieu.taiKhoanHienTai.tenDangNhap.empty();
}

bool DichVuNhaHang::laQuanLy() const {
    return daDangNhap() && phien().vaiTro == "QUANLY";
}

bool DichVuNhaHang::laKhachHang() const {
    return daDangNhap() && phien().vaiTro == "KHACHHANG";
}

const TaiKhoan& DichVuNhaHang::phien() const {
    return duLieu.taiKhoanHienTai;
}

void DichVuNhaHang::yeuCauDangNhap() const {
    if (!daDangNhap()) {
        throw runtime_error("Bạn cần đăng nhập để sử dụng chức năng này.");
    }
}

void DichVuNhaHang::yeuCauQuanLy() const {
    if (!laQuanLy()) {
        throw runtime_error("Chức năng này chỉ dành cho quản lý.");
    }
}

void DichVuNhaHang::yeuCauNhanSu() const {
    yeuCauDangNhap();
    if (phien().vaiTro != "QUANLY" && phien().vaiTro != "NHANVIEN") {
        throw runtime_error("Chức năng này chỉ dành cho nhân viên và quản lý.");
    }
}

void DichVuNhaHang::yeuCauNhanVien() const {
    yeuCauDangNhap();
    if (phien().vaiTro != "NHANVIEN") {
        throw runtime_error("Bán hàng và xử lý đơn đặt chỉ dành cho nhân viên.");
    }
}

bool DichVuNhaHang::dangNhap(const string& ten, const string& matKhau) {
    dangXuat();
    if (!duLieu.quanLyTaiKhoan.kiemTraMatKhau(ten, matKhau)) {
        return false;
    }

    const TaiKhoan* tk = duLieu.quanLyTaiKhoan.tim(ten);
    // Dam bao ho so lien ket cua nhan vien / khach hang van con ton tai
    if (tk->vaiTro == "NHANVIEN" && !tk->maLienKet.empty() && duLieu.timNhanVien(tk->maLienKet) == nullptr) {
        return false;
    }
    if (tk->vaiTro == "KHACHHANG" && !tk->maLienKet.empty() && duLieu.timKhach(tk->maLienKet) == nullptr) {
        return false;
    }

    duLieu.taiKhoanHienTai = *tk;
    return true;
}

void DichVuNhaHang::dangXuat() {
    duLieu.taiKhoanHienTai = TaiKhoan();
}

void DichVuNhaHang::taoTaiKhoan(const string& ten, const string& matKhau,
                                const string& xacNhan, const string& vaiTro, const string& maHoSo) {
    if (!canThietLap) {
        yeuCauQuanLy();
    }
    if (ten == "0") {
        throw runtime_error("Tên đăng nhập không được là 0.");
    }
    if (matKhau != xacNhan) {
        throw runtime_error("Hai mật khẩu không trùng nhau.");
    }
    if (canThietLap && vaiTro != "QUANLY") {
        throw runtime_error("Tài khoản đầu tiên phải là quản lý.");
    }

    string maLienKet;
    if (vaiTro == "NHANVIEN") {
        if (duLieu.timNhanVien(maHoSo) == nullptr) {
            throw runtime_error("Mã nhân viên không tồn tại. Hãy thêm hồ sơ nhân viên trước.");
        }
        maLienKet = maHoSo;
    } else if (vaiTro == "KHACHHANG") {
        if (duLieu.timKhach(maHoSo) == nullptr) {
            throw runtime_error("Mã khách hàng không tồn tại. Hãy thêm hồ sơ khách hàng trước.");
        }
        maLienKet = maHoSo;
    }

    duLieu.quanLyTaiKhoan.tao(ten, matKhau, vaiTro, maLienKet);
    if (!maLienKet.empty()) {
        luuThayDoi();
    }
    canThietLap = false;
}

string DichVuNhaHang::taoTaiKhoanNhanVien(const string& tenDangNhap, const string& matKhau,
                                          const string& xacNhan, const string& hoTen,
                                          const string& dienThoai, const string& gioiTinh,
                                          const string& chucVu, double luong, double phuCap) {
    yeuCauQuanLy();
    if (matKhau != xacNhan) {
        throw runtime_error("Hai mật khẩu không trùng nhau.");
    }
    if (tenDangNhap == "0") {
        throw runtime_error("Tên đăng nhập không được là 0.");
    }

    string maMoi = taoMaTuDong("NV", [&](const string& ma) {
        return duLieu.timNhanVien(ma) != nullptr;
    });
    NhanVien hoSo = chuanHoaNhanVien(
        NhanVien(maMoi, hoTen, dienThoai, gioiTinh, chucVu, luong, phuCap),
        duLieu.dsNhanVien, maMoi, true
    );
    TaiKhoan taiKhoan = duLieu.quanLyTaiKhoan.chuanBi(tenDangNhap, matKhau, "NHANVIEN", maMoi);

    // Chi them vao bo nho khi ca ho so lan tai khoan deu hop le
    duLieu.dsNhanVien.push_back(hoSo);
    duLieu.chiMucNhanVien.chen(maMoi, duLieu.dsNhanVien.size() - 1);
    duLieu.quanLyTaiKhoan.danhSach.push_back(taiKhoan);
    duLieu.quanLyTaiKhoan.chiMucTaiKhoan.chen(taiKhoan.tenDangNhap, duLieu.quanLyTaiKhoan.danhSach.size() - 1);

    luuThayDoi(true);
    return maMoi;
}

string DichVuNhaHang::taoTaiKhoanKhachHang(const string& tenDangNhap, const string& matKhau,
                                           const string& xacNhan, const string& hoTen,
                                           const string& dienThoai, const string& gioiTinh,
                                           const string& email) {
    if (matKhau != xacNhan) {
        throw runtime_error("Hai mật khẩu không trùng nhau.");
    }
    if (tenDangNhap == "0") {
        throw runtime_error("Tên đăng nhập không được là 0.");
    }

    string maMoi = taoMaTuDong("KH", [&](const string& ma) {
        return duLieu.timKhach(ma) != nullptr;
    });
    KhachHang hoSo = chuanHoaKhach(
        KhachHang(maMoi, hoTen, dienThoai, gioiTinh, 0, email),
        duLieu.dsKhachHang, maMoi, true
    );
    TaiKhoan taiKhoan = duLieu.quanLyTaiKhoan.chuanBi(tenDangNhap, matKhau, "KHACHHANG", maMoi);

    duLieu.dsKhachHang.push_back(hoSo);
    duLieu.chiMucKhachHang.chen(maMoi, duLieu.dsKhachHang.size() - 1);
    duLieu.quanLyTaiKhoan.danhSach.push_back(taiKhoan);
    duLieu.quanLyTaiKhoan.chiMucTaiKhoan.chen(taiKhoan.tenDangNhap, duLieu.quanLyTaiKhoan.danhSach.size() - 1);

    luuThayDoi(true);
    return maMoi;
}

string DichVuNhaHang::dangKyKhachHang(const string& hoTen, const string& dienThoai, const string& email,
                                      const string& gioiTinh, const string& tenDangNhap,
                                      const string& matKhau, const string& xacNhan) {
    if (canThietLap || duLieu.quanLyTaiKhoan.danhSach.empty()) {
        throw runtime_error("Nhà hàng cần tạo tài khoản quản lý đầu tiên trước.");
    }
    if (daDangNhap()) {
        throw runtime_error("Hãy đăng xuất trước khi đăng ký tài khoản mới.");
    }
    return taoTaiKhoanKhachHang(tenDangNhap, matKhau, xacNhan, hoTen, dienThoai, gioiTinh, email);
}

void DichVuNhaHang::doiMatKhau(const string& cu, const string& moi, const string& xacNhan) {
    yeuCauDangNhap();
    if (!duLieu.quanLyTaiKhoan.kiemTraMatKhau(phien().tenDangNhap, cu)) {
        throw runtime_error("Mật khẩu hiện tại chưa đúng.");
    }
    if (moi != xacNhan) {
        throw runtime_error("Hai mật khẩu mới không trùng nhau.");
    }
    if (moi == cu) {
        throw runtime_error("Mật khẩu mới phải khác mật khẩu hiện tại.");
    }
    duLieu.quanLyTaiKhoan.doiMatKhau(phien().tenDangNhap, moi);
}

void DichVuNhaHang::xoaTaiKhoanLienKet(const string& vaiTro, const string& maHoSo) {
    auto& dsTaiKhoan = duLieu.quanLyTaiKhoan.danhSach;
    auto moi = remove_if(dsTaiKhoan.begin(), dsTaiKhoan.end(), [&](const TaiKhoan& tk) {
        return tk.vaiTro == vaiTro && tk.maLienKet == maHoSo;
    });
    dsTaiKhoan.erase(moi, dsTaiKhoan.end());
    duLieu.quanLyTaiKhoan.capNhatChiMuc();
}

// ==================== 3. Quan ly khach hang & nhan vien ====================

const vector<KhachHang>& DichVuNhaHang::khachHang() const {
    yeuCauNhanSu();
    return duLieu.dsKhachHang;
}

const vector<NhanVien>& DichVuNhaHang::nhanVien() const {
    yeuCauQuanLy();
    return duLieu.dsNhanVien;
}

void DichVuNhaHang::luuKhachHang(const KhachHang& khach, bool themMoi) {
    yeuCauNhanSu();
    kiemTraChuoi(khach.getMa(), "Mã khách hàng", true);

    KhachHang* banCu = duLieu.timKhach(khach.getMa());
    if (themMoi && banCu != nullptr) {
        throw runtime_error("Mã khách hàng đã tồn tại.");
    }
    if (!themMoi && banCu == nullptr) {
        throw runtime_error("Không tìm thấy khách hàng cần sửa.");
    }

    bool coDoiSdt = (banCu == nullptr) || (banCu->getSoDienThoai() != catKhoang(khach.getSoDienThoai()));
    KhachHang hoSoSach = chuanHoaKhach(khach, duLieu.dsKhachHang, khach.getMa(), coDoiSdt);

    if (banCu != nullptr) {
        *banCu = hoSoSach;
    } else {
        duLieu.dsKhachHang.push_back(hoSoSach);
        duLieu.chiMucKhachHang.chen(hoSoSach.getMa(), duLieu.dsKhachHang.size() - 1);
    }
    luuThayDoi();
}

void DichVuNhaHang::luuNhanVien(const NhanVien& nv, bool themMoi) {
    yeuCauQuanLy();
    kiemTraChuoi(nv.getMa(), "Mã nhân viên", true);

    NhanVien* banCu = duLieu.timNhanVien(nv.getMa());
    if (themMoi && banCu != nullptr) {
        throw runtime_error("Mã nhân viên đã tồn tại.");
    }
    if (!themMoi && banCu == nullptr) {
        throw runtime_error("Không tìm thấy nhân viên cần sửa.");
    }

    bool coDoiSdt = (banCu == nullptr) || (banCu->getSoDienThoai() != catKhoang(nv.getSoDienThoai()));
    NhanVien hoSoSach = chuanHoaNhanVien(nv, duLieu.dsNhanVien, nv.getMa(), coDoiSdt);

    if (banCu != nullptr) {
        *banCu = hoSoSach;
    } else {
        duLieu.dsNhanVien.push_back(hoSoSach);
        duLieu.chiMucNhanVien.chen(hoSoSach.getMa(), duLieu.dsNhanVien.size() - 1);
    }
    luuThayDoi();
}

void DichVuNhaHang::xoaKhachHang(const string& ma) {
    yeuCauNhanSu();
    xoaTheoMa(duLieu.dsKhachHang, ma,
              [](const KhachHang& k) { return k.getMa(); },
              "Không tìm thấy khách hàng.");
    duLieu.capNhatChiMucKhach();
    xoaTaiKhoanLienKet("KHACHHANG", ma);
    luuThayDoi(true);
}

void DichVuNhaHang::xoaNhanVien(const string& ma) {
    yeuCauQuanLy();
    xoaTheoMa(duLieu.dsNhanVien, ma,
              [](const NhanVien& n) { return n.getMa(); },
              "Không tìm thấy nhân viên.");
    duLieu.capNhatChiMucNhanVien();

    // Xoa dong thoi cac muc phan cong va tai khoan cua nhan vien bi xoa
    auto& dsPC = duLieu.dsPhanCong;
    dsPC.erase(remove_if(dsPC.begin(), dsPC.end(), [&](const PhanCong& pc) {
        return pc.maNhanVien == ma;
    }), dsPC.end());

    xoaTaiKhoanLienKet("NHANVIEN", ma);
    luuThayDoi(true);
}

// ==================== 4. Quan ly thuc don & ton kho ====================

const vector<unique_ptr<Mon>>& DichVuNhaHang::thucDon() const {
    yeuCauDangNhap();
    return duLieu.dsMon;
}

string DichVuNhaHang::luuMon(const DuLieuMon& mon, bool themMoi) {
    yeuCauQuanLy();

    string maLuu = themMoi ? maMonMoi(mon.loai) : mon.ma;
    string tenMon = catKhoang(mon.ten);

    kiemTraChuoi(maLuu, "Mã món", true);
    kiemTraChuoi(tenMon, "Tên món");
    if (demKyTuUtf8(tenMon) < 2 || demKyTuUtf8(tenMon) > 100) {
        throw runtime_error("Tên món cần từ 2 đến 100 ký tự.");
    }
    kiemTraKhoang(mon.gia, GIA_MON_TOI_THIEU, GIA_MON_TOI_DA, "Giá", "1.000 đến 10.000.000 đ");
    if (floor(mon.gia) != mon.gia) {
        throw runtime_error("Giá phải là số nguyên (đơn vị đồng).");
    }
    kiemTraKhoang(mon.tonKho, 0, TON_KHO_TOI_DA, "Tồn kho", "0 đến 100.000");
    if (mon.hinhAnh.size() > 500) {
        throw runtime_error("Đường dẫn hình ảnh quá dài (tối đa 500 ký tự).");
    }
    if (mon.loai != "Mon an" && mon.loai != "Nuoc uong") {
        throw runtime_error("Loại món không hợp lệ.");
    }

    // Khong cho phep trung ten trong cung nhom (Mon an / Nuoc uong)
    for (const auto& monKhac : duLieu.dsMon) {
        bool khacMa = monKhac->getMa() != maLuu;
        bool cungLoai = monKhac->getLoai() == mon.loai;
        bool trungTen = doiChuThuongAscii(catKhoang(monKhac->getTen())) == doiChuThuongAscii(tenMon);
        if (khacMa && cungLoai && trungTen) {
            throw runtime_error("Tên món đã có trong thực đơn (" + monKhac->getMa() + ").");
        }
    }

    // Kiem tra thuoc tinh rieng theo loai mon va tao doi tuong da hinh
    bool laMonAn = (mon.loai == "Mon an");
    string moTaKem = catKhoang(laMonAn ? mon.monKem : mon.toppingKem);
    string tenTruong = laMonAn ? "Món ăn kèm" : "Topping kèm";
    kiemTraChuoi(moTaKem, tenTruong);
    if (demKyTuUtf8(moTaKem) < 2 || demKyTuUtf8(moTaKem) > 60) {
        throw runtime_error(tenTruong + " cần từ 2 đến 60 ký tự.");
    }

    unique_ptr<Mon> monMoi;
    if (laMonAn) {
        monMoi = make_unique<MonAn>(maLuu, tenMon, mon.gia, mon.tonKho, moTaKem, mon.monChay);
    } else {
        monMoi = make_unique<NuocUong>(maLuu, tenMon, mon.gia, mon.tonKho, moTaKem, mon.coCon);
    }
    monMoi->setHinhAnh(LuuTru::luuAnhMon(mon.hinhAnh));

    // Cap nhat neu da co, nguoc lai them moi vao cuoi danh sach
    for (unique_ptr<Mon>& monCu : duLieu.dsMon) {
        if (monCu->getMa() == maLuu) {
            if (themMoi) {
                throw runtime_error("Mã món đã tồn tại.");
            }
            monCu = move(monMoi);
            luuThayDoi();
            return maLuu;
        }
    }
    if (!themMoi) {
        throw runtime_error("Không tìm thấy món cần sửa.");
    }

    duLieu.dsMon.push_back(move(monMoi));
    duLieu.chiMucMon.chen(maLuu, duLieu.dsMon.size() - 1);
    luuThayDoi();
    return maLuu;
}

void DichVuNhaHang::xoaMon(const string& ma) {
    yeuCauQuanLy();
    xoaTheoMa(duLieu.dsMon, ma,
              [](const unique_ptr<Mon>& m) { return m->getMa(); },
              "Không tìm thấy món.");
    duLieu.capNhatChiMucMon();
    luuThayDoi();
}

void DichVuNhaHang::nhapKho(const string& ma, int soLuong) {
    yeuCauQuanLy();
    Mon* mon = duLieu.timMon(ma);
    if (mon == nullptr) {
        throw runtime_error("Chọn món cần nhập kho.");
    }
    if (soLuong < 1 || soLuong > TON_KHO_TOI_DA - mon->getTonKho()) {
        throw runtime_error("Số lượng nhập phải từ 1 và tổng tồn kho sau khi nhập không vượt 100.000.");
    }
    mon->congTonKho(soLuong);
    luuThayDoi();
}

// ==================== 5. Quan ly ban an & phan cong nhiem vu ====================

const vector<Ban>& DichVuNhaHang::danhSachBan() const {
    yeuCauDangNhap();
    return duLieu.dsBan;
}

string DichVuNhaHang::luuBan(const Ban& ban, bool themMoi) {
    yeuCauQuanLy();

    string maLuu = themMoi
        ? taoMaTuDong("B", [&](const string& ma) { return duLieu.timBan(ma) != nullptr; })
        : catKhoang(ban.maBan);
    string tenLuu = catKhoang(ban.tenBan);

    kiemTraChuoi(maLuu, "Mã bàn", true);
    kiemTraChuoi(tenLuu, "Tên bàn");
    kiemTraKhoang(ban.soGhe, 1, 30, "Số ghế", "1 đến 30 ghế");

    Ban* banCu = duLieu.timBan(maLuu);
    if (themMoi && banCu != nullptr) {
        throw runtime_error("Mã bàn đã tồn tại.");
    }
    if (!themMoi && banCu == nullptr) {
        throw runtime_error("Không tìm thấy bàn cần sửa.");
    }

    string trangThai = (ban.trangThai == "CO_NGUOI") ? "CO_NGUOI" : "TRONG";
    Ban banMoi{maLuu, tenLuu, ban.soGhe, trangThai};

    if (banCu != nullptr) {
        *banCu = banMoi;
    } else {
        duLieu.dsBan.push_back(banMoi);
        duLieu.chiMucBan.chen(maLuu, duLieu.dsBan.size() - 1);
    }
    luuThayDoi();
    return maLuu;
}

void DichVuNhaHang::xoaBan(const string& maBan) {
    yeuCauQuanLy();
    Ban* ban = duLieu.timBan(maBan);
    if (ban == nullptr) {
        throw runtime_error("Không tìm thấy bàn cần xóa.");
    }
    if (ban->trangThai == "CO_NGUOI") {
        throw runtime_error("Không thể xóa bàn đang có người.");
    }
    xoaTheoMa(duLieu.dsBan, maBan,
              [](const Ban& b) { return b.maBan; },
              "Không tìm thấy bàn cần xóa.");
    duLieu.capNhatChiMucBan();
    luuThayDoi();
}

void DichVuNhaHang::doiTrangThaiBan(const string& maBan, const string& trangThaiMoi) {
    yeuCauNhanSu();
    if (trangThaiMoi != "TRONG" && trangThaiMoi != "CO_NGUOI") {
        throw runtime_error("Trạng thái bàn không hợp lệ.");
    }
    Ban* ban = duLieu.timBan(maBan);
    if (ban == nullptr) {
        throw runtime_error("Không tìm thấy bàn.");
    }
    ban->trangThai = trangThaiMoi;
    luuThayDoi();
}

void DichVuNhaHang::chuyenBan(const string& maBanCu, const string& maBanMoi) {
    yeuCauNhanSu();
    if (maBanCu == maBanMoi) {
        throw runtime_error("Hãy chọn bàn đích khác bàn hiện tại.");
    }

    Ban* banNguon = duLieu.timBan(maBanCu);
    Ban* banDich = duLieu.timBan(maBanMoi);
    if (banNguon == nullptr || banDich == nullptr) {
        throw runtime_error("Không tìm thấy bàn nguồn hoặc bàn đích.");
    }
    if (banNguon->trangThai != "CO_NGUOI") {
        throw runtime_error("Chỉ có thể chuyển từ bàn đang có người.");
    }
    if (banDich->trangThai != "TRONG") {
        throw runtime_error("Bàn đích phải đang trống.");
    }

    banNguon->trangThai = "TRONG";
    banDich->trangThai = "CO_NGUOI";

    // Cap nhat lai ma ban cho cac don dat dang CHO gan voi ban cu
    for (DonDatMon& don : cacDonDat) {
        if (don.trangThai == "CHO" && don.duTinh.getMaBan() == maBanCu) {
            don.duTinh.setMaBan(maBanMoi);
        }
    }
    luuThayDoi();
}

vector<PhanCong> DichVuNhaHang::danhSachPhanCong() const {
    yeuCauNhanSu();
    if (laQuanLy()) {
        return duLieu.dsPhanCong;
    }

    // Nhan vien chi xem cac nhiem vu duoc giao cho minh
    vector<PhanCong> ketQua;
    for (const PhanCong& pc : duLieu.dsPhanCong) {
        if (pc.maNhanVien == phien().maLienKet) {
            ketQua.push_back(pc);
        }
    }
    return ketQua;
}

string DichVuNhaHang::luuPhanCong(const PhanCong& pc, bool themMoi) {
    yeuCauQuanLy();

    string maLuu = themMoi
        ? taoMaTuDong("PC", [&](const string& ma) {
              return any_of(duLieu.dsPhanCong.begin(), duLieu.dsPhanCong.end(),
                            [&](const PhanCong& x) { return x.maPhanCong == ma; });
          })
        : catKhoang(pc.maPhanCong);

    string maNV = catKhoang(pc.maNhanVien);
    string nhiemVu = catKhoang(pc.nhiemVu);
    string ngayGiao = catKhoang(pc.ngayPhanCong.empty() ? ngayHomNay() : pc.ngayPhanCong);

    kiemTraChuoi(maLuu, "Mã phân công", true);
    if (duLieu.timNhanVien(maNV) == nullptr) {
        throw runtime_error("Mã nhân viên không tồn tại.");
    }
    kiemTraChuoi(nhiemVu, "Nhiệm vụ");
    if (demKyTuUtf8(nhiemVu) < 3 || demKyTuUtf8(nhiemVu) > 120) {
        throw runtime_error("Nhiệm vụ cần từ 3 đến 120 ký tự.");
    }
    if (!ngayHopLe(ngayGiao)) {
        throw runtime_error("Ngày phân công phải đúng định dạng dd/mm/yyyy.");
    }

    PhanCong banMoi{maLuu, maNV, nhiemVu, ngayGiao};
    if (themMoi) {
        duLieu.dsPhanCong.push_back(banMoi);
    } else {
        auto it = find_if(duLieu.dsPhanCong.begin(), duLieu.dsPhanCong.end(),
                          [&](const PhanCong& x) { return x.maPhanCong == maLuu; });
        if (it == duLieu.dsPhanCong.end()) {
            throw runtime_error("Không tìm thấy mục phân công cần sửa.");
        }
        *it = banMoi;
    }
    luuThayDoi();
    return maLuu;
}

void DichVuNhaHang::xoaPhanCong(const string& maPhanCong) {
    yeuCauQuanLy();
    xoaTheoMa(duLieu.dsPhanCong, maPhanCong,
              [](const PhanCong& x) { return x.maPhanCong; },
              "Không tìm thấy mục phân công.");
    luuThayDoi();
}

// ==================== 6. Ban hang tai quay & ho so khach hang ====================

const KhachHang& DichVuNhaHang::hoSoCuaToi() const {
    if (!laKhachHang()) {
        throw runtime_error("Bạn cần đăng nhập tài khoản khách hàng.");
    }

    string maCanTim = phien().maLienKet.empty() ? phien().tenDangNhap : phien().maLienKet;
    const size_t* viTri = duLieu.chiMucKhachHang.tim(maCanTim);
    if (viTri != nullptr && *viTri < duLieu.dsKhachHang.size()) {
        return duLieu.dsKhachHang[*viTri];
    }

    static KhachHang hoSoMacDinh;
    hoSoMacDinh = KhachHang(maCanTim, phien().tenDangNhap, "", "Khác", 0, "");
    return hoSoMacDinh;
}

vector<HoaDon> DichVuNhaHang::hoaDonCuaToi() const {
    const string& maKH = hoSoCuaToi().getMa();
    vector<HoaDon> ketQua;
    for (const HoaDon& hd : duLieu.dsHoaDon) {
        if (hd.getMaKhachHang() == maKH) {
            ketQua.push_back(hd);
        }
    }
    return ketQua;
}

HoaDon DichVuNhaHang::hoaDonDuocXem(const string& maHoaDon) const {
    yeuCauDangNhap();
    if (!laQuanLy() && !laKhachHang()) {
        throw runtime_error("Bạn không có quyền xem lịch sử hóa đơn.");
    }

    string maKH = laKhachHang() ? hoSoCuaToi().getMa() : "";
    for (const HoaDon& hd : duLieu.dsHoaDon) {
        if (hd.getMa() != maHoaDon) {
            continue;
        }
        if (laQuanLy() || hd.getMaKhachHang() == maKH) {
            return hd;
        }
        break;
    }
    throw runtime_error("Không tìm thấy hóa đơn hoặc bạn không có quyền xem hóa đơn này.");
}

HoaDon DichVuNhaHang::lapDuTinh(const string& ma, const string& ngay, const string& khach,
                                const vector<YeuCauMon>& gioHang) {
    if (gioHang.empty() || gioHang.size() > SO_DONG_GIO_TOI_DA) {
        throw runtime_error("Giỏ hàng cần có từ 1 đến 200 lựa chọn món.");
    }

    KhachHang* hoSoKhach = duLieu.timKhach(khach);
    if (!khach.empty() && hoSoKhach == nullptr) {
        throw runtime_error("Khách hàng đã bị xóa. Hãy chọn lại.");
    }

    HoaDon hoaDon(ma, ngay, khach, "");
    map<string, int> tongSoLuongTheoMon;  // Cong don so luong cung ma (khac size) de so voi ton kho

    for (const YeuCauMon& muc : gioHang) {
        Mon* mon = duLieu.timMon(muc.maMon);
        if (mon == nullptr || muc.soLuong < 1 || muc.soLuong > DIEM_TOI_DA) {
            throw runtime_error("Món hoặc số lượng trong giỏ không hợp lệ.");
        }
        int conLai = mon->getTonKho() - tongSoLuongTheoMon[muc.maMon];
        if (muc.soLuong > conLai) {
            throw runtime_error("Không đủ tồn kho cho món: " + mon->getTen());
        }
        tongSoLuongTheoMon[muc.maMon] += muc.soLuong;

        string tenHienThi = mon->getTen();
        if (mon->getLoai() == "Nuoc uong") {
            if (muc.sizeLy != "S" && muc.sizeLy != "M" && muc.sizeLy != "L") {
                throw runtime_error("Size nước uống không hợp lệ.");
            }
            tenHienThi += " (Size " + muc.sizeLy + ")";
        }
        hoaDon.themMon({muc.maMon, tenHienThi, muc.soLuong, mon->getGia()});
    }

    if (hoSoKhach != nullptr) {
        hoaDon.setGiamGia(hoSoKhach->getPhanTramGiam());
    }
    if (hoaDon.tamTinh() <= 0) {
        throw runtime_error("Hóa đơn cần có tổng tiền lớn hơn 0.");
    }
    if (hoSoKhach != nullptr && hoaDon.tongTien() / TIEN_MOI_DIEM > DIEM_TOI_DA - hoSoKhach->getDiemTichLuy()) {
        throw runtime_error("Điểm tích lũy vượt giới hạn.");
    }
    return hoaDon;
}

HoaDon DichVuNhaHang::xemTruocHoaDon(const string& ma, const string& ngay, const string& khach,
                                     const string&, const vector<YeuCauMon>& gioHang, const string& maBan) {
    yeuCauNhanVien();
    kiemTraChuoi(ma, "Mã hóa đơn", true);

    if (!ngayHopLe(ngay)) {
        throw runtime_error("Ngày phải có dạng dd/mm/yyyy và tồn tại trên lịch.");
    }
    if (!ngayDatHopLe(ngay)) {
        throw runtime_error("Ngày lập hóa đơn không được sau hôm nay.");
    }
    if (!maBan.empty() && duLieu.timBan(maBan) == nullptr) {
        throw runtime_error("Mã bàn không tồn tại.");
    }
    for (const HoaDon& hd : duLieu.dsHoaDon) {
        if (hd.getMa() == ma) {
            throw runtime_error("Mã hóa đơn đã tồn tại.");
        }
    }

    string nguoiBan = phien().maLienKet.empty() ? phien().tenDangNhap : phien().maLienKet;
    HoaDon duTinh = lapDuTinh(ma, ngay, khach, gioHang);

    HoaDon hoaDon(ma, ngay, khach, nguoiBan, maBan);
    for (const ChiTietHoaDon& chiTiet : duTinh.getGioHang()) {
        hoaDon.themMon(chiTiet);
    }
    if (KhachHang* hoSoKhach = duLieu.timKhach(khach)) {
        hoaDon.setGiamGia(hoSoKhach->getPhanTramGiam());
    }
    return hoaDon;
}

// Tru ton kho, cong diem thanh vien, giai phong ban va ghi nhan hoa don vao bo nho
void DichVuNhaHang::hoanTatThanhToan(const HoaDon& hoaDon, const vector<YeuCauMon>& gioHang) {
    for (const YeuCauMon& muc : gioHang) {
        duLieu.timMon(muc.maMon)->truTonKho(muc.soLuong);
    }
    if (KhachHang* khach = duLieu.timKhach(hoaDon.getMaKhachHang())) {
        int diemCong = static_cast<int>(hoaDon.tongTien() / TIEN_MOI_DIEM);
        khach->congDiem(diemCong);
    }
    if (!hoaDon.getMaBan().empty()) {
        if (Ban* ban = duLieu.timBan(hoaDon.getMaBan())) {
            ban->trangThai = "TRONG";
        }
    }
    duLieu.dsHoaDon.push_back(hoaDon);
}

HoaDon DichVuNhaHang::thanhToan(const string& ma, const string& ngay, const string& khach,
                                const string& nhanVien, const vector<YeuCauMon>& gioHang, const string& maBan) {
    HoaDon hoaDon = xemTruocHoaDon(ma, ngay, khach, nhanVien, gioHang, maBan);
    hoanTatThanhToan(hoaDon, gioHang);
    luuThayDoi();
    return hoaDon;
}

// ==================== 8. Bao cao & thong ke doanh thu ====================

BaoCaoKinhDoanh DichVuNhaHang::baoCao(const string& phamVi) const {
    yeuCauQuanLy();
    if (!phamVi.empty()) {
        string ngayKiemTra = (phamVi.size() == 7) ? ("01/" + phamVi) : phamVi;
        if (!ngayHopLe(ngayKiemTra)) {
            throw runtime_error("Bộ lọc là dd/mm/yyyy, mm/yyyy hoặc để trống.");
        }
    }

    return thongKeBaoCao(duLieu.dsHoaDon, [&](const HoaDon& hd) {
        if (phamVi.empty()) {
            return true;
        }
        if (phamVi.size() == 7 && hd.getNgayLap().size() == 10) {
            return hd.getNgayLap().substr(3) == phamVi;  // Loc theo mm/yyyy
        }
        return hd.getNgayLap() == phamVi;  // Loc theo dd/mm/yyyy
    });
}

BaoCaoKinhDoanh DichVuNhaHang::baoCaoTheoKhoang(const string& tuNgayRaw, const string& denNgayRaw) const {
    yeuCauQuanLy();
    string tuNgay = catKhoang(tuNgayRaw);
    string denNgay = catKhoang(denNgayRaw);

    if (tuNgay.empty() || denNgay.empty()) {
        return baoCao(tuNgay.empty() ? denNgay : tuNgay);
    }
    if (!ngayHopLe(tuNgay) || !ngayHopLe(denNgay)) {
        throw runtime_error("Từ ngày và Đến ngày phải đúng định dạng dd/mm/yyyy.");
    }

    long long mocTu = khoaNgay(tuNgay);
    long long mocDen = khoaNgay(denNgay);
    if (mocTu > mocDen) {
        throw runtime_error("Từ ngày không được sau Đến ngày.");
    }

    return thongKeBaoCao(duLieu.dsHoaDon, [&](const HoaDon& hd) {
        if (!ngayHopLe(hd.getNgayLap())) {
            return false;
        }
        long long mocHoaDon = khoaNgay(hd.getNgayLap());
        return mocHoaDon >= mocTu && mocHoaDon <= mocDen;
    });
}

DoanhThuNam DichVuNhaHang::doanhThuTheoNam(int nam) const {
    yeuCauQuanLy();
    if (nam < 1900 || nam > 9999) {
        throw runtime_error("Năm báo cáo không hợp lệ.");
    }

    DoanhThuNam ketQua;
    ketQua.cacNam.push_back(nam);

    for (const HoaDon& hd : duLieu.dsHoaDon) {
        const string& ngay = hd.getNgayLap();
        double tien = hd.tongTien();
        if (!ngayHopLe(ngay) || !isfinite(tien) || tien < 0) {
            ketQua.soHoaDonBoQua++;
            continue;
        }

        int namDon = stoi(ngay.substr(6));
        int thangDon = stoi(ngay.substr(3, 2));
        ketQua.cacNam.push_back(namDon);

        if (namDon == nam) {
            ketQua.cacThang[thangDon - 1] += tien;
            ketQua.tongTien += tien;
            ketQua.soHoaDon++;
        }
    }

    quickSort(ketQua.cacNam, [](int a, int b) { return a > b; });
    ketQua.cacNam.erase(unique(ketQua.cacNam.begin(), ketQua.cacNam.end()), ketQua.cacNam.end());
    return ketQua;
}

// ==================== 9. Doc & ghi dong bo 12 tep TXT chuan 3NF ====================

void DichVuNhaHang::dongBoLienKetTaiKhoan() {
    for (TaiKhoan& tk : duLieu.quanLyTaiKhoan.danhSach) {
        auto it = lienKetTaiKhoanDoc.find(tk.tenDangNhap);
        tk.maLienKet = (it != lienKetTaiKhoanDoc.end()) ? it->second : "";
    }
}

void DichVuNhaHang::luuThayDoi(bool kemTaiKhoan) {
    // Lap bang tra nguoc maHoSo -> tenDangNhap de ghi khoa ngoai vao KhachHang.txt / NhanVien.txt
    map<string, string> taiKhoanCuaKhach;
    map<string, string> taiKhoanCuaNV;
    for (const TaiKhoan& tk : duLieu.quanLyTaiKhoan.danhSach) {
        if (tk.maLienKet.empty()) {
            continue;
        }
        if (tk.vaiTro == "KHACHHANG") {
            taiKhoanCuaKhach[tk.maLienKet] = tk.tenDangNhap;
        } else if (tk.vaiTro == "NHANVIEN") {
            taiKhoanCuaNV[tk.maLienKet] = tk.tenDangNhap;
        }
    }

    LuuTru::CacDong dsMon, dsMonAn, dsNuocUong, dsKhach, dsNV, dsHD, dsChiTietHD, dsBan, dsPhanCong;

    for (const auto& mon : duLieu.dsMon) {
        dsMon.push_back(mon->cacCot());
        if (mon->getLoai() == "Nuoc uong") {
            dsNuocUong.push_back(mon->cacCotChiTiet());
        } else {
            dsMonAn.push_back(mon->cacCotChiTiet());
        }
    }

    for (const auto& khach : duLieu.dsKhachHang) {
        LuuTru::Dong cot = khach.cacCot();
        auto it = taiKhoanCuaKhach.find(khach.getMa());
        cot.push_back(it != taiKhoanCuaKhach.end() ? it->second : "");
        dsKhach.push_back(cot);
    }

    for (const auto& nv : duLieu.dsNhanVien) {
        LuuTru::Dong cot = nv.cacCot();
        auto it = taiKhoanCuaNV.find(nv.getMa());
        cot.push_back(it != taiKhoanCuaNV.end() ? it->second : "");
        dsNV.push_back(cot);
    }

    for (const auto& hd : duLieu.dsHoaDon) {
        dsHD.push_back(hd.cacCot());
        for (const auto& dongChiTiet : hd.cacDongChiTiet()) {
            dsChiTietHD.push_back(dongChiTiet);
        }
    }

    for (const auto& ban : duLieu.dsBan) {
        dsBan.push_back(ban.cacCot());
    }
    for (const auto& pc : duLieu.dsPhanCong) {
        dsPhanCong.push_back(pc.cacCot());
    }

    vector<pair<LuuTru::Bang, LuuTru::CacDong>> cacBangCanLuu = {
        {LuuTru::Mon, dsMon},
        {LuuTru::MonAn, dsMonAn},
        {LuuTru::NuocUong, dsNuocUong},
        {LuuTru::KhachHang, dsKhach},
        {LuuTru::NhanVien, dsNV},
        {LuuTru::HoaDon, dsHD},
        {LuuTru::ChiTietHoaDon, dsChiTietHD},
        {LuuTru::DonDat, noiDungDonDat()},
        {LuuTru::ChiTietDonDat, noiDungChiTietDonDat()},
        {LuuTru::Ban, dsBan},
        {LuuTru::PhanCong, dsPhanCong}
    };
    if (kemTaiKhoan) {
        cacBangCanLuu.emplace_back(
            LuuTru::TaiKhoan,
            duLieu.quanLyTaiKhoan.cacDongTaiKhoan(duLieu.quanLyTaiKhoan.danhSach)
        );
    }

    try {
        LuuTru::luu(cacBangCanLuu);
    } catch (...) {
        // Khoi phuc lai trang thai bo nho theo du lieu tren dia neu ghi tep that bai
        docDuLieuTxt();
        docDonDat();
        if (kemTaiKhoan) {
            duLieu.quanLyTaiKhoan.docDuLieu();
        }
        dongBoLienKetTaiKhoan();
        throw;
    }
}

void DichVuNhaHang::docDuLieuTxt() {
    duLieu.dsKhachHang.clear();
    duLieu.dsNhanVien.clear();
    duLieu.dsMon.clear();
    duLieu.dsHoaDon.clear();
    duLieu.dsBan.clear();
    duLieu.dsPhanCong.clear();
    lienKetTaiKhoanDoc.clear();

    // 1. Doc bang phu MonAn.txt & NuocUong.txt roi ghep vao bang chinh Mon.txt
    auto docBangPhuMon = [](LuuTru::Bang bang) {
        map<string, pair<string, bool>> ketQua;
        for (const auto& dong : LuuTru::doc(bang)) {
            if (dong.size() >= 3 && !dong[0].empty()) {
                string moTaKem = dong[1].empty() ? "Không" : dong[1];
                bool coThuocTinh = LuuTru::docSoNguyen(dong[2]) != 0;
                ketQua[dong[0]] = {moTaKem, coThuocTinh};
            }
        }
        return ketQua;
    };
    auto chiTietMonAn = docBangPhuMon(LuuTru::MonAn);
    auto chiTietNuoc = docBangPhuMon(LuuTru::NuocUong);

    for (const auto& dong : LuuTru::doc(LuuTru::Mon)) {
        if (dong.size() < 6 || dong[0].empty()) {
            continue;
        }
        const string& maMon = dong[0];
        bool laNuoc = (dong[1] == "NUOC");
        const string& tenMon = dong[2];
        double giaBan = LuuTru::docSoThuc(dong[3]);
        int tonKho = LuuTru::docSoNguyen(dong[4]);
        const string& anhMon = dong[5];

        const auto& bangPhu = laNuoc ? chiTietNuoc : chiTietMonAn;
        auto it = bangPhu.find(maMon);
        string moTaKem = (it != bangPhu.end()) ? it->second.first : "Không";
        bool coThuocTinh = (it != bangPhu.end()) ? it->second.second : false;

        unique_ptr<Mon> mon;
        if (laNuoc) {
            mon = make_unique<NuocUong>(maMon, tenMon, giaBan, tonKho, moTaKem, coThuocTinh);
        } else {
            mon = make_unique<MonAn>(maMon, tenMon, giaBan, tonKho, moTaKem, coThuocTinh);
        }
        mon->setHinhAnh(LuuTru::luuAnhMon(anhMon));
        duLieu.dsMon.push_back(move(mon));
    }

    // 2. Doc danh sach khach hang va ghi nhan khoa ngoai tenDangNhap
    for (const auto& dong : LuuTru::doc(LuuTru::KhachHang)) {
        if (dong.size() < 6 || dong[0].empty()) {
            continue;
        }
        string gioiTinh = dong[3].empty() ? "Khác" : dong[3];
        int diem = LuuTru::docSoNguyen(dong[4]);
        duLieu.dsKhachHang.emplace_back(dong[0], dong[1], dong[2], gioiTinh, diem, dong[5]);
        if (dong.size() >= 7 && !dong[6].empty()) {
            lienKetTaiKhoanDoc[dong[6]] = dong[0];
        }
    }

    // 3. Doc danh sach nhan vien (gom ngay cong, ngay nghi va khoa ngoai tenDangNhap)
    for (const auto& dong : LuuTru::doc(LuuTru::NhanVien)) {
        if (dong.size() < 7 || dong[0].empty()) {
            continue;
        }
        string gioiTinh = dong[3].empty() ? "Khác" : dong[3];
        double luong = LuuTru::docSoThuc(dong[5]);
        double phuCap = LuuTru::docSoThuc(dong[6]);
        int ngayCong = (dong.size() >= 10 && !dong[7].empty()) ? LuuTru::docSoNguyen(dong[7]) : 26;
        int ngayNghi = (dong.size() >= 10 && !dong[8].empty()) ? LuuTru::docSoNguyen(dong[8]) : 0;
        string tenTaiKhoan = (dong.size() >= 10) ? dong[9] : (dong.size() >= 8 ? dong[7] : "");

        duLieu.dsNhanVien.emplace_back(
            dong[0], dong[1], dong[2], gioiTinh, dong[4],
            luong, phuCap, ngayCong, ngayNghi
        );
        if (!tenTaiKhoan.empty()) {
            lienKetTaiKhoanDoc[tenTaiKhoan] = dong[0];
        }
    }

    // 4. Doc danh sach ban an & phan cong nhiem vu
    for (const auto& dong : LuuTru::doc(LuuTru::Ban)) {
        if (dong.size() < 4 || dong[0].empty()) {
            continue;
        }
        string tenBan = dong[1].empty() ? dong[0] : dong[1];
        int soGhe = LuuTru::docSoNguyen(dong[2]);
        string trangThai = (dong[3] == "CO_NGUOI") ? "CO_NGUOI" : "TRONG";
        duLieu.dsBan.push_back({dong[0], tenBan, soGhe > 0 ? soGhe : 4, trangThai});
    }
    for (const auto& dong : LuuTru::doc(LuuTru::PhanCong)) {
        if (dong.size() >= 4 && !dong[0].empty()) {
            duLieu.dsPhanCong.push_back({dong[0], dong[1], dong[2], dong[3]});
        }
    }

    // 5. Doc hoa don va ghep cac dong chi tiet tu ChiTietHoaDon.txt
    map<string, size_t> viTriHoaDon;
    for (const auto& dong : LuuTru::doc(LuuTru::HoaDon)) {
        if (dong.size() < 5 || dong[0].empty()) {
            continue;
        }
        viTriHoaDon[dong[0]] = duLieu.dsHoaDon.size();
        duLieu.dsHoaDon.push_back(HoaDon::tuCacCot(dong));
    }
    for (const auto& dong : LuuTru::doc(LuuTru::ChiTietHoaDon)) {
        if (dong.size() < 6 || dong[0].empty()) {
            continue;
        }
        auto it = viTriHoaDon.find(dong[0]);
        if (it != viTriHoaDon.end()) {
            ChiTietHoaDon chiTiet{
                dong[2],
                dong[3],
                LuuTru::docSoNguyen(dong[4]),
                LuuTru::docSoThuc(dong[5])
            };
            duLieu.dsHoaDon[it->second].themMon(chiTiet);
        }
    }

    // 6. Dung lai toan bo 4 chi muc bang bam O(1)
    duLieu.capNhatTatCaChiMuc();
}
