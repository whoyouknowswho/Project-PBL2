#include "CuaSo.h"
#include <algorithm>

using namespace std;

namespace {
const int CAO_CHAO = 96, CAO_SO_LIEU = 112;

int yNoiDung(bool khach) { return BoCuc::Y0 + (khach ? CAO_CHAO + 16 : 0) + CAO_SO_LIEU + 16 + 44 + 20; }
}

void CuaSoNhaHang::trangChu() {
    bool khach = dichVu.laKhachHang();
    int x = BoCuc::X0, phai = phaiNoiDung(), day = dayNoiDung();
    int yNut = BoCuc::Y0 + (khach ? CAO_CHAO + 16 : 0) + CAO_SO_LIEU + 16;
    int y = yNoiDung(khach);
    if (khach) { trangChuKhachHang(); return; }
    if (dichVu.laQuanLy()) {
        nut(L"Quản lý thực đơn", THUC_DON, x, yNut, 210, KieuNut::Chinh, Icon::THUC_DON, 44);
        nut(L"Xem báo cáo", BAO_CAO, x + 222, yNut, 180, KieuNut::Phu, Icon::BAO_CAO, 44);
    } else {
        nut(L"Tạo đơn bán hàng", BAN_HANG, x, yNut, 210, KieuNut::Chinh, Icon::THEM, 44);
    }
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
