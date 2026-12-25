#include "CuaSo.h"
#include <objidl.h>
#include <gdiplus.h>
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>

using namespace std;

namespace {
const int CAO_CHAO = 96, CAO_SO_LIEU = 112;

int yNoiDung(bool khach) { return BoCuc::Y0 + (khach ? CAO_CHAO + 16 : 0) + CAO_SO_LIEU + 16 + 44 + 20; }

struct TrucBieuDo {
    double tran = 1, donVi = 1;
    wstring tenDonVi;
};

TrucBieuDo tinhTrucBieuDo(double lonNhat) {
    TrucBieuDo k;
    if (lonNhat <= 0) lonNhat = 1000000;
    double bac = pow(10.0, floor(log10(lonNhat / 4.0)));
    k.tran = ceil(lonNhat / 4.0 / bac) * bac * 4.0;
    if (k.tran >= 1000000000.0) { k.donVi = 1000000000.0; k.tenDonVi = L"tỷ đồng"; }
    else if (k.tran >= 1000000.0) { k.donVi = 1000000.0; k.tenDonVi = L"triệu đồng"; }
    else if (k.tran >= 1000.0) { k.donVi = 1000.0; k.tenDonVi = L"nghìn đồng"; }
    else { k.donVi = 1.0; k.tenDonVi = L"đồng"; }
    return k;
}

wstring nhanTruc(double giaTri) {
    wostringstream s;
    double lamTron = round(giaTri);
    if (fabs(giaTri - lamTron) < 0.0001) s << fixed << setprecision(0) << lamTron;
    else s << fixed << setprecision(1) << giaTri;
    return s.str();
}

Gdiplus::Color mauGdi(COLORREF c, BYTE alpha = 255) {
    return Gdiplus::Color(alpha, GetRValue(c), GetGValue(c), GetBValue(c));
}

void veCotBoGocTren(HDC dc, RECT r, int banKinh, COLORREF mau) {
    if (r.right <= r.left || r.bottom <= r.top) return;
    float x = static_cast<float>(r.left), y = static_cast<float>(r.top);
    float w = static_cast<float>(r.right - r.left), h = static_cast<float>(r.bottom - r.top);
    float bk = min(static_cast<float>(banKinh), min(w / 2.0f, h));
    Gdiplus::Graphics g(dc);
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
    Gdiplus::GraphicsPath duong;
    if (bk > 0.5f) {
        float d = bk * 2.0f;
        duong.AddArc(x, y, d, d, 180.0f, 90.0f);
        duong.AddArc(x + w - d, y, d, d, 270.0f, 90.0f);
        duong.AddLine(x + w, y + bk, x + w, y + h);
        duong.AddLine(x + w, y + h, x, y + h);
        duong.CloseFigure();
    } else {
        duong.AddRectangle(Gdiplus::RectF(x, y, w, h));
    }
    Gdiplus::SolidBrush co(mauGdi(mau));
    g.FillPath(&co, &duong);
}
}

