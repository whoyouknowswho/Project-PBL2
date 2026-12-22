#ifndef NUOCUONG_H
#define NUOCUONG_H
#include "Mon.h"

using namespace std;
class NuocUong : public Mon {
    string toppingKem = "Không";
    bool coCon = false;

   public:
    NuocUong() = default;
    NuocUong(string maMon, string tenMon, double giaMon, int soLuongTon,
             string toppingDiKem, bool laDoUongCoCon);
    const string& getToppingKem() const;
    bool getCoCon() const;
    string getLoai() const override;
    string hienThiChiTiet() const override;
    vector<string> cacCotChiTiet() const override;
};
#endif
