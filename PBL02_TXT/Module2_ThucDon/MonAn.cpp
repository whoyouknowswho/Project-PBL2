#include "MonAn.h"

MonAn::MonAn(string maMon, string tenMon, double giaMon, int soLuongTon, string monAnKem, bool laMonChay)
    : Mon(maMon, tenMon, giaMon, soLuongTon), monKem(monAnKem), monChay(laMonChay) {}

const string& MonAn::getMonKem() const { return monKem; }
bool MonAn::laMonChay() const { return monChay; }
string MonAn::getLoai() const { return "Mon an"; }

string MonAn::hienThiChiTiet() const {
    if (monChay) return "Kem: " + monKem + ", Chay";
    return "Kem: " + monKem + ", Man";
}

vector<string> MonAn::cacCotChiTiet() const {
    string chayChuoi = "0";
    if (monChay) chayChuoi = "1";
    return {ma, monKem, chayChuoi};
}
