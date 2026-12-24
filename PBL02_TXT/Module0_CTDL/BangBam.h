#ifndef CTDL_BANGBAM_H
#define CTDL_BANGBAM_H

#include <string>
#include <vector>

using namespace std;

// Bảng băm (Hash Table) dùng kỹ thuật nối kết (Separate Chaining) bằng vector.
// - Mỗi "thùng" (bucket) là một vector chứa các cặp (khoa, giaTri) có cùng chỉ số băm.
// - Tra cứu, chèn, xóa trung bình O(1).
// - Tự động nhân đôi số thùng khi bảng đầy quá 75%.
template <typename K, typename V>
class BangBam {
    struct PhanTu {
        K khoa;
        V giaTri;
    };

    vector<vector<PhanTu>> thung;
    int soPhanTu = 0;

    // Hàm băm đơn giản cho chuỗi (công thức đa thức cơ số 31)
    static unsigned long long bamKhoa(const string& s) {
        unsigned long long h = 0;
        for (size_t i = 0; i < s.size(); i++) {
            h = h * 31 + (unsigned char)s[i];
        }
        return h;
    }

    // Mở rộng bảng gấp đôi khi số phần tử vượt 75% số thùng
    void moRong() {
        int kichThuocMoi = (int)thung.size() * 2;
        vector<vector<PhanTu>> thungMoi(kichThuocMoi);

        for (size_t i = 0; i < thung.size(); i++) {
            for (size_t j = 0; j < thung[i].size(); j++) {
                PhanTu pt = thung[i][j];
                int viTri = (int)(bamKhoa(pt.khoa) % kichThuocMoi);
                thungMoi[viTri].push_back(pt);
            }
        }
        thung = thungMoi;
    }

public:
    BangBam(int sucChua = 32) {
        if (sucChua < 8) sucChua = 8;
        thung.resize(sucChua);
    }

    // Xóa toàn bộ phần tử trong bảng
    void xoaHet() {
        for (size_t i = 0; i < thung.size(); i++) {
            thung[i].clear();
        }
        soPhanTu = 0;
    }

    // Thêm mới hoặc cập nhật giá trị nếu khóa đã tồn tại
    void chen(const K& khoa, const V& giaTri) {
        if ((soPhanTu + 1) * 4 > (int)thung.size() * 3) {
            moRong();
        }
        int chiSo = (int)(bamKhoa(khoa) % thung.size());
        for (size_t i = 0; i < thung[chiSo].size(); i++) {
            if (thung[chiSo][i].khoa == khoa) {
                thung[chiSo][i].giaTri = giaTri;
                return;
            }
        }
        thung[chiSo].push_back({khoa, giaTri});
        soPhanTu++;
    }

    // Tìm giá trị theo khóa (trả về con trỏ tới giá trị, hoặc nullptr nếu không thấy)
    V* tim(const K& khoa) {
        int chiSo = (int)(bamKhoa(khoa) % thung.size());
        for (size_t i = 0; i < thung[chiSo].size(); i++) {
            if (thung[chiSo][i].khoa == khoa) {
                return &thung[chiSo][i].giaTri;
            }
        }
        return nullptr;
    }

    const V* tim(const K& khoa) const {
        int chiSo = (int)(bamKhoa(khoa) % thung.size());
        for (size_t i = 0; i < thung[chiSo].size(); i++) {
            if (thung[chiSo][i].khoa == khoa) {
                return &thung[chiSo][i].giaTri;
            }
        }
        return nullptr;
    }

    // Xóa phần tử theo khóa
    bool xoa(const K& khoa) {
        int chiSo = (int)(bamKhoa(khoa) % thung.size());
        for (size_t i = 0; i < thung[chiSo].size(); i++) {
            if (thung[chiSo][i].khoa == khoa) {
                thung[chiSo].erase(thung[chiSo].begin() + i);
                soPhanTu--;
                return true;
            }
        }
        return false;
    }

    int kichThuoc() const { return soPhanTu; }
    bool rong() const { return soPhanTu == 0; }
};

#endif
