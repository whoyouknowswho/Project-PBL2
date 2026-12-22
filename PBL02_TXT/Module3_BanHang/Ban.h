#ifndef BAN_H
#define BAN_H

#include <string>
#include <vector>

using namespace std;

// Bảng Ban (3NF): maBan | tenBan | soGhe | trangThai (TRONG / CO_NGUOI)
struct Ban {
    string maBan;
    string tenBan;
    int soGhe = 4;
    string trangThai = "TRONG";

    vector<string> cacCot() const {
        return {maBan, tenBan, to_string(soGhe), trangThai};
    }
};

#endif