void CuaSoNhaHang::trangChu() {
    bool khach = dichVu.laKhachHang();
    int x = BoCuc::X0, phai = phaiNoiDung(), day = dayNoiDung();
    int yNut = BoCuc::Y0 + (khach ? CAO_CHAO + 16 : 0) + CAO_SO_LIEU + 16;
    int y = yNoiDung(khach);
    cotBieuDoRe = -1;
    vungBieuDo = {};
    for (int i = 0; i < 12; i++) khungCotBieuDo[i] = {};

    if (khach) { trangChuKhachHang(); return; }
    if (dichVu.laQuanLy()) {
        nut(L"Quản lý thực đơn", THUC_DON, x, yNut, 210, KieuNut::Chinh, Icon::THUC_DON, 44);
        nut(L"Xem báo cáo", BAO_CAO, x + 222, yNut, 180, KieuNut::Phu, Icon::BAO_CAO, 44);

        themThe({x, y, phai, day});
        themDauThe(x + 24, y + 18, phai - x - 210, Icon::BIEU_DO, L"Biểu đồ cột doanh thu theo tháng",
                   L"Rê chuột vào từng cột để xem doanh thu chi tiết của tháng");
        if (namDoanhThu < 1900 || namDoanhThu > 9999) namDoanhThu = stoi(homNay().substr(6, 4));
        doanhThuNam = dichVu.doanhThuTheoNam(namDoanhThu);
        vector<wstring> dsNam;
        int chonNam = 0;
        for (size_t i = 0; i < doanhThuNam.cacNam.size(); i++) {
            dsNam.push_back(to_wstring(doanhThuNam.cacNam[i]));
            if (doanhThuNam.cacNam[i] == namDoanhThu) chonNam = static_cast<int>(i);
        }
        chon(L"Năm doanh thu", LOC_NAM_DOANHTHU, phai - 156, y + 10, 132, dsNam);
        chonMuc(LOC_NAM_DOANHTHU, chonNam);
        vungBieuDo = {x + 16, y + 80, phai - 16, day - 12};
        thanhCong(L"Biểu đồ cột doanh thu 12 tháng · Chọn năm để xem lại · Rê chuột lên cột để xem số tiền.");
        return;
    }

    nut(L"Tạo đơn bán hàng", BAN_HANG, x, yNut, 210, KieuNut::Chinh, Icon::THEM, 44);
    themThe({x, y, phai, day});
    themDauThe(x + 24, y + 18, phai - x - 48, Icon::CANH_BAO, L"Tồn kho thấp", L"Cần kiểm tra và nhập thêm");
    bang(BANG_CHINH, x + 12, y + 72, phai - x - 24, day - y - 84,
         {{L"Mã món", 110}, {L"Tên món", 300}, {L"Loại", 180}, {L"Còn lại", 110}, {L"Tình trạng", 190}}, 4);
    canCot(BANG_CHINH, 3, LVCFMT_RIGHT);
    for (size_t i = 0; i < dichVu.thucDon().size(); i++) {
        const Mon& mon = *dichVu.thucDon()[i];
        if (mon.getTonKho() <= 5)
            dongBang(BANG_CHINH, {rong(mon.getMa()), rong(mon.getTen()), mon.getLoai() == "Mon an" ? L"Món ăn" : L"Nước uống",
                                  so(mon.getTonKho()), mon.getTonKho() == 0 ? L"Hết hàng" : L"Sắp hết"},
                     static_cast<int>(i));
    }
}

void CuaSoNhaHang::napBieuDoDoanhThu() {
    if (!dichVu.laQuanLy() || !o(LOC_NAM_DOANHTHU)) return;
    int namMoi = namDoanhThu;
    try { namMoi = stoi(duLieu(LOC_NAM_DOANHTHU)); } catch (...) {}
    namDoanhThu = namMoi;
    doanhThuNam = dichVu.doanhThuTheoNam(namDoanhThu);
    cotBieuDoRe = -1;
    InvalidateRect(cuaSo, &vungBieuDo, FALSE);
}

void CuaSoNhaHang::capNhatReBieuDo(POINT pt) {
    int moi = -1;
    if (PtInRect(&vungBieuDo, pt)) {
        for (int i = 0; i < 12; i++) {
            if (PtInRect(&khungCotBieuDo[i], pt)) { moi = i; break; }
        }
    }
    if (moi != cotBieuDoRe) {
        cotBieuDoRe = moi;
        InvalidateRect(cuaSo, &vungBieuDo, FALSE);
    }
}

