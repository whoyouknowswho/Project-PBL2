#include "ChuDe.h"
#include <objidl.h>
#include <gdiplus.h>
#include <algorithm>

using namespace std;

namespace {
HFONT taoFont(int co, int doDam, const wchar_t* ten = L"Segoe UI") {
    return CreateFontW(-co, 0, 0, 0, doDam, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                       CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, ten);
}

Gdiplus::Color mauGdi(COLORREF c, BYTE alpha = 255) {
    return Gdiplus::Color(alpha, GetRValue(c), GetGValue(c), GetBValue(c));
}

Gdiplus::RectF khungF(RECT r, float le = 0) {
    return Gdiplus::RectF(r.left + le, r.top + le, (r.right - r.left) - 2 * le, (r.bottom - r.top) - 2 * le);
}

void duongBoGoc(Gdiplus::GraphicsPath& duong, Gdiplus::RectF r, float banKinh) {
    float d = min(banKinh * 2, min(r.Width, r.Height));
    if (d <= 0.5f) { duong.AddRectangle(r); return; }
    duong.AddArc(r.X, r.Y, d, d, 180, 90);
    duong.AddArc(r.X + r.Width - d, r.Y, d, d, 270, 90);
    duong.AddArc(r.X + r.Width - d, r.Y + r.Height - d, d, d, 0, 90);
    duong.AddArc(r.X, r.Y + r.Height - d, d, d, 90, 90);
    duong.CloseFigure();
}

void chuanBi(Gdiplus::Graphics& g) {
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
}

int CALLBACK timFont(const LOGFONTW*, const TEXTMETRICW*, DWORD, LPARAM p) {
    *reinterpret_cast<bool*>(p) = true;
    return 0;
}
}

BoDem::BoDem(HDC d, RECT r) : dich(d), vung(r) {
    dc = CreateCompatibleDC(d);
    anh = CreateCompatibleBitmap(d, max(1, static_cast<int>(r.right - r.left)), max(1, static_cast<int>(r.bottom - r.top)));
    cu = SelectObject(dc, anh);
    SetViewportOrgEx(dc, -r.left, -r.top, nullptr);
}

BoDem::~BoDem() {
    SetViewportOrgEx(dc, 0, 0, nullptr);
    BitBlt(dich, vung.left, vung.top, vung.right - vung.left, vung.bottom - vung.top, dc, 0, 0, SRCCOPY);
    SelectObject(dc, cu);
    DeleteObject(anh);
    DeleteDC(dc);
}

BoFont taoBoFont() {
    return {taoFont(14, FW_NORMAL), taoFont(14, FW_SEMIBOLD), taoFont(15, FW_NORMAL),
            taoFont(15, FW_SEMIBOLD), taoFont(17, FW_SEMIBOLD), taoFont(26, FW_SEMIBOLD, L"Georgia"),
            taoFont(24, FW_SEMIBOLD), taoFont(16, FW_NORMAL, L"Segoe MDL2 Assets"),
            taoFont(20, FW_NORMAL, L"Segoe MDL2 Assets")};
}

void xoaBoFont(BoFont& f) {
    for (HFONT* h : {&f.nho, &f.nhoDam, &f.thuong, &f.nut, &f.dam, &f.tieuDe, &f.so, &f.icon, &f.iconLon}) {
        if (*h) DeleteObject(*h);
        *h = nullptr;
    }
}

bool coFontIcon() {
    static int daKiem = -1;
    if (daKiem < 0) {
        bool co = false;
        LOGFONTW lf = {};
        lf.lfCharSet = DEFAULT_CHARSET;
        lstrcpyW(lf.lfFaceName, L"Segoe MDL2 Assets");
        HDC dc = GetDC(nullptr);
        EnumFontFamiliesExW(dc, &lf, timFont, reinterpret_cast<LPARAM>(&co), 0);
        ReleaseDC(nullptr, dc);
        daKiem = co ? 1 : 0;
    }
    return daKiem == 1;
}

SIZE doChu(HDC dc, const wstring& chu, HFONT font) {
    HGDIOBJ cu = SelectObject(dc, font);
    SIZE kq = {0, 0};
    GetTextExtentPoint32W(dc, chu.c_str(), static_cast<int>(chu.size()), &kq);
    SelectObject(dc, cu);
    return kq;
}

HFONT fontVua(HDC dc, const wstring& chu, int rong, HFONT lon, HFONT nho) {
    return doChu(dc, chu, lon).cx <= rong ? lon : nho;
}

