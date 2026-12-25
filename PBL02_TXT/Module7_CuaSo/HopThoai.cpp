#include "HopThoai.h"
#include "../Module2_ThucDon/MonAn.h"
#include "../Module2_ThucDon/NuocUong.h"
#include <commctrl.h>
#include <commdlg.h>
#include <objidl.h>
#include <gdiplus.h>
#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <memory>
#include <stdexcept>
#include <vector>

using namespace std;

namespace {

enum class KieuNutHop { Phu, Chinh, NguyHiem };
enum class LoaiNhapHop { Chuoi, SoNguyen, SoThuc, Ngay };

// Loc ky tu nhap cho o so thuc / o ngay (giong DieuKhien.cpp).
LRESULT CALLBACK locKyTuHop(HWND edit, UINT msg, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR kieuRaw) {
    if (msg == WM_NCDESTROY) RemoveWindowSubclass(edit, locKyTuHop, id);
    if (msg != WM_CHAR) return DefSubclassProc(edit, msg, w, l);
    wchar_t kyTu = static_cast<wchar_t>(w);
    if (kyTu < 32 || (kyTu >= L'0' && kyTu <= L'9')) return DefSubclassProc(edit, msg, w, l);
    LoaiNhapHop kieu = static_cast<LoaiNhapHop>(kieuRaw);
    if (kieu == LoaiNhapHop::SoThuc && kyTu == L'.') {
        DWORD dau = 0, cuoi = 0;
        SendMessageW(edit, EM_GETSEL, reinterpret_cast<WPARAM>(&dau), reinterpret_cast<LPARAM>(&cuoi));
        size_t cham = chuCuaSo(edit).find(L'.');
        if (cham == wstring::npos || (cham >= dau && cham < cuoi)) return DefSubclassProc(edit, msg, w, l);
    }
    if (kieu == LoaiNhapHop::Ngay && kyTu == L'/') return DefSubclassProc(edit, msg, w, l);
    return 0;
}

// Chep anh sang Bitmap doc lap de khong khoa tep nguon, va ve cat giua bo goc.
unique_ptr<Gdiplus::Bitmap> taiAnhXemTruoc(const wchar_t* duongDan) {
    Gdiplus::Bitmap goc(duongDan);
    UINT w = goc.GetWidth(), h = goc.GetHeight();
    if (goc.GetLastStatus() != Gdiplus::Ok || w == 0 || h == 0) return nullptr;
    unique_ptr<Gdiplus::Bitmap> moi(new Gdiplus::Bitmap(static_cast<INT>(w), static_cast<INT>(h), PixelFormat32bppPARGB));
    if (moi->GetLastStatus() != Gdiplus::Ok) return nullptr;
    {
        Gdiplus::Graphics g(moi.get());
        g.DrawImage(&goc, 0, 0, static_cast<INT>(w), static_cast<INT>(h));
    }
    return moi;
}

void veBitmapBoGoc(HDC dc, Gdiplus::Bitmap* bmp, RECT vung, int banKinh) {
    if (!bmp || vung.right <= vung.left || vung.bottom <= vung.top) return;
    float bw = static_cast<float>(bmp->GetWidth()), bh = static_cast<float>(bmp->GetHeight());
    float dw = static_cast<float>(vung.right - vung.left), dh = static_cast<float>(vung.bottom - vung.top);
    if (bw <= 0 || bh <= 0 || dw <= 0 || dh <= 0) return;
    float tiLe = max(dw / bw, dh / bh);
    float catW = dw / tiLe, catH = dh / tiLe;
    float sx = (bw - catW) / 2.0f, sy = (bh - catH) / 2.0f;
    Gdiplus::Graphics g(dc);
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
    g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
    Gdiplus::RectF r(static_cast<float>(vung.left), static_cast<float>(vung.top), dw, dh);
    if (banKinh > 0) {
        float d = min(2.0f * banKinh, min(dw, dh));
        Gdiplus::GraphicsPath duong;
        duong.AddArc(r.X, r.Y, d, d, 180, 90);
        duong.AddArc(r.X + dw - d, r.Y, d, d, 270, 90);
        duong.AddArc(r.X + dw - d, r.Y + dh - d, d, d, 0, 90);
        duong.AddArc(r.X, r.Y + dh - d, d, d, 90, 90);
        duong.CloseFigure();
        g.SetClip(&duong);
    }
    Gdiplus::ImageAttributes tt;
    tt.SetWrapMode(Gdiplus::WrapModeTileFlipXY);
    g.DrawImage(bmp, r, sx, sy, catW, catH, Gdiplus::UnitPixel, &tt);
}

// Lop nen dung chung cho cac cua so hop thoai modal cung phong cach voi giao dien chinh.
class HopThoai {
public:
    HWND h = nullptr;
    const BoFont* font = nullptr;
    HBRUSH coNen = nullptr, coThe = nullptr, coChiDoc = nullptr;
    int rong = 560, cao = 520;
    wchar_t iconDau = Icon::HO_SO;
    wstring tieuDeCuaSo, tieuDeThe, phuDeThe;
    int idNutMacDinh = 0;
    int idTieuDiemBanDau = 0;
    bool dangTao = false;

    map<int, RECT> khungNhap;
    map<HWND, KieuNutHop> kieuNut;
    map<HWND, wchar_t> iconNut;
    map<HWND, COLORREF> mauChuNhan;
    map<int, bool> danhDauGiaTri;
    int oDangChon = -1;
    HWND nutDangRe = nullptr;

    function<void(HopThoai&)> onTao;
    function<void(HopThoai&, int, int)> onLenh;
    function<void(HDC)> onVeThem;

    HWND o(int id) const { return GetDlgItem(h, id); }
    wstring chu(int id) const { return chuCuaSo(o(id)); }
    string duLieu(int id) const { return hep(chu(id)); }
    void gan(int id, const wstring& giaTri) { if (HWND c = o(id)) SetWindowTextW(c, giaTri.c_str()); }
    int luaChon(int id) const { return static_cast<int>(SendMessageW(o(id), CB_GETCURSEL, 0, 0)); }
    void chonMuc(int id, int viTri) {
        if (HWND c = o(id)) {
            SendMessageW(c, CB_SETCURSEL, viTri, 0);
            InvalidateRect(c, nullptr, FALSE);
        }
    }
    bool daDanhDau(int id) const {
        auto it = danhDauGiaTri.find(id);
        return it != danhDauGiaTri.end() && it->second;
    }
    void datDanhDau(int id, bool gt) {
        danhDauGiaTri[id] = gt;
        if (HWND c = o(id)) InvalidateRect(c, nullptr, FALSE);
    }
    void datGoiY(int id, const wchar_t* goiY) {
        if (HWND c = o(id)) SendMessageW(c, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(goiY));
    }
    void chiDoc(int id) {
        if (HWND c = o(id)) {
            SendMessageW(c, EM_SETREADONLY, TRUE, 0);
            InvalidateRect(h, nullptr, FALSE);
        }
    }
    void baoLoi(const string& noiDung) const {
        MessageBoxW(h, ::rong(noiDung).c_str(), L"Vui lòng kiểm tra", MB_OK | MB_ICONWARNING);
    }
    bool xacNhan(const wstring& noiDung) const {
        return MessageBoxW(h, noiDung.c_str(), L"Xác nhận", MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) == IDYES;
    }
    void dong() { DestroyWindow(h); }

    double soNhap(int id, const string& ten, bool nguyen = false) const {
        string chuoi = duLieu(id);
        size_t dau = chuoi.find_first_not_of(" \t"), cuoi = chuoi.find_last_not_of(" \t");
        chuoi = dau == string::npos ? "" : chuoi.substr(dau, cuoi - dau + 1);
        if (chuoi.empty()) throw runtime_error(ten + ": không được để trống.");
        int soDauCham = 0;
        for (char c : chuoi) {
            if (c == '.') soDauCham++;
            else if (c < '0' || c > '9') throw runtime_error(ten + ": chỉ được nhập chữ số.");
        }
        if (soDauCham > (nguyen ? 0 : 1) || chuoi.front() == '.' || chuoi.back() == '.')
            throw runtime_error(nguyen ? ten + ": phải là số nguyên." : ten + ": số không hợp lệ.");
        if (chuoi.size() > 15) throw runtime_error(ten + ": số quá lớn.");
        double giaTri = stod(chuoi);
        if (giaTri > 1000000000) throw runtime_error(ten + ": số không hợp lệ (0 đến 1.000.000.000).");
        return giaTri;
    }

