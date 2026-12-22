#include "NuocUong.h"

NuocUong::NuocUong(string maMon, string tenMon, double giaMon, int soLuongTon, string toppingDiKem, bool laDoUongCoCon)
    : Mon(maMon, tenMon, giaMon, soLuongTon), toppingKem(toppingDiKem), coCon(laDoUongCoCon) {}

const string& NuocUong::getToppingKem() const { return toppingKem; }
bool NuocUong::getCoCon() const { return coCon; }
string NuocUong::getLoai() const { return "Nuoc uong"; }
string NuocUong::hienThiChiTiet() const {
    return "Topping: " + toppingKem + ", " + (coCon ? "Co con" : "Khong con");
}

vector<string> NuocUong::cacCotChiTiet() const {
    return {ma, toppingKem, to_string(coCon ? 1 : 0)};
}