void CuaSoNhaHang::veBieuDoDoanhThu(HDC dc) {
    if (vungBieuDo.right <= vungBieuDo.left + 120 || vungBieuDo.bottom <= vungBieuDo.top + 100) return;

    double lonNhat = 0;
    for (double v : doanhThuNam.cacThang) lonNhat = max(lonNhat, v);
    TrucBieuDo truc = tinhTrucBieuDo(lonNhat);

    // Dong tom tat tong doanh thu, so hoa don va don vi truc tung
    wstring tomTat = L"Năm " + to_wstring(namDoanhThu) + L"  ·  Tổng doanh thu: " + tien(doanhThuNam.tongTien) +
                     L"  ·  " + to_wstring(doanhThuNam.soHoaDon) + L" hóa đơn  ·  Đơn vị: " + truc.tenDonVi;
    veChu(dc, tomTat, {vungBieuDo.left + 8, vungBieuDo.top + 2, vungBieuDo.right - 8, vungBieuDo.top + 24},
          font.nhoDam, Mau::CHINH);

    int xTrai = vungBieuDo.left + 64;
    int xPhai = vungBieuDo.right - 16;
    int yTren = vungBieuDo.top + 42;
    int yDay = vungBieuDo.bottom - 34;
    int cao = max(40, yDay - yTren);
    int rong = max(120, xPhai - xTrai);

    // Luoi ngang va moc gia tri truc tung (4 khoang)
    for (int i = 0; i <= 4; i++) {
        int y = yDay - cao * i / 4;
        veDuong(dc, xTrai, y, xPhai, y, i == 0 ? Mau::VIEN_O : Mau::VIEN, 1.0f);
        double moc = truc.tran * i / 4.0 / truc.donVi;
        veChu(dc, nhanTruc(moc), {vungBieuDo.left, y - 10, xTrai - 10, y + 10}, font.nho, Mau::CHU_MO, DT_RIGHT);
    }

    // 12 cot thang T1..T12
    int rongO = rong / 12;
    int rongCot = min(44, max(16, rongO * 56 / 100));

    for (int i = 0; i < 12; i++) {
        int oTrai = xTrai + rong * i / 12;
        int oPhai = xTrai + rong * (i + 1) / 12;
        int giua = (oTrai + oPhai) / 2;
        khungCotBieuDo[i] = {oTrai, yTren - 8, oPhai, yDay + 28};

        bool dangRe = (i == cotBieuDoRe);
        if (dangRe) {
            phuMo(dc, {oTrai + 3, yTren - 4, oPhai - 3, yDay}, 8, Mau::CHINH_NHAT, 255);
        }

        double gt = doanhThuNam.cacThang[i];
        int xCotTrai = giua - rongCot / 2;
        int xCotPhai = xCotTrai + rongCot;
        if (gt > 0) {
            int caoCot = max(4, static_cast<int>(round((gt / truc.tran) * cao)));
            int yDinh = max(yTren, yDay - caoCot);
            veCotBoGocTren(dc, {xCotTrai, yDinh, xCotPhai, yDay}, 6, dangRe ? Mau::CHINH_RE : Mau::CHINH);
            if (!dangRe) {
                wstring nhanGia = nhanTruc(gt / truc.donVi);
                veChu(dc, nhanGia, {oTrai - 4, yDinh - 20, oPhai + 4, yDinh - 2}, font.nho, Mau::CHU_MO, DT_CENTER);
            }
        } else {
            veHinhBoGoc(dc, {xCotTrai, yDay - 3, xCotPhai, yDay}, 1, dangRe ? Mau::PHU_NHAN : Mau::VIEN);
        }

        wstring nhanThang = L"T" + to_wstring(i + 1);
        veChu(dc, nhanThang, {oTrai, yDay + 6, oPhai, yDay + 26},
              dangRe ? font.nhoDam : font.nho, dangRe ? Mau::CHINH : Mau::CHU_MO, DT_CENTER);
    }

    if (doanhThuNam.soHoaDon == 0) {
        veChu(dc, L"Chưa có hóa đơn thanh toán trong năm " + to_wstring(namDoanhThu),
              {xTrai, yTren + cao / 2 - 12, xPhai, yTren + cao / 2 + 12}, font.thuong, Mau::CHU_MO, DT_CENTER);
    }

    // Hop chu thich (tooltip) khi re chuot vao cot
    if (cotBieuDoRe >= 0 && cotBieuDoRe < 12) {
        int i = cotBieuDoRe;
        double gt = doanhThuNam.cacThang[i];
        wstring dong1 = L"Tháng " + to_wstring(i + 1) + L"/" + to_wstring(namDoanhThu);
        wstring dong2 = tien(gt);
        int wHop = max(124, max(static_cast<int>(doChu(dc, dong1, font.nho).cx),
                                static_cast<int>(doChu(dc, dong2, font.nhoDam).cx)) + 26);
        int hHop = 48;
        int giua = (khungCotBieuDo[i].left + khungCotBieuDo[i].right) / 2;
        int caoCot = gt > 0 ? max(4, static_cast<int>(round((gt / truc.tran) * cao))) : 4;
        int yDinh = max(yTren, yDay - caoCot);

        int xHop = max(static_cast<int>(vungBieuDo.left) + 8,
                       min(static_cast<int>(vungBieuDo.right) - 8 - wHop, giua - wHop / 2));
        int yHop = max(static_cast<int>(vungBieuDo.top) + 26, yDinh - hHop - 10);
        RECT hop = {xHop, yHop, xHop + wHop, yHop + hHop};
        veHinhBoGoc(dc, hop, 8, Mau::NEN_TOI);
        veChu(dc, dong1, {hop.left + 10, hop.top + 5, hop.right - 10, hop.top + 23}, font.nho, Mau::CHU_TREN_TOI_MO, DT_CENTER);
        veChu(dc, dong2, {hop.left + 10, hop.top + 23, hop.right - 10, hop.bottom - 5}, font.nhoDam, RGB(255, 255, 255), DT_CENTER);
    }
}