    HWND tao(const wchar_t* lop, const wstring& noiDung, DWORD kieu, int id, int x, int y, int w, int ch, DWORD moRong = 0) {
        HWND dk = CreateWindowExW(moRong, lop, noiDung.c_str(), WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | kieu,
                                  x, y, w, ch, h, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                                  GetModuleHandleW(nullptr), nullptr);
        if (!dk) throw runtime_error("Không tạo được thành phần giao diện hộp thoại.");
        SendMessageW(dk, WM_SETFONT, reinterpret_cast<WPARAM>(font->thuong), TRUE);
        return dk;
    }

    HWND nhan(const wstring& noiDung, int x, int y, int w, bool dam = false, int id = -1, int ch = 20) {
        HWND nh = tao(L"STATIC", noiDung, SS_LEFTNOWORDWRAP | SS_ENDELLIPSIS | SS_NOPREFIX | SS_CENTERIMAGE,
                      id, x, y, w, ch);
        SendMessageW(nh, WM_SETFONT, reinterpret_cast<WPARAM>(dam ? font->dam : font->nho), TRUE);
        if (dam) mauChuNhan[nh] = Mau::CHU;
        return nh;
    }

    HWND nhanDam(const wstring& noiDung, int x, int y, int w, int id = -1, COLORREF mau = Mau::CHU_NHAN) {
        HWND nh = nhan(noiDung, x, y, w, false, id);
        SendMessageW(nh, WM_SETFONT, reinterpret_cast<WPARAM>(font->nhoDam), TRUE);
        mauChuNhan[nh] = mau;
        return nh;
    }

    HWND nhap(const wstring& ten, int id, int x, int y, int w, const wstring& giaTri = L"",
              LoaiNhapHop loai = LoaiNhapHop::Chuoi, bool laChiDoc = false, UINT gioiHan = 160) {
        if (!ten.empty()) nhanDam(ten, x, y, w);
        khungNhap[id] = {x, y + 24, x + w, y + 64};
        DWORD kieu = WS_TABSTOP | ES_AUTOHSCROLL;
        if (loai == LoaiNhapHop::SoNguyen) kieu |= ES_NUMBER;
        if (laChiDoc) kieu |= ES_READONLY;
        HWND e = tao(L"EDIT", giaTri, kieu, id, x + 12, y + 24 + 10, w - 24, 20);
        SendMessageW(e, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, 0);
        SendMessageW(e, EM_SETLIMITTEXT, gioiHan, 0);
        if (!laChiDoc && (loai == LoaiNhapHop::SoThuc || loai == LoaiNhapHop::Ngay)) {
            SetWindowSubclass(e, locKyTuHop, static_cast<UINT_PTR>(id), static_cast<DWORD_PTR>(loai));
        }
        return e;
    }

    HWND chon(const wstring& ten, int id, int x, int y, int w, const vector<wstring>& cacMuc, int macDinh = 0) {
        if (!ten.empty()) nhanDam(ten, x, y, w);
        HWND cb = tao(WC_COMBOBOXW, L"", WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST | CBS_OWNERDRAWFIXED | CBS_HASSTRINGS,
                      id, x, y + 24, w, 280);
        for (const wstring& muc : cacMuc) SendMessageW(cb, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(muc.c_str()));
        SendMessageW(cb, CB_SETCURSEL, max(0, min(macDinh, static_cast<int>(cacMuc.size()) - 1)), 0);
        SetWindowSubclass(cb, thuTucHopChon, 1, reinterpret_cast<DWORD_PTR>(this));
        return cb;
    }

    HWND danhDau(const wstring& ten, int id, int x, int y, int w, bool giaTri = false) {
        HWND b = tao(L"BUTTON", ten, WS_TABSTOP | BS_OWNERDRAW, id, x, y, w, 30);
        SetWindowSubclass(b, thuTucNut, 1, reinterpret_cast<DWORD_PTR>(this));
        danhDauGiaTri[id] = giaTri;
        return b;
    }

    HWND nut(const wstring& noiDung, int id, int x, int y, int w,
             KieuNutHop kieu = KieuNutHop::Phu, wchar_t icon = 0, int ch = 40) {
        HWND n = tao(L"BUTTON", noiDung, WS_TABSTOP | BS_OWNERDRAW, id, x, y, w, ch);
        kieuNut[n] = kieu;
        if (icon) iconNut[n] = icon;
        SetWindowSubclass(n, thuTucNut, 1, reinterpret_cast<DWORD_PTR>(this));
        return n;
    }

    void ve(HDC dich) {
        RECT toan = {0, 0, max(1, rong), max(1, cao)};
        BoDem dem(dich, toan);
        HDC dc = dem.dc;
        toNen(dc, toan, Mau::NEN);
        RECT the = {18, 16, rong - 18, cao - 16};
        veThe(dc, the, 16);

        // Dau the hop thoai
        int xDau = the.left + 24, yDau = the.top + 20, wDau = the.right - the.left - 48;
        veVongTron(dc, xDau + 20, yDau + 20, 20, Mau::PHU_NEN);
        veIcon(dc, iconDau, {xDau, yDau, xDau + 40, yDau + 40}, font->icon, Mau::CHINH);
        veChu(dc, tieuDeThe, {xDau + 52, yDau - 1, xDau + wDau, yDau + 22}, font->dam, Mau::CHU);
        veChu(dc, phuDeThe, {xDau + 52, yDau + 22, xDau + wDau, yDau + 42}, font->nho, Mau::CHU_MO);
        RECT ke = {xDau, yDau + 52, the.right - 24, yDau + 53};
        toNen(dc, ke, Mau::VIEN);
        if (onVeThem) onVeThem(dc);

        // Khung nhap
        for (const auto& muc : khungNhap) {
            HWND e = o(muc.first);
            if (!e || !(GetWindowLongPtrW(e, GWL_STYLE) & WS_VISIBLE)) continue;
            bool laChiDoc = !IsWindowEnabled(e) || (GetWindowLongPtrW(e, GWL_STYLE) & ES_READONLY);
            bool tieuDiem = (oDangChon == muc.first) && !laChiDoc;
            RECT r = muc.second;
            if (tieuDiem) {
                RECT ngoai = r;
                InflateRect(&ngoai, 3, 3);
                veVienBoGoc(dc, ngoai, 11, Mau::CHINH, 3.0f, 45);
            }
            veHinhBoGoc(dc, r, 8, laChiDoc ? Mau::O_CHI_DOC : Mau::THE,
                        tieuDiem ? Mau::CHINH : Mau::VIEN_O, tieuDiem ? 1.6f : 1.0f);
        }
    }

