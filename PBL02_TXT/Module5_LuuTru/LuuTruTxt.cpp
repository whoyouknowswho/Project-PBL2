#include "LuuTruTxt.h"
#include <algorithm>
#include <direct.h>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <cwchar>
#include <windows.h>
#endif

using namespace std;

namespace {
const char* TEN_TEP[] = {
    "DuLieu/Mon.txt", "DuLieu/MonAn.txt", "DuLieu/NuocUong.txt",
    "DuLieu/KhachHang.txt", "DuLieu/NhanVien.txt", "DuLieu/HoaDon.txt",
    "DuLieu/ChiTietHoaDon.txt", "DuLieu/DonDat.txt", "DuLieu/ChiTietDonDat.txt",
    "DuLieu/TaiKhoan.txt", "DuLieu/Ban.txt", "DuLieu/PhanCong.txt"
};
const size_t SO_COT[] = {6, 3, 3, 7, 10, 6, 6, 7, 8, 3, 4, 4};

LuuTru::Dong tachCot(const string& dong, size_t soCot) {
    if (soCot == 1) return {dong};
    LuuTru::Dong cacCot;
    string o;
    for (char c : dong) {
        if (c == '|') { cacCot.push_back(o); o.clear(); }
        else o += c;
    }
    cacCot.push_back(o);
    cacCot.resize(max(cacCot.size(), soCot));
    return cacCot;
}

#ifdef _WIN32
wstring sangChuoiRong(const string& utf8) {
    if (utf8.empty()) return L"";
    int n = MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), nullptr, 0);
    wstring kq(n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), &kq[0], n);
    return kq;
}

string sangUtf8(const wstring& unicode) {
    if (unicode.empty()) return "";
    int n = WideCharToMultiByte(CP_UTF8, 0, unicode.data(), static_cast<int>(unicode.size()), nullptr, 0, nullptr, nullptr);
    string kq(n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, unicode.data(), static_cast<int>(unicode.size()), &kq[0], n, nullptr, nullptr);
    return kq;
}
#endif
}  // namespace

LuuTru::CacDong LuuTru::doc(Bang bang) {
    _mkdir("DuLieu");
    ifstream tep(TEN_TEP[bang]);
    if (!tep.is_open()) { ofstream taoMoi(TEN_TEP[bang]); return {}; }
    CacDong ketQua;
    for (string dong; getline(tep, dong);) {
        if (!dong.empty() && dong.back() == '\r') dong.pop_back();
        if (!dong.empty()) ketQua.push_back(tachCot(dong, SO_COT[bang]));
    }
    return ketQua;
}

void LuuTru::luu(const vector<pair<Bang, CacDong>>& thayDoi) {
    _mkdir("DuLieu");
    for (const auto& muc : thayDoi) {
        size_t soCot = SO_COT[muc.first];
        ofstream tep(TEN_TEP[muc.first]);
        if (!tep.is_open()) throw runtime_error(string("Không mở được file để ghi: ") + TEN_TEP[muc.first]);
        for (const Dong& dong : muc.second) {
            for (size_t i = 0; i < soCot; i++) {
                if (i > 0) tep << '|';
                if (i < dong.size()) tep << dong[i];
            }
            tep << '\n';
        }
    }
}

string LuuTru::luuAnhMon(const string& duongDan) {
    if (duongDan.empty()) return "";
#ifdef _WIN32
    wstring nguon = sangChuoiRong(duongDan);
    size_t viTri = nguon.find_last_of(L"\\/");
    wstring tenTep = viTri == wstring::npos ? nguon : nguon.substr(viTri + 1);
    if (tenTep.empty()) return duongDan;
    CreateDirectoryW(L"DuLieu", nullptr);
    CreateDirectoryW(L"DuLieu\\AnhMon", nullptr);
    wstring dich = L"DuLieu\\AnhMon\\" + tenTep;
    if (GetFileAttributesW(nguon.c_str()) != INVALID_FILE_ATTRIBUTES) {
        wchar_t dNguon[MAX_PATH] = {}, dDich[MAX_PATH] = {};
        GetFullPathNameW(nguon.c_str(), MAX_PATH, dNguon, nullptr);
        GetFullPathNameW(dich.c_str(), MAX_PATH, dDich, nullptr);
        if (_wcsicmp(dNguon, dDich) != 0) CopyFileW(nguon.c_str(), dich.c_str(), FALSE);
    }
    return GetFileAttributesW(dich.c_str()) != INVALID_FILE_ATTRIBUTES ? "DuLieu/AnhMon/" + sangUtf8(tenTep) : duongDan;
#else
    size_t viTri = duongDan.find_last_of("\\/");
    string tenTep = viTri == string::npos ? duongDan : duongDan.substr(viTri + 1);
    if (tenTep.empty()) return duongDan;
    string dich = "DuLieu/AnhMon/" + tenTep;
    if (duongDan != dich) {
        ifstream vao(duongDan, ios::binary);
        ofstream ra(dich, ios::binary);
        if (vao.is_open() && ra.is_open()) ra << vao.rdbuf();
    }
    return ifstream(dich, ios::binary).is_open() ? dich : duongDan;
#endif
}

string LuuTru::dinhDangSo(double giaTri) {
    ostringstream s;
    s << fixed << setprecision(6) << giaTri;
    string kq = s.str();
    if (kq.find('.') != string::npos) {
        while (!kq.empty() && kq.back() == '0') kq.pop_back();
        if (!kq.empty() && kq.back() == '.') kq.pop_back();
    }
    return (kq.empty() || kq == "-0") ? "0" : kq;
}

int LuuTru::docSoNguyen(const string& s) {
    try { return s.empty() ? 0 : stoi(s); } catch (...) { return 0; }
}

double LuuTru::docSoThuc(const string& s) {
    try { return s.empty() ? 0.0 : stod(s); } catch (...) { return 0.0; }
}