void CuaSoNhaHang::trangChuKhachHang() {
    const KhachHang& khach = dichVu.hoSoCuaToi();
    int x = BoCuc::X0, phai = phaiNoiDung(), day = dayNoiDung();
    int yNut = BoCuc::Y0 + CAO_CHAO + 16 + CAO_SO_LIEU + 16, y = yNoiDung(true);
    nut(L"Đặt món", DAT_MON, x, yNut, 180, KieuNut::Chinh, Icon::BAN_HANG, 44);
    nut(L"Thông tin của tôi", HO_SO_CUA_TOI, x + 192, yNut, 190, KieuNut::Phu, Icon::HO_SO, 44);
    nut(L"Hóa đơn của tôi", HOA_DON_CUA_TOI, x + 394, yNut, 190, KieuNut::Phu, Icon::HOA_DON, 44);
    themThe({x, y, phai, day});
    themDauThe(x + 24, y + 18, phai - x - 48, Icon::HOA_DON, L"Lịch sử mua hàng · " + rong(khach.getTen()),
               L"Hóa đơn mới nhất ở đầu.");
    bang(BANG_CHINH, x + 12, y + 72, phai - x - 24, day - y - 84, {{L"Mã hóa đơn", 260}, {L"Ngày lập", 150}, {L"Thanh toán", 180}});
    canCot(BANG_CHINH, 2, LVCFMT_RIGHT);
    hoaDonBaoCao = dichVu.hoaDonCuaToi();
    reverse(hoaDonBaoCao.begin(), hoaDonBaoCao.end());
    for (size_t i = 0; i < hoaDonBaoCao.size(); i++) {
        const HoaDon& h = hoaDonBaoCao[i];
        dongBang(BANG_CHINH, {rong(h.getMa()), rong(h.getNgayLap()), tien(h.tongTien())}, static_cast<int>(i));
    }
    if (hoaDonBaoCao.empty()) thanhCong(L"Bạn chưa có hóa đơn. Chọn Đặt món để gửi đơn cho nhà hàng.");
    else thanhCong(L"Chọn Hóa đơn của tôi để xem chi tiết các lần mua hàng.");
}