    void veNut(const DRAWITEMSTRUCT* ve) {
        HWND nh = ve->hwndItem;
        int id = static_cast<int>(ve->CtlID);
        RECT r = ve->rcItem;
        bool nhan = (ve->itemState & ODS_SELECTED) != 0;
        bool khoa = (ve->itemState & ODS_DISABLED) != 0;
        bool re = (nutDangRe == nh) && !khoa;
        bool tieuDiem = (ve->itemState & ODS_FOCUS) && !(ve->itemState & ODS_NOFOCUSRECT);
        wstring noiDung = chuCuaSo(nh);
        BoDem dem(ve->hDC, r);
        HDC dc = dem.dc;
        toNen(dc, r, Mau::THE);

        if (danhDauGiaTri.count(id)) {
            bool co = danhDauGiaTri[id];
            int giua = (r.top + r.bottom) / 2;
            RECT hop = {r.left + 2, giua - 10, r.left + 22, giua + 10};
            if (co) {
                veHinhBoGoc(dc, hop, 6, khoa ? Mau::CHU_KHOA : (re ? Mau::CHINH_RE : Mau::CHINH));
                veIcon(dc, Icon::DANH_DAU, hop, font->icon, RGB(255, 255, 255));
            } else {
                veHinhBoGoc(dc, hop, 6, Mau::THE, re ? Mau::CHINH : Mau::VIEN_O, 1.5f);
            }
            if (tieuDiem) {
                RECT ngoai = hop;
                InflateRect(&ngoai, 3, 3);
                veVienBoGoc(dc, ngoai, 8, Mau::CHINH, 2.0f, 90);
            }
            veChu(dc, noiDung, {r.left + 32, r.top, r.right, r.bottom}, font->thuong, khoa ? Mau::CHU_KHOA : Mau::CHU);
            return;
        }

        KieuNutHop kieu = kieuNut.count(nh) ? kieuNut[nh] : KieuNutHop::Phu;
        wchar_t icon = iconNut.count(nh) ? iconNut[nh] : 0;
        COLORREF nen = Mau::THE, mau = Mau::CHU, vien = Mau::VIEN_O;
        if (kieu == KieuNutHop::Chinh) {
            nen = nhan ? Mau::CHINH_NHAN : re ? Mau::CHINH_RE : Mau::CHINH;
            mau = RGB(255, 255, 255);
            vien = CLR_INVALID;
        } else if (kieu == KieuNutHop::NguyHiem) {
            nen = nhan ? RGB(245, 200, 194) : re ? Mau::LOI_RE : Mau::LOI_NEN;
            mau = Mau::LOI;
            vien = CLR_INVALID;
        } else {
            nen = nhan ? Mau::THANH_BEN_RE : re ? Mau::THANH_BEN : Mau::THE;
            mau = Mau::CHU;
            vien = Mau::VIEN_O;
        }
        if (khoa) { nen = Mau::NUT_KHOA; mau = Mau::CHU_KHOA; vien = CLR_INVALID; }
        veHinhBoGoc(dc, r, 8, nen, vien, 1.0f);
        int rongChu = doChu(dc, noiDung, font->nut).cx;
        int rongIcon = icon && coFontIcon() ? (noiDung.empty() ? 16 : 24) : 0;
        int bd = max(static_cast<int>(r.left) + 10, static_cast<int>(r.left + r.right - rongChu - rongIcon) / 2);
        if (rongIcon) {
            veIcon(dc, icon, {bd, r.top, bd + 16, r.bottom}, font->icon, mau);
        }
        veChu(dc, noiDung, {bd + rongIcon, r.top, r.right - 8, r.bottom}, font->nut, mau);
        if (tieuDiem) {
            RECT ngoai = r;
            InflateRect(&ngoai, -2, -2);
            veVienBoGoc(dc, ngoai, 6, kieu == KieuNutHop::Chinh ? RGB(255, 255, 255) : Mau::CHINH, 1.5f, 170);
        }
    }

    void veHopChon(HWND hop, HDC dc) {
        RECT r;
        GetClientRect(hop, &r);
        toNen(dc, r, Mau::THE);
        bool bat = IsWindowEnabled(hop) != FALSE;
        bool tieuDiem = GetFocus() == hop || SendMessageW(hop, CB_GETDROPPEDSTATE, 0, 0);
        veHinhBoGoc(dc, r, 8, bat ? Mau::THE : Mau::O_CHI_DOC,
                    (tieuDiem && bat) ? Mau::CHINH : Mau::VIEN_O, (tieuDiem && bat) ? 1.6f : 1.0f);
        int i = static_cast<int>(SendMessageW(hop, CB_GETCURSEL, 0, 0));
        wstring noiDung;
        if (i >= 0) {
            int n = static_cast<int>(SendMessageW(hop, CB_GETLBTEXTLEN, i, 0));
            if (n > 0) {
                noiDung.assign(static_cast<size_t>(n) + 1, L'\0');
                SendMessageW(hop, CB_GETLBTEXT, i, reinterpret_cast<LPARAM>(&noiDung[0]));
                noiDung.resize(n);
            }
        }
        veChu(dc, noiDung, {r.left + 12, r.top, r.right - 36, r.bottom}, font->thuong, bat ? Mau::CHU : Mau::CHU_KHOA);
        veIcon(dc, Icon::MUI_TEN_XUONG, {r.right - 34, r.top, r.right - 10, r.bottom},
               font->icon, bat ? Mau::CHU_MO : Mau::CHU_KHOA);
    }

    void veMucHop(const DRAWITEMSTRUCT* ve) {
        if (ve->itemState & ODS_COMBOBOXEDIT) {
            InvalidateRect(ve->hwndItem, nullptr, FALSE);
            return;
        }
        if (ve->itemID == static_cast<UINT>(-1)) return;
        RECT r = ve->rcItem;
        bool chon = (ve->itemState & ODS_SELECTED) != 0;
        toNen(ve->hDC, r, chon ? Mau::PHU_NEN : Mau::THE);
        int n = static_cast<int>(SendMessageW(ve->hwndItem, CB_GETLBTEXTLEN, ve->itemID, 0));
        if (n <= 0) return;
        wstring noiDung(static_cast<size_t>(n) + 1, L'\0');
        SendMessageW(ve->hwndItem, CB_GETLBTEXT, ve->itemID, reinterpret_cast<LPARAM>(&noiDung[0]));
        noiDung.resize(n);
        veChu(ve->hDC, noiDung, {r.left + 12, r.top, r.right - 8, r.bottom},
              font->thuong, chon ? Mau::PHU_CHU : Mau::CHU);
    }

    static LRESULT CALLBACK thuTucNut(HWND nh, UINT msg, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR thamSo) {
        HopThoai* dlg = reinterpret_cast<HopThoai*>(thamSo);
        switch (msg) {
            case WM_MOUSEMOVE:
                if (dlg->nutDangRe != nh) {
                    HWND cu = dlg->nutDangRe;
                    dlg->nutDangRe = nh;
                    if (cu && IsWindow(cu)) InvalidateRect(cu, nullptr, FALSE);
                    InvalidateRect(nh, nullptr, FALSE);
                    TRACKMOUSEEVENT td = {sizeof(td), TME_LEAVE, nh, 0};
                    TrackMouseEvent(&td);
                }
                break;
            case WM_MOUSELEAVE:
                if (dlg->nutDangRe == nh) {
                    dlg->nutDangRe = nullptr;
                    InvalidateRect(nh, nullptr, FALSE);
                }
                break;
            case WM_SETCURSOR:
                if (IsWindowEnabled(nh)) {
                    SetCursor(LoadCursor(nullptr, IDC_HAND));
                    return TRUE;
                }
                break;
            case WM_ERASEBKGND:
                return 1;
            case WM_NCDESTROY:
                if (dlg->nutDangRe == nh) dlg->nutDangRe = nullptr;
                RemoveWindowSubclass(nh, thuTucNut, id);
                break;
        }
        return DefSubclassProc(nh, msg, w, l);
    }

    static LRESULT CALLBACK thuTucHopChon(HWND cb, UINT msg, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR thamSo) {
        HopThoai* dlg = reinterpret_cast<HopThoai*>(thamSo);
        switch (msg) {
            case WM_PAINT: {
                PAINTSTRUCT ps;
                HDC dc = BeginPaint(cb, &ps);
                RECT r;
                GetClientRect(cb, &r);
                {
                    BoDem dem(dc, r);
                    dlg->veHopChon(cb, dem.dc);
                }
                EndPaint(cb, &ps);
                return 0;
            }
            case WM_ERASEBKGND:
                return 1;
            case WM_SETFOCUS: case WM_KILLFOCUS: case WM_ENABLE: case CB_SETCURSEL: {
                LRESULT kq = DefSubclassProc(cb, msg, w, l);
                InvalidateRect(cb, nullptr, FALSE);
                return kq;
            }
            case WM_NCDESTROY:
                RemoveWindowSubclass(cb, thuTucHopChon, id);
                break;
        }
        return DefSubclassProc(cb, msg, w, l);
    }

