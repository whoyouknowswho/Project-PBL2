#include "MonAn.h"

MonAn::MonAn(string maMon, string tenMon, double giaMon, int soLuongTon, string monAnKem, bool laMonChay)
    : Mon(maMon, tenMon, giaMon, soLuongTon), monKem(monAnKem), monChay(laMonChay) {}

const string& MonAn::getMonKem() const { return monKem; }
bool MonAn::laMonChay() const { return monChay; }
string MonAn::getLoai() const { return "Mon an"; }

string MonAn::hienThiChiTiet() const {
    return "Kem: " + monKem + ", " + (monChay ? "Chay" : "Man");
}

vector<string> MonAn::cacCotChiTiet() const {
    return {ma, monKem, to_string(monChay ? 1 : 0)};
}
