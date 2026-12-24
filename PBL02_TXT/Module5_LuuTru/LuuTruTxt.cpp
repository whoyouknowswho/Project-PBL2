#include "LuuTruTxt.h"
#include <direct.h>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>

using namespace std;

// Đường dẫn 11 file .txt (thứ tự khớp với enum Bang trong LuuTruTxt.h)
static const string TEN_TEP[] = {
    "DuLieu/Mon.txt",
    "DuLieu/MonAn.txt",
    "DuLieu/NuocUong.txt",
    "DuLieu/KhachHang.txt",
    "DuLieu/NhanVien.txt",
    "DuLieu/HoaDon.txt",
    "DuLieu/ChiTietHoaDon.txt",
    "DuLieu/DonDat.txt",
    "DuLieu/ChiTietDonDat.txt",
    "DuLieu/TaiKhoan.txt",
    "DuLieu/Ban.txt"
};

// Số cột tương ứng của từng file .txt
static const int SO_COT[] = {6, 3, 3, 7, 10, 6, 6, 7, 8, 3, 4};

// Tách 1 dòng văn bản thành các cột ngăn cách bởi dấu '|'
static LuuTru::Dong tachCot(const string& dong, int soCot) {
    LuuTru::Dong cacCot;
    if (soCot == 1) {
        cacCot.push_back(dong);
        return cacCot;
    }

    string oHienTai = "";
    for (int i = 0; i < (int)dong.size(); i++) {
        if (dong[i] == '|') {
            cacCot.push_back(oHienTai);
            oHienTai = "";
        } else {
            oHienTai += dong[i];
        }
    }
    cacCot.push_back(oHienTai); // thêm cột cuối cùng

    // Nếu dòng bị thiếu cột thì thêm chuỗi rỗng cho đủ số cột
    while ((int)cacCot.size() < soCot) {
        cacCot.push_back("");
    }
    return cacCot;
}

// Đọc toàn bộ các dòng của 1 bảng từ file .txt
LuuTru::CacDong LuuTru::doc(Bang bang) {
    _mkdir("DuLieu");
    CacDong ketQua;

    ifstream tep(TEN_TEP[bang]);
    if (!tep.is_open()) {
        // Nếu file chưa tồn tại thì tự tạo file rỗng
        ofstream taoMoi(TEN_TEP[bang]);
        return ketQua;
    }

    string dong;
    while (getline(tep, dong)) {
        // Xóa ký tự '\r' ở cuối dòng nếu file được tạo trên Windows
        if (!dong.empty() && dong.back() == '\r') {
            dong.pop_back();
        }
        if (dong.empty()) continue;

        ketQua.push_back(tachCot(dong, SO_COT[bang]));
    }
    return ketQua;
}

// Ghi đè dữ liệu của nhiều bảng xuống các file .txt tương ứng
void LuuTru::luu(const vector<pair<Bang, CacDong>>& thayDoi) {
    _mkdir("DuLieu");

    for (int t = 0; t < (int)thayDoi.size(); t++) {
        Bang bang = thayDoi[t].first;
        const CacDong& cacDong = thayDoi[t].second;
        int soCot = SO_COT[bang];

        ofstream tep(TEN_TEP[bang]);
        if (!tep.is_open()) {
            throw runtime_error("Không mở được file để ghi: " + TEN_TEP[bang]);
        }

        for (int r = 0; r < (int)cacDong.size(); r++) {
            const Dong& dong = cacDong[r];
            for (int c = 0; c < soCot; c++) {
                if (c > 0) tep << '|';
                if (c < (int)dong.size()) tep << dong[c];
            }
            tep << '\n';
        }
    }
}

// Copy ảnh món ăn vào thư mục DuLieu/AnhMon/ và trả về đường dẫn mới
string LuuTru::luuAnhMon(const string& duongDan) {
    if (duongDan.empty()) return "";

    // Tách lấy tên file ảnh (phần sau dấu '\' hoặc '/' cuối cùng)
    string tenTep = duongDan;
    int viTri = (int)duongDan.find_last_of("\\/");
    if (viTri != -1) {
        tenTep = duongDan.substr(viTri + 1);
    }
    if (tenTep.empty()) return duongDan;

    _mkdir("DuLieu");
    _mkdir("DuLieu/AnhMon");
    string dich = "DuLieu/AnhMon/" + tenTep;

    // Chỉ copy nếu file nguồn không nằm sẵn ở thư mục đích
    if (duongDan != dich && duongDan != "DuLieu\\AnhMon\\" + tenTep) {
        ifstream vao(duongDan, ios::binary);
        if (vao.is_open()) {
            ofstream ra(dich, ios::binary);
            if (ra.is_open()) {
                ra << vao.rdbuf(); // chép toàn bộ nội dung file ảnh sang đích
            }
        }
    }

    // Kiểm tra file đích đã tồn tại chưa
    ifstream kiemTra(dich, ios::binary);
    if (kiemTra.is_open()) {
        return dich;
    }
    return duongDan;
}

// Đổi số thực thành chuỗi gọn (ví dụ: 50000.000000 -> "50000", 12.500000 -> "12.5")
string LuuTru::dinhDangSo(double giaTri) {
    ostringstream s;
    s << fixed << setprecision(6) << giaTri;
    string kq = s.str();

    // Xóa các chữ số '0' và dấu '.' thừa ở cuối
    if (kq.find('.') != string::npos) {
        while (!kq.empty() && kq.back() == '0') {
            kq.pop_back();
        }
        if (!kq.empty() && kq.back() == '.') {
            kq.pop_back();
        }
    }

    if (kq.empty() || kq == "-0") {
        return "0";
    }
    return kq;
}

// Đổi chuỗi sang số nguyên (nếu chuỗi rỗng hoặc lỗi thì trả về 0)
int LuuTru::docSoNguyen(const string& s) {
    if (s.empty()) return 0;
    try {
        return stoi(s);
    } catch (...) {
        return 0;
    }
}

// Đổi chuỗi sang số thực (nếu chuỗi rỗng hoặc lỗi thì trả về 0.0)
double LuuTru::docSoThuc(const string& s) {
    if (s.empty()) return 0.0;
    try {
        return stod(s);
    } catch (...) {
        return 0.0;
    }
}