    static LRESULT CALLBACK thuTuc(HWND hwnd, UINT tin, WPARAM w, LPARAM l) {
        HopThoai* dlg = reinterpret_cast<HopThoai*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        if (tin == WM_NCCREATE) {
            dlg = static_cast<HopThoai*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);
            dlg->h = hwnd;
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(dlg));
        }
        if (!dlg) return DefWindowProcW(hwnd, tin, w, l);
        try {
            switch (tin) {
                case WM_CREATE: {
                    dlg->coNen = CreateSolidBrush(Mau::NEN);
                    dlg->coThe = CreateSolidBrush(Mau::THE);
                    dlg->coChiDoc = CreateSolidBrush(Mau::O_CHI_DOC);
                    RECT rc;
                    GetClientRect(hwnd, &rc);
                    dlg->rong = rc.right;
                    dlg->cao = rc.bottom;
                    dlg->dangTao = true;
                    if (dlg->onTao) dlg->onTao(*dlg);
                    dlg->dangTao = false;
                    return 0;
                }
                case WM_COMMAND: {
                    int id = LOWORD(w), suKien = HIWORD(w);
                    HWND con = reinterpret_cast<HWND>(l);
                    if (con && dlg->khungNhap.count(id) && (suKien == EN_SETFOCUS || suKien == EN_KILLFOCUS)) {
                        if (suKien == EN_SETFOCUS) dlg->oDangChon = id;
                        else if (dlg->oDangChon == id) dlg->oDangChon = -1;
                        RECT r = dlg->khungNhap[id];
                        InflateRect(&r, 5, 5);
                        InvalidateRect(hwnd, &r, FALSE);
                    }
                    if (con && (suKien == CBN_DROPDOWN || suKien == CBN_CLOSEUP)) InvalidateRect(con, nullptr, FALSE);
                    if (suKien == BN_CLICKED && dlg->danhDauGiaTri.count(id)) {
                        dlg->datDanhDau(id, !dlg->daDanhDau(id));
                    }
                    if (!dlg->dangTao && dlg->onLenh) dlg->onLenh(*dlg, id, suKien);
                    return 0;
                }
                case WM_MEASUREITEM: {
                    MEASUREITEMSTRUCT* m = reinterpret_cast<MEASUREITEMSTRUCT*>(l);
                    if (m->CtlType == ODT_COMBOBOX) {
                        m->itemHeight = (m->itemID == static_cast<UINT>(-1)) ? 34 : 32;
                        return TRUE;
                    }
                    break;
                }
                case WM_DRAWITEM: {
                    DRAWITEMSTRUCT* d = reinterpret_cast<DRAWITEMSTRUCT*>(l);
                    if (d->CtlType == ODT_COMBOBOX) dlg->veMucHop(d);
                    else if (d->CtlType == ODT_BUTTON) dlg->veNut(d);
                    return TRUE;
                }
                case WM_CTLCOLORSTATIC: {
                    HDC dc = reinterpret_cast<HDC>(w);
                    HWND con = reinterpret_cast<HWND>(l);
                    wchar_t lop[16] = {};
                    GetClassNameW(con, lop, 16);
                    if (lstrcmpiW(lop, L"Edit") == 0) {
                        SetTextColor(dc, Mau::CHU);
                        SetBkColor(dc, Mau::O_CHI_DOC);
                        return reinterpret_cast<LRESULT>(dlg->coChiDoc);
                    }
                    auto it = dlg->mauChuNhan.find(con);
                    SetTextColor(dc, it == dlg->mauChuNhan.end() ? Mau::CHU_MO : it->second);
                    SetBkMode(dc, TRANSPARENT);
                    SetBkColor(dc, Mau::THE);
                    return reinterpret_cast<LRESULT>(dlg->coThe);
                }
                case WM_CTLCOLOREDIT: {
                    HDC dc = reinterpret_cast<HDC>(w);
                    SetTextColor(dc, Mau::CHU);
                    SetBkColor(dc, Mau::THE);
                    return reinterpret_cast<LRESULT>(dlg->coThe);
                }
                case WM_CTLCOLORLISTBOX: {
                    HDC dc = reinterpret_cast<HDC>(w);
                    SetBkColor(dc, Mau::THE);
                    return reinterpret_cast<LRESULT>(dlg->coThe);
                }
                case WM_LBUTTONDOWN: {
                    POINT p = {static_cast<short>(LOWORD(l)), static_cast<short>(HIWORD(l))};
                    for (const auto& muc : dlg->khungNhap) {
                        HWND e = dlg->o(muc.first);
                        if (e && PtInRect(&muc.second, p) && IsWindowEnabled(e)) { SetFocus(e); break; }
                    }
                    return 0;
                }
                case WM_ERASEBKGND:
                    return 1;
                case WM_PAINT: {
                    PAINTSTRUCT ps;
                    HDC dc = BeginPaint(hwnd, &ps);
                    dlg->ve(dc);
                    EndPaint(hwnd, &ps);
                    return 0;
                }
                case WM_CLOSE:
                    DestroyWindow(hwnd);
                    return 0;
                case WM_DESTROY:
                    DeleteObject(dlg->coNen);
                    DeleteObject(dlg->coThe);
                    DeleteObject(dlg->coChiDoc);
                    dlg->coNen = dlg->coThe = dlg->coChiDoc = nullptr;
                    return 0;
            }
        } catch (const exception& e) {
            dlg->baoLoi(e.what());
            return 0;
        }
        return DefWindowProcW(hwnd, tin, w, l);
    }

    void chayModal(HWND chu, int chieuRongKhach, int chieuCaoKhach) {
        WNDCLASSW lop = {};
        lop.lpfnWndProc = thuTuc;
        lop.hInstance = GetModuleHandleW(nullptr);
        lop.lpszClassName = L"NhaHangHopThoai";
        lop.hCursor = LoadCursor(nullptr, IDC_ARROW);
        HICON iconLon = static_cast<HICON>(LoadImageW(lop.hInstance, MAKEINTRESOURCEW(1), IMAGE_ICON, 32, 32, LR_DEFAULTCOLOR | LR_SHARED));
        HICON iconNho = static_cast<HICON>(LoadImageW(lop.hInstance, MAKEINTRESOURCEW(1), IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR | LR_SHARED));
        lop.hIcon = iconLon ? iconLon : LoadIcon(nullptr, IDI_APPLICATION);
        if (!RegisterClassW(&lop) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
            throw runtime_error("Không đăng ký được cửa sổ hộp thoại.");
        }

        DWORD kieu = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_CLIPCHILDREN;
        RECT kichThuoc = {0, 0, chieuRongKhach, chieuCaoKhach};
        AdjustWindowRectEx(&kichThuoc, kieu, FALSE, WS_EX_CONTROLPARENT);
        int w = kichThuoc.right - kichThuoc.left;
        int ch = kichThuoc.bottom - kichThuoc.top;

        RECT rChu;
        GetWindowRect(chu, &rChu);
        MONITORINFO mh = {};
        mh.cbSize = sizeof(mh);
        GetMonitorInfoW(MonitorFromWindow(chu, MONITOR_DEFAULTTONEAREST), &mh);
        int x = max(static_cast<int>(mh.rcWork.left), (static_cast<int>(rChu.left + rChu.right) - w) / 2);
        int y = max(static_cast<int>(mh.rcWork.top), (static_cast<int>(rChu.top + rChu.bottom) - ch) / 2);
        x = min(x, static_cast<int>(mh.rcWork.right) - w);
        y = min(y, static_cast<int>(mh.rcWork.bottom) - ch);

        HWND win = CreateWindowExW(WS_EX_CONTROLPARENT, lop.lpszClassName, tieuDeCuaSo.c_str(),
                                   kieu, x, y, w, ch, chu, nullptr, lop.hInstance, this);
        if (!win) throw runtime_error("Không mở được cửa sổ hộp thoại.");
        if (iconLon) SendMessageW(win, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(iconLon));
        if (iconNho) SendMessageW(win, WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(iconNho));

        EnableWindow(chu, FALSE);
        ShowWindow(win, SW_SHOW);
        RedrawWindow(win, nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW);
        if (idTieuDiemBanDau > 0 && o(idTieuDiemBanDau)) SetFocus(o(idTieuDiemBanDau));

        MSG tin = {};
        while (IsWindow(win)) {
            int kq = GetMessageW(&tin, nullptr, 0, 0);
            if (kq <= 0) {
                DestroyWindow(win);
                if (kq == 0) PostQuitMessage(static_cast<int>(tin.wParam));
                break;
            }
            if (tin.message == WM_KEYDOWN && tin.wParam == VK_ESCAPE) {
                DestroyWindow(win);
                continue;
            }
            if (tin.message == WM_KEYDOWN && tin.wParam == VK_RETURN && idNutMacDinh > 0) {
                HWND dangFocus = GetFocus();
                wchar_t lopFocus[32] = {};
                if (dangFocus) GetClassNameW(dangFocus, lopFocus, 32);
                bool dangMoCombo = (lstrcmpiW(lopFocus, L"ComboBox") == 0) &&
                                   SendMessageW(dangFocus, CB_GETDROPPEDSTATE, 0, 0);
                bool laNut = (lstrcmpiW(lopFocus, L"Button") == 0);
                if (!dangMoCombo) {
                    int idBam = idNutMacDinh;
                    if (laNut) {
                        int idFocus = GetDlgCtrlID(dangFocus);
                        if (danhDauGiaTri.count(idFocus)) idBam = 0;
                        else idBam = idFocus;
                    }
                    if (idBam > 0 && o(idBam) && IsWindowEnabled(o(idBam))) {
                        SendMessageW(win, WM_COMMAND, MAKEWPARAM(idBam, BN_CLICKED),
                                     reinterpret_cast<LPARAM>(o(idBam)));
                        continue;
                    }
                }
            }
            if (!IsDialogMessageW(win, &tin)) {
                TranslateMessage(&tin);
                DispatchMessageW(&tin);
            }
        }
        if (IsWindow(chu)) {
            EnableWindow(chu, TRUE);
            SetForegroundWindow(chu);
        }
    }
};