void CuaSoNhaHang::veThongKeTongQuan(HDC dc) {
    bool khach = dichVu.laKhachHang();
    int x = BoCuc::X0, phai = phaiNoiDung(), y = BoCuc::Y0;
    vector<wstring> ten, giaTri;
    vector<wchar_t> icon;
    if (khach) {
        const KhachHang& k = dichVu.hoSoCuaToi();
        RECT chao = {x, y, phai, y + CAO_CHAO};
        int luu = SaveDC(dc);
        veHinhBoGoc(dc, chao, 16, Mau::NEN_TOI);
        HRGN vung = CreateRoundRectRgn(chao.left, chao.top, chao.right + 1, chao.bottom + 1, 32, 32);
        SelectClipRgn(dc, vung);
        veChuyenSac(dc, chao, Mau::NEN_TOI, Mau::NEN_TOI_CUOI, true);
        veVongTron(dc, chao.right - 60, chao.top + 10, 90, Mau::CHINH, 60);
        veVongTron(dc, chao.right - 190, chao.bottom + 10, 50, RGB(255,255,255), 18);
        RestoreDC(dc, luu);
        DeleteObject(vung);
        veChu(dc, L"Xin chào, " + rong(k.getTen()) + L"!", {x + 28, y + 18, phai - 220, y + 52}, font.tieuDe, Mau::CHU_TREN_TOI);
        veChu(dc, L"Cùng khám phá thực đơn hôm nay và tích điểm để nhận thêm ưu đãi thành viên.",
              {x + 28, y + 56, phai - 220, y + 80}, font.thuong, Mau::CHU_TREN_TOI_MO);
        y += CAO_CHAO + 16;
        ten = {L"ĐIỂM TÍCH LŨY", L"HẠNG THÀNH VIÊN", L"ƯU ĐÃI HIỆN TẠI", L"HÓA ĐƠN CỦA BẠN"};
        giaTri = {so(k.getDiemTichLuy()), tenHangVip(k.getHangVip()), so(k.getPhanTramGiam()) + L"%",
                  to_wstring(dichVu.hoaDonCuaToi().size())};
        icon = {Icon::NGOI_SAO, Icon::HO_SO, Icon::TIEN, Icon::HOA_DON};
    } else {
        ten = {L"KHÁCH HÀNG", L"MÓN TRONG THỰC ĐƠN", L"CẦN NHẬP THÊM", L"TRONG GIỎ HÀNG"};
        int thap = 0;
        for (const unique_ptr<Mon>& mon : dichVu.thucDon()) if (mon->getTonKho() <= 5) thap++;
        giaTri = {to_wstring(dichVu.khachHang().size()), to_wstring(dichVu.thucDon().size()), to_wstring(thap),
                  to_wstring(gioHang.size())};
        icon = {Icon::KHACH, Icon::THUC_DON, Icon::CANH_BAO, Icon::BAN_HANG};
        if (dichVu.laQuanLy()) {
            ten[3] = L"DOANH THU HÔM NAY";
            giaTri[3] = tien(dichVu.baoCao(homNay()).doanhThu);
            icon[3] = Icon::TIEN;
        }
    }
    int w = (phai - x - 3 * 16) / 4;
    for (int i = 0; i < 4; i++) {
        int trai = x + i * (w + 16), phaiThe = i == 3 ? phai : trai + w;
        RECT the = {trai, y, phaiThe, y + CAO_SO_LIEU};
        veThe(dc, the);
        bool canhBao = !khach && i == 2;
        veVongTron(dc, trai + 40, y + 40, 20, canhBao ? Mau::CANH_BAO_NEN : Mau::PHU_NEN);
        veIcon(dc, icon[i], {trai + 20, y + 20, trai + 60, y + 60}, font.icon, canhBao ? Mau::CANH_BAO : Mau::CHINH);
        // Nhan dai thi xuong dong, can giua theo bieu tuong.
        RECT nhanR = {trai + 72, 0, phaiThe - 14, 0};
        HGDIOBJ fontCu = SelectObject(dc, font.nhoDam);
        DrawTextW(dc, ten[i].c_str(), -1, &nhanR, DT_WORDBREAK | DT_CALCRECT | DT_NOPREFIX);
        SelectObject(dc, fontCu);
        int caoNhan = min(40, static_cast<int>(nhanR.bottom));
        veChu(dc, ten[i], {trai + 72, y + 40 - caoNhan / 2, phaiThe - 14, y + 40 + caoNhan / 2 + 2}, font.nhoDam,
              Mau::CHU_MO, DT_LEFT | DT_WORDBREAK);
        veChu(dc, giaTri[i], {trai + 20, y + 66, phaiThe - 16, y + 98},
              fontVua(dc, giaTri[i], phaiThe - 16 - trai - 20, font.so, font.dam),
              canhBao ? Mau::CANH_BAO : i == 0 ? Mau::CHINH : Mau::CHU);
    }
}
