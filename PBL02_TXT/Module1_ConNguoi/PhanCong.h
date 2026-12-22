#ifndef PHANCONG_H
#define PHANCONG_H

#include <string>
#include <vector>

using namespace std;

// Bảng PhanCong (3NF): maPhanCong | maNhanVien | nhiemVu | ngayPhanCong
struct PhanCong {
    string maPhanCong;
    string maNhanVien;
    string nhiemVu;
    string ngayPhanCong;

    vector<string> cacCot() const {
        return {maPhanCong, maNhanVien, nhiemVu, ngayPhanCong};
    }
};

#endif