// ID dieu khien noi bo dung chung trong cac hop thoai.
enum IdHop {
    ID_MA = 1001, ID_TEN, ID_SDT, ID_GIOITINH, ID_EMAIL, ID_DIEM, ID_HANG,
    ID_CHUCVU, ID_LUONG, ID_PHUCAP, ID_NGAYCONG, ID_NGAYNGHI, ID_TONGLUONG,
    ID_LOAI, ID_GIA, ID_TON, ID_PHU, ID_NHAN_PHU, ID_CHECK, ID_CHON_ANH, ID_TEN_ANH,
    ID_SOGHE, ID_TRANGTHAI, ID_BAN_DICH,
    ID_PC_NV, ID_PC_NGAY, ID_PC_NHIEMVU,
    ID_NHAPKHO_SL, ID_TON_KHADUNG,
    ID_LUU = 1100, ID_XOA, ID_DONG
};

wstring dinhDangHangTuDiem(int diem) {
    if (diem >= 1000) return L"Kim cương (Giảm 15%)";
    if (diem >= 500) return L"Vàng (Giảm 10%)";
    if (diem >= 200) return L"Bạc (Giảm 5%)";
    return L"Thường (Giảm 0%)";
}

string gioiTinhTuChiSo(int idx) {
    if (idx == 0) return "Nam";
    if (idx == 1) return "Nữ";
    return "Khác";
}

int chiSoGioiTinh(const string& gt) {
    if (gt == "Nam") return 0;
    if (gt == "Nu" || gt == "Nữ") return 1;
    return 2;
}

}  // namespace

// ==================== 1. Hop thoai Khach hang ====================

KetQuaHopThoai moHopThoaiKhachHang(HWND chu, DichVuNhaHang& dichVu, const BoFont& font, const KhachHang& khach) {
    KetQuaHopThoai kq;
    bool quanLy = dichVu.laQuanLy();
    HopThoai dlg;
    dlg.font = &font;
    dlg.iconDau = Icon::KHACH;
    dlg.tieuDeCuaSo = L"Thông tin khách hàng • " + rong(khach.getMa());
    dlg.tieuDeThe = L"Hồ sơ khách hàng " + rong(khach.getMa());
    dlg.phuDeThe = quanLy ? L"Chỉnh sửa hồ sơ, điểm tích lũy hoặc xóa khách hàng."
                          : L"Cập nhật thông tin liên hệ (chỉ quản lý được sửa điểm hoặc xóa).";
    dlg.idNutMacDinh = ID_LUU;
    dlg.idTieuDiemBanDau = ID_TEN;

    const int W = 540, X = 42, RW = W - 84, NUA = (RW - 16) / 2;
    dlg.onTao = [&](HopThoai& d) {
        int y = 104;
        d.nhap(L"Mã khách hàng", ID_MA, X, y, NUA, rong(khach.getMa()), LoaiNhapHop::Chuoi, true);
        d.nhap(L"Điểm tích lũy", ID_DIEM, X + NUA + 16, y, RW - NUA - 16, so(khach.getDiemTichLuy()),
               LoaiNhapHop::SoNguyen, !quanLy);
        y += 74;
        d.nhap(L"Hạng thành viên & ưu đãi", ID_HANG, X, y, RW, dinhDangHangTuDiem(khach.getDiemTichLuy()),
               LoaiNhapHop::Chuoi, true);
        y += 74;
        d.nhap(L"Họ và tên", ID_TEN, X, y, RW, rong(khach.getTen()));
        y += 74;
        d.nhap(L"Điện thoại (10 số, đầu 0)", ID_SDT, X, y, NUA, rong(khach.getSoDienThoai()),
               LoaiNhapHop::SoNguyen, false, 15);
        d.chon(L"Giới tính", ID_GIOITINH, X + NUA + 16, y, RW - NUA - 16,
               {L"Nam", L"Nữ", L"Khác"}, chiSoGioiTinh(khach.getGioiTinh()));
        y += 74;
        d.nhap(L"Email", ID_EMAIL, X, y, RW, rong(khach.getEmail()), LoaiNhapHop::Chuoi, false, 254);
        y += 88;
        if (quanLy) {
            d.nut(L"Xóa khách hàng", ID_XOA, X, y, 150, KieuNutHop::NguyHiem, Icon::XOA);
            d.nut(L"Đóng", ID_DONG, X + RW - 104 - 12 - 148, y, 104, KieuNutHop::Phu);
            d.nut(L"Lưu sửa đổi", ID_LUU, X + RW - 148, y, 148, KieuNutHop::Chinh, Icon::LUU);
        } else {
            d.nut(L"Đóng", ID_DONG, X + RW - 104 - 12 - 156, y, 104, KieuNutHop::Phu);
            d.nut(L"Lưu sửa đổi", ID_LUU, X + RW - 156, y, 156, KieuNutHop::Chinh, Icon::LUU);
        }
    };

    dlg.onLenh = [&](HopThoai& d, int id, int suKien) {
        if (id == ID_DIEM && suKien == EN_CHANGE) {
            int diem = 0;
            try { diem = stoi(d.duLieu(ID_DIEM)); } catch (...) { diem = 0; }
            d.gan(ID_HANG, dinhDangHangTuDiem(max(0, diem)));
            return;
        }
        if (suKien != BN_CLICKED) return;
        if (id == ID_DONG) { d.dong(); return; }
        if (id == ID_LUU) {
            int diem = static_cast<int>(d.soNhap(ID_DIEM, "Điểm tích lũy", true));
            KhachHang moi(khach.getMa(), d.duLieu(ID_TEN), d.duLieu(ID_SDT),
                          gioiTinhTuChiSo(d.luaChon(ID_GIOITINH)), diem, d.duLieu(ID_EMAIL));
            dichVu.luuKhachHang(moi, false);
            kq.daThayDoi = true;
            kq.thongBao = L"Đã cập nhật hồ sơ khách hàng " + rong(khach.getMa()) + L".";
            d.dong();
        } else if (id == ID_XOA && quanLy) {
            if (!d.xacNhan(L"Xóa khách hàng " + rong(khach.getMa() + " - " + khach.getTen()) +
                           L"? Thao tác này không thể hoàn tác.")) return;
            dichVu.xoaKhachHang(khach.getMa());
            kq.daThayDoi = true;
            kq.thongBao = L"Đã xóa khách hàng " + rong(khach.getMa()) + L".";
            d.dong();
        }
    };

    dlg.chayModal(chu, W, 568);
    return kq;
}

// ==================== 2. Hop thoai Nhan vien ====================

