#ifndef MONAN_H
#define MONAN_H
#include "Mon.h"

using namespace std;
class MonAn : public Mon {
    string monKem = "Rau sống";
    bool monChay = false;

   public:
    MonAn() = default;
    MonAn(string maMon, string tenMon, double giaMon, int soLuongTon,
          string monAnKem, bool laMonChay);
    const string& getMonKem() const;
    bool laMonChay() const;
    string getLoai() const override;
    string hienThiChiTiet() const override;
    vector<string> cacCotChiTiet() const override;
};
#endif
