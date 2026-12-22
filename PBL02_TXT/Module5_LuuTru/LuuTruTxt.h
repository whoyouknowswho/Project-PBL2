#ifndef LUUTRU_TXT_H
#define LUUTRU_TXT_H

#include <string>
#include <utility>
#include <vector>

using namespace std;

namespace LuuTru {
enum Bang {
    Mon, MonAn, NuocUong, KhachHang, NhanVien,
    HoaDon, ChiTietHoaDon, DonDat, ChiTietDonDat,
    TaiKhoan, Ban, PhanCong
};

using Dong = vector<string>;
using CacDong = vector<Dong>;

// Đọc / ghi bảng dữ liệu .txt và sao chép ảnh món vào DuLieu/AnhMon/
CacDong doc(Bang bang);
void luu(const vector<pair<Bang, CacDong>>& thayDoi);
string luuAnhMon(const string& duongDan);

// Tiện ích chuyển đổi số dùng chung cho tầng mô hình & nghiệp vụ
string dinhDangSo(double giaTri);
int docSoNguyen(const string& s);
double docSoThuc(const string& s);
}

#endif