KetQuaHopThoai moHopThoaiNhanVien(HWND chu, DichVuNhaHang& dichVu, const BoFont& font, const NhanVien& nv) {
    KetQuaHopThoai kq;
    HopThoai dlg;
    dlg.font = &font;
    dlg.iconDau = Icon::NHAN_VIEN;
    dlg.tieuDeCuaSo = L"Thông tin nhân viên • " + rong(nv.getMa());
    dlg.tieuDeThe = L"Hồ sơ & bảng công " + rong(nv.getMa());
    dlg.phuDeThe = L"Cập nhật chức vụ, chấm công (tổng ngày công + nghỉ ≤ 31) và lương thực nhận.";
    dlg.idNutMacDinh = ID_LUU;
    dlg.idTieuDiemBanDau = ID_TEN;

    auto capNhatLuong = [](HopThoai& d) {
        try {
            double luong = stod(d.duLieu(ID_LUONG));
            double pc = stod(d.duLieu(ID_PHUCAP));
            int cong = stoi(d.duLieu(ID_NGAYCONG));
            double tong = (cong <= 0) ? 0.0 : (round(luong * cong / 26.0) + pc);
            d.gan(ID_TONGLUONG, tien(tong));
        } catch (...) {
            d.gan(ID_TONGLUONG, L"—");
        }
    };

    const int W = 560, X = 42, RW = W - 84, NUA = (RW - 16) / 2;
    dlg.onTao = [&](HopThoai& d) {
        int y = 104;
        d.nhap(L"Mã nhân viên", ID_MA, X, y, NUA, rong(nv.getMa()), LoaiNhapHop::Chuoi, true);
        d.nhap(L"Chức vụ", ID_CHUCVU, X + NUA + 16, y, RW - NUA - 16, rong(nv.getChucVu()));
        y += 74;
        d.nhap(L"Họ và tên", ID_TEN, X, y, RW, rong(nv.getTen()));
        y += 74;
        d.nhap(L"Điện thoại (10 số, đầu 0)", ID_SDT, X, y, NUA, rong(nv.getSoDienThoai()),
               LoaiNhapHop::SoNguyen, false, 15);
        d.chon(L"Giới tính", ID_GIOITINH, X + NUA + 16, y, RW - NUA - 16,
               {L"Nam", L"Nữ", L"Khác"}, chiSoGioiTinh(nv.getGioiTinh()));
        y += 74;
        d.nhap(L"Lương cơ bản (đ)", ID_LUONG, X, y, NUA, so(nv.getLuongCoBan()), LoaiNhapHop::SoThuc);
        d.nhap(L"Phụ cấp (đ)", ID_PHUCAP, X + NUA + 16, y, RW - NUA - 16, so(nv.getPhuCap()), LoaiNhapHop::SoThuc);
        y += 74;
        int ba = (RW - 24) / 3;
        d.nhap(L"Ngày công (0–31)", ID_NGAYCONG, X, y, ba, so(nv.getSoNgayCong()), LoaiNhapHop::SoNguyen, false, 2);
        d.nhap(L"Ngày nghỉ (0–31)", ID_NGAYNGHI, X + ba + 12, y, ba, so(nv.getSoNgayNghi()), LoaiNhapHop::SoNguyen, false, 2);
        d.nhap(L"Tổng lương thực nhận", ID_TONGLUONG, X + 2 * (ba + 12), y, RW - 2 * (ba + 12),
               tien(nv.tinhLuong()), LoaiNhapHop::Chuoi, true);
        y += 88;
        d.nut(L"Xóa nhân viên", ID_XOA, X, y, 150, KieuNutHop::NguyHiem, Icon::XOA);
        d.nut(L"Đóng", ID_DONG, X + RW - 104 - 12 - 148, y, 104, KieuNutHop::Phu);
        d.nut(L"Lưu sửa đổi", ID_LUU, X + RW - 148, y, 148, KieuNutHop::Chinh, Icon::LUU);
    };

    dlg.onLenh = [&](HopThoai& d, int id, int suKien) {
        if (suKien == EN_CHANGE && (id == ID_LUONG || id == ID_PHUCAP || id == ID_NGAYCONG)) {
            capNhatLuong(d);
            return;
        }
        if (suKien != BN_CLICKED) return;
        if (id == ID_DONG) { d.dong(); return; }
        if (id == ID_LUU) {
            double luong = d.soNhap(ID_LUONG, "Lương cơ bản");
            double phuCap = d.soNhap(ID_PHUCAP, "Phụ cấp");
            int ngayCong = static_cast<int>(d.soNhap(ID_NGAYCONG, "Ngày công", true));
            int ngayNghi = static_cast<int>(d.soNhap(ID_NGAYNGHI, "Ngày nghỉ", true));
            NhanVien moi(nv.getMa(), d.duLieu(ID_TEN), d.duLieu(ID_SDT), gioiTinhTuChiSo(d.luaChon(ID_GIOITINH)),
                         d.duLieu(ID_CHUCVU), luong, phuCap, ngayCong, ngayNghi);
            dichVu.luuNhanVien(moi, false);
            kq.daThayDoi = true;
            kq.thongBao = L"Đã cập nhật hồ sơ nhân viên " + rong(nv.getMa()) + L".";
            d.dong();
        } else if (id == ID_XOA) {
            if (!d.xacNhan(L"Xóa nhân viên " + rong(nv.getMa() + " - " + nv.getTen()) +
                           L"? Thao tác này không thể hoàn tác.")) return;
            dichVu.xoaNhanVien(nv.getMa());
            kq.daThayDoi = true;
            kq.thongBao = L"Đã xóa nhân viên " + rong(nv.getMa()) + L".";
            d.dong();
        }
    };

    dlg.chayModal(chu, W, 568);
    return kq;
}

// ==================== 3. Hop thoai Mon an / Nuoc uong ====================