void veChu(HDC dc, const wstring& chu, RECT vung, HFONT font, COLORREF mau, UINT can) {
    if (chu.empty()) return;
    HGDIOBJ cu = SelectObject(dc, font);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, mau);
    UINT kieu = can | DT_NOPREFIX | ((can & DT_WORDBREAK) ? 0u : (DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS));
    DrawTextW(dc, chu.c_str(), -1, &vung, kieu);
    SelectObject(dc, cu);
}

void veIcon(HDC dc, wchar_t kyTu, RECT vung, HFONT font, COLORREF mau) {
    if (kyTu && coFontIcon()) veChu(dc, wstring(1, kyTu), vung, font, mau, DT_CENTER);
}

void phuMo(HDC dc, RECT r, int banKinh, COLORREF mau, BYTE alpha) {
    if (r.right <= r.left || r.bottom <= r.top) return;
    Gdiplus::Graphics g(dc);
    chuanBi(g);
    Gdiplus::GraphicsPath duong;
    duongBoGoc(duong, khungF(r), static_cast<float>(banKinh));
    Gdiplus::SolidBrush co(mauGdi(mau, alpha));
    g.FillPath(&co, &duong);
}

void veVienBoGoc(HDC dc, RECT r, int banKinh, COLORREF mau, float doDay, BYTE alpha) {
    if (r.right <= r.left || r.bottom <= r.top) return;
    Gdiplus::Graphics g(dc);
    chuanBi(g);
    Gdiplus::GraphicsPath duong;
    duongBoGoc(duong, khungF(r, doDay / 2), max(0.0f, banKinh - doDay / 2));
    Gdiplus::Pen but(mauGdi(mau, alpha), doDay);
    g.DrawPath(&but, &duong);
}

void veHinhBoGoc(HDC dc, RECT r, int banKinh, COLORREF nen, COLORREF vien, float doDay) {
    phuMo(dc, r, banKinh, nen, 255);
    if (vien != CLR_INVALID) veVienBoGoc(dc, r, banKinh, vien, doDay, 255);
}

void veThe(HDC dc, RECT r, int banKinh) {
    if (r.right <= r.left || r.bottom <= r.top) return;
    phuMo(dc, {r.left, r.top + 1, r.right, r.bottom + 1}, banKinh + 1, RGB(20, 20, 19), 6);
    veHinhBoGoc(dc, r, banKinh, Mau::THE, Mau::VIEN, 1.0f);
}

int doRongHuyHieu(HDC dc, const wstring& chu, HFONT font) { return doChu(dc, chu, font).cx + 22; }

void veHuyHieu(HDC dc, const wstring& chu, RECT r, COLORREF nen, COLORREF mauChu, HFONT font) {
    veHinhBoGoc(dc, r, (r.bottom - r.top) / 2, nen);
    veChu(dc, chu, r, font, mauChu, DT_CENTER);
}

void veChuyenSac(HDC dc, RECT r, COLORREF dau, COLORREF cuoi, bool ngang) {
    if (r.right <= r.left || r.bottom <= r.top) return;
    Gdiplus::Graphics g(dc);
    Gdiplus::RectF vung = khungF(r), khung = khungF(r, -1);
    Gdiplus::LinearGradientBrush co(khung, mauGdi(dau), mauGdi(cuoi),
                                    ngang ? Gdiplus::LinearGradientModeHorizontal : Gdiplus::LinearGradientModeVertical);
    g.FillRectangle(&co, vung);
}

void veVongTron(HDC dc, int cx, int cy, int banKinh, COLORREF mau, BYTE alpha) {
    Gdiplus::Graphics g(dc);
    chuanBi(g);
    Gdiplus::SolidBrush co(mauGdi(mau, alpha));
    g.FillEllipse(&co, static_cast<float>(cx - banKinh), static_cast<float>(cy - banKinh),
                  static_cast<float>(2 * banKinh), static_cast<float>(2 * banKinh));
}

void veDuong(HDC dc, int x1, int y1, int x2, int y2, COLORREF mau, float doDay) {
    Gdiplus::Graphics g(dc);
    chuanBi(g);
    Gdiplus::Pen but(mauGdi(mau), doDay);
    g.DrawLine(&but, static_cast<float>(x1), static_cast<float>(y1) + 0.5f,
               static_cast<float>(x2), static_cast<float>(y2) + 0.5f);
}

void toNen(HDC dc, RECT r, COLORREF mau) {
    HBRUSH co = CreateSolidBrush(mau);
    FillRect(dc, &r, co);
    DeleteObject(co);
}
