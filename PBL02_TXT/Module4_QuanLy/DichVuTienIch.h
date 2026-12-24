#ifndef DICHVU_TIENICH_H
#define DICHVU_TIENICH_H

// Các hàm kiểm tra và chuẩn hóa dữ liệu dùng chung trong Module4_QuanLy.
#include "../Module1_ConNguoi/KhachHang.h"
#include "../Module1_ConNguoi/NhanVien.h"
#include "../Module3_BanHang/Ban.h"
#include <cctype>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

namespace DichVuTienIch {

// Các hằng số giới hạn nghiệp vụ
const double GIA_MON_TOI_THIEU = 1000;
const double GIA_MON_TOI_DA = 10000000;
const int TON_KHO_TOI_DA = 100000;
const double LUONG_TOI_THIEU = 1000000;
const double LUONG_TOI_DA = 100000000;
const double PHU_CAP_TOI_DA = 20000000;
const int DIEM_TOI_DA = 1000000000;
const double TIEN_MOI_DIEM = 10000;
const int SO_DONG_GIO_TOI_DA = 200;

// Cắt khoảng trắng và tab ở đầu và cuối chuỗi
inline string catKhoang(const string& s) {
    int dau = 0;
    while (dau < (int)s.size() && (s[dau] == ' ' || s[dau] == '\t')) {
        dau++;
    }
    int cuoi = (int)s.size() - 1;
    while (cuoi >= dau && (s[cuoi] == ' ' || s[cuoi] == '\t')) {
        cuoi--;
    }
    if (dau > cuoi) return "";
    return s.substr(dau, cuoi - dau + 1);
}

// Đếm số chữ cái (hỗ trợ tiếng Việt UTF-8)
inline int demKyTuUtf8(const string& s) {
    int dem = 0;
    for (int i = 0; i < (int)s.size(); i++) {
        unsigned char c = (unsigned char)s[i];
        // Trong UTF-8, byte phụ luôn nằm trong khoảng 128..191 (0x80..0xBF)
        if (c < 128 || c >= 192) {
            dem++;
        }
    }
    return dem;
}

// Đổi toàn bộ chữ hoa tiếng Anh sang chữ thường để so sánh không phân biệt hoa/thường
inline string doiChuThuong(string s) {
    for (int i = 0; i < (int)s.size(); i++) {
        s[i] = (char)tolower((unsigned char)s[i]);
    }
    return s;
}

// Kiểm tra chuỗi không rỗng, không quá dài và không chứa ký tự phá vỡ file .txt
inline void kiemTraChuoi(const string& giaTri, const string& tenTruong, bool laMa = false) {
    if (giaTri.empty() || (int)giaTri.size() > 160) {
        throw runtime_error(tenTruong + ": không để trống và tối đa 160 ký tự.");
    }
    for (int i = 0; i < (int)giaTri.size(); i++) {
        char c = giaTri[i];
        if (c == '|' || c == ';' || c == ',' || c == '\r' || c == '\n') {
            throw runtime_error(tenTruong + ": không được chứa ký tự | ; , hoặc xuống dòng.");
        }
        if (laMa) {
            unsigned char u = (unsigned char)c;
            if (!isalnum(u) && c != '_' && c != '-') {
                throw runtime_error(tenTruong + " chỉ gồm chữ không dấu, chữ số, _ hoặc -.");
            }
        }
    }
}

// Kiểm tra số có nằm trong đoạn [nhoNhat, lonNhat] không
inline void kiemTraKhoang(double giaTri, double nhoNhat, double lonNhat,
                          const string& tenTruong, const string& moTa) {
    if (!isfinite(giaTri) || giaTri < nhoNhat || giaTri > lonNhat) {
        throw runtime_error(tenTruong + " phải nằm trong khoảng " + moTa + ".");
    }
}

// Số điện thoại hợp lệ: đúng 10 chữ số và bắt đầu bằng '0'
inline bool dienThoaiHopLe(const string& sdt) {
    if ((int)sdt.size() != 10 || sdt[0] != '0') return false;
    for (int i = 0; i < 10; i++) {
        if (!isdigit((unsigned char)sdt[i])) return false;
    }
    return true;
}

// Email hợp lệ cơ bản: có 1 dấu '@', có dấu '.' sau '@' và không có khoảng trắng
inline bool emailHopLe(const string& email) {
    if ((int)email.size() < 6 || (int)email.size() > 100) return false;
    int viTriAt = -1;
    for (int i = 0; i < (int)email.size(); i++) {
        if (isspace((unsigned char)email[i])) return false;
        if (email[i] == '@') {
            if (viTriAt != -1) return false; // có nhiều hơn 1 dấu '@'
            viTriAt = i;
        }
    }
    if (viTriAt <= 0 || viTriAt >= (int)email.size() - 3) return false;

    string tenMien = email.substr(viTriAt + 1);
    int viTriCham = (int)tenMien.rfind('.');
    if (viTriCham <= 0 || viTriCham + 2 >= (int)tenMien.size()) return false;
    return true;
}

inline void kiemTraHoTen(const string& hoTen) {
    kiemTraChuoi(hoTen, "Họ và tên");
    int n = demKyTuUtf8(hoTen);
    if (n < 2 || n > 50) {
        throw runtime_error("Họ và tên cần từ 2 đến 50 ký tự.");
    }
    for (int i = 0; i < (int)hoTen.size(); i++) {
        unsigned char c = (unsigned char)hoTen[i];
        if (c < 128 && !isalpha(c) && c != ' ') {
            throw runtime_error("Họ và tên chỉ gồm chữ cái và khoảng trắng.");
        }
    }
    if (hoTen.find("  ") != string::npos) {
        throw runtime_error("Họ và tên không có hai khoảng trắng liền nhau.");
    }
}

inline void kiemTraGioiTinh(const string& gt) {
    if (gt != "Nam" && gt != "Nữ" && gt != "Nu" && gt != "Khác") {
        throw runtime_error("Hãy chọn giới tính hợp lệ (Nam, Nữ hoặc Khác).");
    }
}

inline void kiemTraChucVu(const string& cv) {
    kiemTraChuoi(cv, "Chức vụ");
    int n = demKyTuUtf8(cv);
    if (n < 2 || n > 50) {
        throw runtime_error("Chức vụ cần từ 2 đến 50 ký tự.");
    }
    for (int i = 0; i < (int)cv.size(); i++) {
        if (isdigit((unsigned char)cv[i])) {
            throw runtime_error("Chức vụ không được chứa chữ số.");
        }
    }
}

// Tạo mã tự động dạng KH0001, NV0001, MA0001...
inline string ghepMa(const string& tienTo, int stt, int doRong = 4) {
    ostringstream s;
    s << tienTo << setfill('0') << setw(doRong) << stt;
    return s.str();
}

// Đổi ngày dd/mm/yyyy thành số nguyên yyyymmdd để so sánh lớn/nhỏ
inline int khoaNgay(const string& ngay) {
    int d = stoi(ngay.substr(0, 2));
    int m = stoi(ngay.substr(3, 2));
    int y = stoi(ngay.substr(6, 4));
    return y * 10000 + m * 100 + d;
}

// Kiểm tra ngày dd/mm/yyyy có hợp lệ trên lịch hay không
inline bool ngayHopLe(const string& ngay) {
    if ((int)ngay.size() != 10 || ngay[2] != '/' || ngay[5] != '/') return false;
    for (int i = 0; i < 10; i++) {
        if (i != 2 && i != 5 && !isdigit((unsigned char)ngay[i])) return false;
    }
    int d = stoi(ngay.substr(0, 2));
    int m = stoi(ngay.substr(3, 2));
    int y = stoi(ngay.substr(6, 4));
    if (y < 1900 || y > 9999 || m < 1 || m > 12) return false;

    int ngayMax[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    bool namNhuan = (y % 400 == 0) || (y % 4 == 0 && y % 100 != 0);
    if (namNhuan) ngayMax[1] = 29;
    return d >= 1 && d <= ngayMax[m - 1];
}

// Kiểm tra và chuẩn hóa hồ sơ khách hàng trước khi lưu
inline KhachHang chuanHoaKhach(const KhachHang& khach, const vector<KhachHang>& dsKhach,
                               const string& boQuaMa, bool kiemTraSdt) {
    KhachHang k(khach.getMa(), catKhoang(khach.getTen()), catKhoang(khach.getSoDienThoai()),
                khach.getGioiTinh(), khach.getDiemTichLuy(), catKhoang(khach.getEmail()));

    kiemTraHoTen(k.getTen());
    kiemTraChuoi(k.getSoDienThoai(), "Điện thoại");
    if (kiemTraSdt && !dienThoaiHopLe(k.getSoDienThoai())) {
        throw runtime_error("Số điện thoại phải gồm đúng 10 chữ số và bắt đầu bằng 0.");
    }
    if (k.getEmail().empty() || !emailHopLe(k.getEmail())) {
        throw runtime_error("Email không hợp lệ (ví dụ: ten@gmail.com).");
    }
    kiemTraGioiTinh(k.getGioiTinh());
    kiemTraKhoang(k.getDiemTichLuy(), 0, DIEM_TOI_DA, "Điểm tích lũy", "0 đến 1.000.000.000");

    for (int i = 0; i < (int)dsKhach.size(); i++) {
        const KhachHang& khac = dsKhach[i];
        if (khac.getMa() == boQuaMa) continue;
        if (khac.getSoDienThoai() == k.getSoDienThoai()) {
            throw runtime_error("Số điện thoại đã được khách hàng " + khac.getMa() + " sử dụng.");
        }
        if (doiChuThuong(khac.getEmail()) == doiChuThuong(k.getEmail())) {
            throw runtime_error("Email đã được khách hàng " + khac.getMa() + " sử dụng.");
        }
    }
    return k;
}

// Kiểm tra và chuẩn hóa hồ sơ nhân viên trước khi lưu
inline NhanVien chuanHoaNhanVien(const NhanVien& nv, const vector<NhanVien>& dsNV,
                                 const string& boQuaMa, bool kiemTraSdt) {
    NhanVien n(nv.getMa(), catKhoang(nv.getTen()), catKhoang(nv.getSoDienThoai()),
               nv.getGioiTinh(), catKhoang(nv.getChucVu()),
               nv.getLuongCoBan(), nv.getPhuCap(), nv.getSoNgayCong(), nv.getSoNgayNghi());

    kiemTraHoTen(n.getTen());
    kiemTraChuoi(n.getSoDienThoai(), "Điện thoại");
    if (kiemTraSdt && !dienThoaiHopLe(n.getSoDienThoai())) {
        throw runtime_error("Số điện thoại phải gồm đúng 10 chữ số và bắt đầu bằng 0.");
    }
    kiemTraGioiTinh(n.getGioiTinh());
    kiemTraChucVu(n.getChucVu());
    kiemTraKhoang(n.getLuongCoBan(), LUONG_TOI_THIEU, LUONG_TOI_DA, "Lương cơ bản", "1.000.000 đến 100.000.000 đ");
    kiemTraKhoang(n.getPhuCap(), 0, PHU_CAP_TOI_DA, "Phụ cấp", "0 đến 20.000.000 đ");
    kiemTraKhoang(n.getSoNgayCong(), 0, 31, "Số ngày công", "0 đến 31 ngày");
    kiemTraKhoang(n.getSoNgayNghi(), 0, 31, "Số ngày nghỉ", "0 đến 31 ngày");
    if (n.getSoNgayCong() + n.getSoNgayNghi() > 31) {
        throw runtime_error("Tổng số ngày công và ngày nghỉ không được vượt quá 31 ngày.");
    }

    for (int i = 0; i < (int)dsNV.size(); i++) {
        const NhanVien& khac = dsNV[i];
        if (khac.getMa() != boQuaMa && khac.getSoDienThoai() == n.getSoDienThoai()) {
            throw runtime_error("Số điện thoại đã được nhân viên " + khac.getMa() + " sử dụng.");
        }
    }
    return n;
}

// Lấy phần số từ mã bàn (ví dụ: "B02" -> 2, "B10" -> 10) để sắp xếp tăng dần
inline int soCuaMaBan(const string& maBan) {
    int ketQua = 0;
    for (int i = 0; i < (int)maBan.size(); i++) {
        if (isdigit((unsigned char)maBan[i])) {
            ketQua = ketQua * 10 + (maBan[i] - '0');
        }
    }
    return ketQua;
}

// Sắp xếp danh sách bàn theo số ghế tăng dần (nếu cùng số ghế thì xếp theo số bàn tăng dần)
struct SoSanhBanTangDan {
    bool operator()(const Ban& a, const Ban& b) const {
        if (a.soGhe != b.soGhe) return a.soGhe < b.soGhe;
        int soA = soCuaMaBan(a.maBan);
        int soB = soCuaMaBan(b.maBan);
        if (soA != soB) return soA < soB;
        return a.maBan < b.maBan;
    }
};

}  // namespace DichVuTienIch

#endif