KetQuaHopThoai moHopThoaiMon(HWND chu, DichVuNhaHang& dichVu, const BoFont& font, KhoAnh& anh,
                             const Mon* monSua, int loaiMacDinh) {
    KetQuaHopThoai kq;
    bool quanLy = dichVu.laQuanLy();
    bool themMoi = (monSua == nullptr);
    bool laNuocBanDau = themMoi ? (loaiMacDinh == 1) : (monSua->getLoai() == "Nuoc uong");
    string anhChon = themMoi ? "" : monSua->getHinhAnh();
    unique_ptr<Gdiplus::Bitmap> anhMoiBmp;

    auto moTaAnh = [&]() -> wstring {
        if (anhChon.empty()) return L"Đang dùng ảnh minh họa mặc định theo nhóm món.";
        wstring tenTep = rong(anhChon);
        size_t vt = tenTep.find_last_of(L"\\/");
        if (vt != wstring::npos) tenTep = tenTep.substr(vt + 1);
        return L"Tệp ảnh: " + tenTep;
    };

    HopThoai dlg;
    dlg.font = &font;
    dlg.iconDau = Icon::THUC_DON;
    if (!quanLy && monSua) {
        dlg.tieuDeCuaSo = L"Chi tiết món • " + rong(monSua->getTen());
        dlg.tieuDeThe = rong(monSua->getTen());
        dlg.phuDeThe = L"Thông tin chi tiết món trong thực đơn nhà hàng.";
        dlg.idNutMacDinh = ID_DONG;
        dlg.idTieuDiemBanDau = ID_DONG;
    } else {
        dlg.tieuDeCuaSo = themMoi ? L"Thêm món mới" : L"Thông tin món • " + rong(monSua->getMa());
        dlg.tieuDeThe = themMoi ? L"Thêm món vào thực đơn" : L"Chỉnh sửa món " + rong(monSua->getMa());
        dlg.phuDeThe = themMoi ? L"Chọn loại món, nhập giá bán, tồn kho và chọn hình ảnh minh họa."
                               : L"Chỉnh sửa thông tin món (không đổi loại và tồn kho ≥ số đang giữ).";
        dlg.idNutMacDinh = ID_LUU;
        dlg.idTieuDiemBanDau = ID_TEN;
    }

    const int W = 560, X = 42, RW = W - 84, NUA = (RW - 16) / 2;

    if (!quanLy && monSua) {
        // Che do xem chi tiet chi doc cho Khach hang kem anh lon xem truoc
        RECT rAnh = {X, 100, X + RW, 256};
        int khaDung = dichVu.tonKhoKhaDung(monSua->getMa());
        dlg.onVeThem = [&](HDC dc) {
            anh.veAnhMon(dc, monSua->getMa(), monSua->getLoai(), monSua->getTen(), monSua->getHinhAnh(), rAnh, 12);
            veVienBoGoc(dc, rAnh, 12, Mau::VIEN, 1.0f);
            wstring tt = khaDung > 0 ? L"Đang phục vụ" : L"Tạm hết món";
            COLORREF nenH = khaDung > 0 ? Mau::TOT_NEN : Mau::LOI_NEN;
            COLORREF chuH = khaDung > 0 ? Mau::TOT : Mau::LOI;
            int wH = doRongHuyHieu(dc, tt, font.nhoDam);
            veHuyHieu(dc, tt, {rAnh.right - 10 - wH, rAnh.top + 10, rAnh.right - 10, rAnh.top + 34},
                      nenH, chuH, font.nhoDam);
        };
        dlg.onTao = [&](HopThoai& d) {
            int y = 268;
            int ba = (RW - 24) / 3;
            d.nhap(L"Mã món", ID_MA, X, y, ba, rong(monSua->getMa()), LoaiNhapHop::Chuoi, true);
            d.nhap(L"Nhóm món", ID_LOAI, X + ba + 12, y, ba,
                   laNuocBanDau ? L"Nước uống" : L"Món ăn", LoaiNhapHop::Chuoi, true);
            d.nhap(L"Tình trạng", ID_TON, X + 2 * (ba + 12), y, RW - 2 * (ba + 12),
                   khaDung > 0 ? L"Còn hàng" : L"Tạm hết", LoaiNhapHop::Chuoi, true);
            y += 74;
            d.nhap(L"Tên món", ID_TEN, X, y, RW, rong(monSua->getTen()), LoaiNhapHop::Chuoi, true);
            y += 74;
            wstring giaHien = tien(monSua->getGia());
            if (laNuocBanDau) giaHien += L" (Size M · S -5k · L +5k)";
            d.nhap(L"Giá bán", ID_GIA, X, y, RW, giaHien, LoaiNhapHop::Chuoi, true);
            y += 74;
            wstring thuocTinhPhu, dacDiem;
            if (const MonAn* ma = dynamic_cast<const MonAn*>(monSua)) {
                thuocTinhPhu = rong(ma->getMonKem());
                dacDiem = ma->laMonChay() ? L"Món chay" : L"Món mặn";
            } else {
                const NuocUong& nu = dynamic_cast<const NuocUong&>(*monSua);
                thuocTinhPhu = rong(nu.getToppingKem());
                dacDiem = nu.getCoCon() ? L"Có cồn" : L"Không cồn";
            }
            d.nhap(laNuocBanDau ? L"Topping đi kèm" : L"Món ăn kèm", ID_PHU, X, y, NUA, thuocTinhPhu,
                   LoaiNhapHop::Chuoi, true);
            d.nhap(L"Đặc điểm", ID_CHECK, X + NUA + 16, y, RW - NUA - 16, dacDiem, LoaiNhapHop::Chuoi, true);
            y += 82;
            d.nut(L"Đóng", ID_DONG, X + RW - 120, y, 120, KieuNutHop::Chinh);
        };
        dlg.onLenh = [&](HopThoai& d, int id, int suKien) {
            if (suKien == BN_CLICKED && id == ID_DONG) d.dong();
        };
        dlg.chayModal(chu, W, 644);
        return kq;
    }

    // Che do Quan ly: Them / Sua / Xoa kem khung anh xem truoc truc tiep
    RECT rAnh = {X, 404, X + 132, 498};
    dlg.onVeThem = [&](HDC dc) {
        if (anhMoiBmp) {
            veBitmapBoGoc(dc, anhMoiBmp.get(), rAnh, 10);
            veVienBoGoc(dc, rAnh, 10, Mau::CHINH, 1.5f);
        } else if (!themMoi) {
            anh.veAnhMon(dc, monSua->getMa(), monSua->getLoai(), monSua->getTen(), monSua->getHinhAnh(), rAnh, 10);
            veVienBoGoc(dc, rAnh, 10, Mau::VIEN, 1.0f);
        } else {
            veHinhBoGoc(dc, rAnh, 10, Mau::O_CHI_DOC, Mau::VIEN_O, 1.0f);
            veIcon(dc, Icon::THUC_DON, {rAnh.left, rAnh.top + 14, rAnh.right, rAnh.top + 54}, font.iconLon, Mau::CHU_MO);
            veChu(dc, L"Ảnh mặc định", {rAnh.left + 6, rAnh.top + 58, rAnh.right - 6, rAnh.bottom - 10},
                  font.nho, Mau::CHU_MO, DT_CENTER);
        }
    };

    dlg.onTao = [&](HopThoai& d) {
        int y = 104;
        wstring maBanDau = themMoi ? rong(dichVu.maMonMoi(laNuocBanDau ? "Nuoc uong" : "Mon an"))
                                   : rong(monSua->getMa());
        d.nhap(L"Mã món (tự động)", ID_MA, X, y, NUA, maBanDau, LoaiNhapHop::Chuoi, true);
        HWND cbLoai = d.chon(L"Loại món", ID_LOAI, X + NUA + 16, y, RW - NUA - 16,
                             {L"Món ăn", L"Nước uống"}, laNuocBanDau ? 1 : 0);
        if (!themMoi) EnableWindow(cbLoai, FALSE);
        y += 74;
        d.nhap(L"Tên món", ID_TEN, X, y, RW, themMoi ? L"" : rong(monSua->getTen()));
        if (themMoi) d.datGoiY(ID_TEN, L"Ví dụ: Phở bò tái, Trà đào...");
        y += 74;
        d.nhap(L"Giá bán (đ)", ID_GIA, X, y, NUA, themMoi ? L"" : so(monSua->getGia()), LoaiNhapHop::SoThuc);
        if (themMoi) d.datGoiY(ID_GIA, L"Ví dụ: 35000");
        d.nhap(L"Tồn kho hiện tại", ID_TON, X + NUA + 16, y, RW - NUA - 16,
               themMoi ? L"" : so(monSua->getTonKho()), LoaiNhapHop::SoNguyen, false, 6);
        if (themMoi) d.datGoiY(ID_TON, L"Ví dụ: 20");
        y += 74;
        wstring giaTriPhu = L"";
        bool giaTriCheck = false;
        if (!themMoi) {
            if (const MonAn* ma = dynamic_cast<const MonAn*>(monSua)) {
                giaTriPhu = rong(ma->getMonKem());
                giaTriCheck = ma->laMonChay();
            } else {
                const NuocUong& nu = dynamic_cast<const NuocUong&>(*monSua);
                giaTriPhu = rong(nu.getToppingKem());
                giaTriCheck = nu.getCoCon();
            }
        }
        d.nhanDam(laNuocBanDau ? L"Topping kèm" : L"Món ăn kèm", X, y, NUA, ID_NHAN_PHU);
        d.nhap(L"", ID_PHU, X, y, NUA, giaTriPhu);
        d.datGoiY(ID_PHU, L"Để trống nếu không có");
        d.danhDau(laNuocBanDau ? L"Có cồn" : L"Món chay", ID_CHECK, X + NUA + 16, y + 30, RW - NUA - 16, giaTriCheck);

        // Khung hinh anh xem truoc ben trai (rAnh: y = 404..498) + thong tin & nut chon ben phai
        int xPhai = X + 148, wPhai = RW - 148;
        d.nhanDam(L"Hình ảnh minh họa", xPhai, 404, wPhai);
        d.nhan(moTaAnh(), xPhai, 426, wPhai, false, ID_TEN_ANH, 20);
        d.nut(anhChon.empty() ? L"Chọn hình ảnh..." : L"Đổi hình ảnh khác...", ID_CHON_ANH,
              xPhai, 456, wPhai, KieuNutHop::Phu, Icon::THEM);

        int yNut = 520;
        if (!themMoi) d.nut(L"Xóa món", ID_XOA, X, yNut, 124, KieuNutHop::NguyHiem, Icon::XOA);
        d.nut(L"Đóng", ID_DONG, X + RW - 104 - 12 - 156, yNut, 104, KieuNutHop::Phu);
        d.nut(themMoi ? L"Thêm món" : L"Lưu thông tin", ID_LUU, X + RW - 156, yNut, 156, KieuNutHop::Chinh, Icon::LUU);
    };

    dlg.onLenh = [&](HopThoai& d, int id, int suKien) {
        if (id == ID_LOAI && suKien == CBN_SELCHANGE && themMoi) {
            bool laNuoc = (d.luaChon(ID_LOAI) == 1);
            d.gan(ID_MA, rong(dichVu.maMonMoi(laNuoc ? "Nuoc uong" : "Mon an")));
            d.gan(ID_NHAN_PHU, laNuoc ? L"Topping kèm" : L"Món ăn kèm");
            d.gan(ID_PHU, L"");
            d.gan(ID_CHECK, laNuoc ? L"Có cồn" : L"Món chay");
            d.datDanhDau(ID_CHECK, false);
            InvalidateRect(d.h, nullptr, FALSE);
            return;
        }
        if (suKien != BN_CLICKED) return;
        if (id == ID_DONG) { d.dong(); return; }
        if (id == ID_CHON_ANH) {
            wchar_t duongDan[MAX_PATH] = {};
            OPENFILENAMEW hop = {};
            hop.lStructSize = sizeof(hop);
            hop.hwndOwner = d.h;
            hop.lpstrFilter = L"Tệp hình ảnh (*.png;*.jpg;*.jpeg;*.bmp)\0*.png;*.jpg;*.jpeg;*.bmp\0Tất cả tệp (*.*)\0*.*\0";
            hop.lpstrFile = duongDan;
            hop.nMaxFile = MAX_PATH;
            hop.lpstrTitle = L"Chọn hình ảnh cho món ăn / thức uống";
            hop.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
            if (!GetOpenFileNameW(&hop)) return;
            unique_ptr<Gdiplus::Bitmap> moi = taiAnhXemTruoc(duongDan);
            if (!moi) {
                throw runtime_error("Tệp hình ảnh không hợp lệ hoặc không thể đọc được.");
            }
            anhMoiBmp = move(moi);
            anhChon = hep(duongDan);
            d.gan(ID_TEN_ANH, moTaAnh());
            d.gan(ID_CHON_ANH, L"Đổi hình ảnh khác...");
            InvalidateRect(d.h, &rAnh, FALSE);
            return;
        }
        if (id == ID_LUU) {
            DuLieuMon m;
            m.ma = themMoi ? "" : monSua->getMa();
            m.ten = d.duLieu(ID_TEN);
            m.gia = d.soNhap(ID_GIA, "Giá bán");
            m.tonKho = static_cast<int>(d.soNhap(ID_TON, "Tồn kho", true));
            if (d.luaChon(ID_LOAI) == 0) {
                m.loai = "Mon an";
                m.monKem = d.duLieu(ID_PHU);
                m.monChay = d.daDanhDau(ID_CHECK);
            } else {
                m.loai = "Nuoc uong";
                m.toppingKem = d.duLieu(ID_PHU);
                m.coCon = d.daDanhDau(ID_CHECK);
            }
            m.hinhAnh = anhChon;
            string ma = dichVu.luuMon(m, themMoi);
            kq.daThayDoi = true;
            kq.daDoiAnh = true;
            kq.thongBao = themMoi ? (L"Đã thêm món mới " + rong(ma) + L".")
                                  : (L"Đã cập nhật thông tin món " + rong(ma) + L".");
            d.dong();
        } else if (id == ID_XOA && !themMoi) {
            if (!d.xacNhan(L"Xóa món " + rong(monSua->getMa() + " - " + monSua->getTen()) +
                           L"? Thao tác này không thể hoàn tác.")) return;
            dichVu.xoaMon(monSua->getMa());
            kq.daThayDoi = true;
            kq.thongBao = L"Đã xóa món " + rong(monSua->getMa()) + L".";
            d.dong();
        }
    };

    dlg.chayModal(chu, W, 596);
    return kq;
}

