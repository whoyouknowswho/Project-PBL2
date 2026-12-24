#include "NuocUong.h"

NuocUong::NuocUong(string maMon, string tenMon, double giaMon, int soLuongTon, string toppingDiKem, bool laDoUongCoCon)
    : Mon(maMon, tenMon, giaMon, soLuongTon), toppingKem(toppingDiKem), coCon(laDoUongCoCon) {}

const string& NuocUong::getToppingKem() const { return toppingKem; }
bool NuocUong::getCoCon() const { return coCon; }
string NuocUong::getLoai() const { return "Nuoc uong"; }

string NuocUong::hienThiChiTiet() const {
    if (coCon) return "Topping: " + toppingKem + ", Co con";
    return "Topping: " + toppingKem + ", Khong con";
}

vector<string> NuocUong::cacCotChiTiet() const {
    string conChuoi = "0";
    if (coCon) conChuoi = "1";
    return {ma, toppingKem, conChuoi};
}