// ==================== 7. Hop thoai Nhap kho ====================

KetQuaHopThoai moHopThoaiNhapKho(HWND chu, DichVuNhaHang& dichVu, const BoFont& font, const Mon& mon) {
    KetQuaHopThoai kq;
    HopThoai dlg;
    dlg.font = &font;
    dlg.iconDau = Icon::THUC_DON;
    dlg.tieuDeCuaSo = L"Nhập kho • " + rong(mon.getMa());
    dlg.tieuDeThe = L"Nhập thêm tồn kho";
    dlg.phuDeThe = L"Bổ sung số lượng tồn kho cho món đang chọn.";
    dlg.idNutMacDinh = ID_LUU;
    dlg.idTieuDiemBanDau = ID_NHAPKHO_SL;

    int dangGiu = dichVu.soLuongDangGiu(mon.getMa());
    int khaDung = dichVu.tonKhoKhaDung(mon.getMa());

    const int W = 480, X = 42, RW = W - 84, NUA = (RW - 16) / 2;
    dlg.onTao = [&](HopThoai& d) {
        int y = 104;
        d.nhap(L"Món nhập kho", ID_MA, X, y, RW, rong(mon.getMa() + " - " + mon.getTen()), LoaiNhapHop::Chuoi, true);
        y += 74;
        d.nhap(L"Tồn kho vật lý", ID_TON, X, y, NUA, so(mon.getTonKho()), LoaiNhapHop::Chuoi, true);
        d.nhap(L"Khả dụng (đang giữ " + to_wstring(dangGiu) + L")", ID_TON_KHADUNG, X + NUA + 16, y, RW - NUA - 16,
               so(khaDung), LoaiNhapHop::Chuoi, true);
        y += 74;
        d.nhap(L"Số lượng nhập thêm", ID_NHAPKHO_SL, X, y, RW, L"10", LoaiNhapHop::SoNguyen, false, 6);
        y += 88;
        d.nut(L"Đóng", ID_DONG, X + RW - 104 - 12 - 166, y, 104, KieuNutHop::Phu);
        d.nut(L"Xác nhận nhập", ID_LUU, X + RW - 166, y, 166, KieuNutHop::Chinh, Icon::THEM);
    };

    dlg.onLenh = [&](HopThoai& d, int id, int suKien) {
        if (suKien != BN_CLICKED) return;
        if (id == ID_DONG) { d.dong(); return; }
        if (id == ID_LUU) {
            int sl = static_cast<int>(d.soNhap(ID_NHAPKHO_SL, "Số lượng nhập", true));
            dichVu.nhapKho(mon.getMa(), sl);
            kq.daThayDoi = true;
            kq.thongBao = L"Đã nhập thêm " + to_wstring(sl) + L" cho món " + rong(mon.getMa()) + L".";
            d.dong();
        }
    };

    dlg.chayModal(chu, W, 420);
    return kq;
}

// ==================== 8. Hop thoai Them ban an ====================

KetQuaHopThoai moHopThoaiThemBan(HWND chu, DichVuNhaHang& dichVu, const BoFont& font) {
    KetQuaHopThoai kq;
    HopThoai dlg;
    dlg.font = &font;
    dlg.iconDau = Icon::NHA_HANG;
    dlg.tieuDeCuaSo = L"Thêm bàn mới";
    dlg.tieuDeThe = L"Thêm bàn ăn mới";
    dlg.phuDeThe = L"Mã bàn tự động cấp và sắp xếp theo số ghế tăng dần.";
    dlg.idNutMacDinh = ID_LUU;
    dlg.idTieuDiemBanDau = ID_SOGHE;

    // Du kien ma ban va ten ban tiep theo (khop logic DichVuNhaHang::themBan)
    const vector<Ban>& dsBan = dichVu.danhSachBan();
    int stt = 1;
    string soHaiChuSo, maDuKien;
    while (true) {
        soHaiChuSo = (stt < 10 ? "0" : "") + to_string(stt);
        maDuKien = "B" + soHaiChuSo;
        bool trung = false;
        for (size_t i = 0; i < dsBan.size(); i++) {
            if (dsBan[i].maBan == maDuKien) { trung = true; break; }
        }
        if (!trung) break;
        stt++;
    }
    wstring tenDuKien = L"Bàn " + rong(soHaiChuSo);

    const int W = 460, X = 42, RW = W - 84, NUA = (RW - 16) / 2;
    dlg.onTao = [&](HopThoai& d) {
        int y = 104;
        d.nhap(L"Mã bàn (tự động)", ID_MA, X, y, NUA, rong(maDuKien), LoaiNhapHop::Chuoi, true);
        d.nhap(L"Tên bàn (tự động)", ID_TEN, X + NUA + 16, y, RW - NUA - 16, tenDuKien, LoaiNhapHop::Chuoi, true);
        y += 74;
        d.nhap(L"Số ghế (1–30)", ID_SOGHE, X, y, RW, L"4", LoaiNhapHop::SoNguyen, false, 2);
        d.datGoiY(ID_SOGHE, L"Nhập số ghế từ 1 đến 30");
        y += 88;
        d.nut(L"Đóng", ID_DONG, X + RW - 104 - 12 - 144, y, 104, KieuNutHop::Phu);
        d.nut(L"Thêm bàn", ID_LUU, X + RW - 144, y, 144, KieuNutHop::Chinh, Icon::THEM);
    };

    dlg.onLenh = [&](HopThoai& d, int id, int suKien) {
        if (suKien != BN_CLICKED) return;
        if (id == ID_DONG) { d.dong(); return; }
        if (id == ID_LUU) {
            int soGhe = static_cast<int>(d.soNhap(ID_SOGHE, "Số ghế", true));
            string maMoi = dichVu.themBan(soGhe);
            kq.daThayDoi = true;
            kq.thongBao = L"Đã thêm bàn mới " + rong(maMoi) + L" (" + to_wstring(soGhe) +
                          L" ghế) và sắp xếp theo số ghế tăng dần.";
            d.dong();
        }
    };

    dlg.chayModal(chu, W, 346);
    return kq;
}
