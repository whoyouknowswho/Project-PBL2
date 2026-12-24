#include "CuaSo.h"
#include "LuoiMon.h"
#include <algorithm>
#include <stdexcept>

using namespace std;

// Thuc don toan chieu rong (ca Quan ly va Khach hang); mo cua so hop thoai rieng khi Them/Xem/Sua/Nhap kho.
void CuaSoNhaHang::trangThucDon() {
    bool quanLy = dichVu.laQuanLy();
    int x = BoCuc::X0, y = BoCuc::Y0, phai = phaiNoiDung(), day = dayNoiDung();

    int caoCongCu = 128;
    themThe({x, y, phai, y + caoCongCu});

    // Hang 1: O tim kiem + cac nut thao tac ben phai
    int xNut = phai - 24;
    if (quanLy) {
        xNut -= 84;
        nut(L"Xóa", NUT_XOA, xNut, y + 20, 84, KieuNut::NguyHiem, Icon::XOA);
        xNut -= 10 + 118;
        nut(L"Nhập kho", NUT_NHAPKHO, xNut, y + 20, 118, KieuNut::Phu, Icon::THEM);
        xNut -= 10 + 120;
        nut(L"Xem / Sửa", NUT_SUA, xNut, y + 20, 120, KieuNut::Phu, Icon::HO_SO);
        xNut -= 10 + 122;
        nut(L"Thêm món", NUT_MOI, xNut, y + 20, 122, KieuNut::Chinh, Icon::THEM);
    } else {
        xNut -= 140;
        nut(L"Xem chi tiết", NUT_SUA, xNut, y + 20, 140, KieuNut::Phu, Icon::HO_SO);
    }
    int rongTim = max(160, xNut - (x + 24) - 12);
    nhap(L"", TIM_KIEM, x + 24, y - 4, rongTim);
    datGoiY(TIM_KIEM, L"Tìm tất cả món ăn & nước uống theo mã hoặc tên");

    // Hang 2: Tab Thuc an / Nuoc uong + Loc con hang + Hop Sap xep ben phai
    int rongSapXep = 166;
    nut(L"Thức ăn", NUT_NHOM_THUCAN, x + 24, y + 72, 152, nhomThucDon == 0 ? KieuNut::TabChon : KieuNut::Tab);
    nut(L"Nước uống", NUT_NHOM_NUOC, x + 188, y + 72, 152, nhomThucDon == 1 ? KieuNut::TabChon : KieuNut::Tab);
    int rongLoc = max(170, (phai - 24 - rongSapXep - 16) - (x + 356));
    danhDau(L"Chỉ hiện món còn hàng", CON_HANG, x + 356, y + 78, min(230, rongLoc));
    chon(L"", SAP_XEP, phai - 24 - rongSapXep, y + 48, rongSapXep,
         {L"Mặc định", L"Tên A–Z", L"Giá tăng", L"Giá giảm"});

    taoLuoiMon(cuaSo, DANH_SACH_THUCDON, {x - 6, y + caoCongCu + 12, phai + 6, day}, &font, &anh);

    if (o(NUT_SUA)) EnableWindow(o(NUT_SUA), FALSE);
    if (o(NUT_NHAPKHO)) EnableWindow(o(NUT_NHAPKHO), FALSE);
    if (o(NUT_XOA)) EnableWindow(o(NUT_XOA), FALSE);
}

int CuaSoNhaHang::monThucDonDaChon() const {
    HWND luoi = o(DANH_SACH_THUCDON);
    if (!luoi) return -1;
    return static_cast<int>(SendMessageW(luoi, LM_LAYCHON, 0, 0));
}

void CuaSoNhaHang::moNhapKho() {
    int i = monThucDonDaChon();
    if (i < 0 || static_cast<size_t>(i) >= dichVu.thucDon().size())
        throw runtime_error("Hãy chọn một món trong thực đơn trước khi nhập kho.");
    KetQuaHopThoai kq = moHopThoaiNhapKho(cuaSo, dichVu, font, *dichVu.thucDon().at(i));
    if (kq.daThayDoi) {
        napThucDonAnh();
        if (!kq.thongBao.empty()) thanhCong(kq.thongBao);
    }
}

void CuaSoNhaHang::napThucDonAnh() {
    HWND luoi = o(DANH_SACH_THUCDON);
    if (!luoi) return;
    bool quanLy = dichVu.laQuanLy();
    wstring tim = catKhoangTrang(chuThuong(chu(TIM_KIEM)));
    const auto& menu = dichVu.thucDon();
    vector<int> ketQua;
    int soThucAn = 0, soNuoc = 0;
    for (size_t i = 0; i < menu.size(); i++) {
        const Mon& mon = *menu[i];
        bool laNuoc = mon.getLoai() == "Nuoc uong";
        if (laNuoc) soNuoc++; else soThucAn++;
        if (tim.empty() && laNuoc != (nhomThucDon == 1)) continue;
        if (!tim.empty() && !khopTuKhoa(mon.getMa() + " " + mon.getTen(), tim)) continue;
        int tonHienThi = quanLy ? mon.getTonKho() : dichVu.tonKhoKhaDung(mon.getMa());
        if (daDanhDau(CON_HANG) && tonHienThi == 0) continue;
        ketQua.push_back(static_cast<int>(i));
    }
    int cach = luaChon(SAP_XEP);
    if (cach > 0) quickSort(ketQua, [&](int a, int b) {
        if (cach == 1) {
            wstring ta = chuThuong(rong(menu[a]->getTen())), tb = chuThuong(rong(menu[b]->getTen()));
            return ta != tb ? ta < tb : a < b;
        }
        double ga = menu[a]->getGia(), gb = menu[b]->getGia();
        return ga != gb ? (cach == 2 ? ga < gb : ga > gb) : a < b;
    });
    vector<TheMon> cacThe;
    int chon = -1;
    for (int i : ketQua) {
        const Mon& mon = *menu[i];
        TheMon t = taoTheMonCoBan(i, mon, true);
        if (quanLy) {
            t.huyHieu = mon.getTonKho() == 0 ? L"Hết hàng" : L"Tồn kho: " + to_wstring(mon.getTonKho());
            mauHuyHieu(mon.getTonKho() == 0 ? L"Hết hàng" : mon.getTonKho() <= 5 ? L"Sắp hết" : L"", t.nenHuyHieu, t.mauHuyHieu);
            if (mon.getTonKho() > 5) { t.nenHuyHieu = Mau::THE; t.mauHuyHieu = Mau::CHU_NHAN; }
        } else if (dichVu.tonKhoKhaDung(mon.getMa()) == 0) {
            t.huyHieu = L"Hết hàng";
            mauHuyHieu(t.huyHieu, t.nenHuyHieu, t.mauHuyHieu);
            t.mo = true;
        }
        if (mon.getMa() == maDangSua) chon = i;
        cacThe.push_back(t);
    }
    luoiMonDat(luoi, cacThe, chon);
    bool coChon = (chon >= 0);
    if (o(NUT_SUA)) EnableWindow(o(NUT_SUA), coChon);
    if (o(NUT_NHAPKHO)) EnableWindow(o(NUT_NHAPKHO), coChon && quanLy);
    if (o(NUT_XOA)) EnableWindow(o(NUT_XOA), coChon && quanLy);
    gan(NUT_NHOM_THUCAN, L"Thức ăn (" + to_wstring(soThucAn) + L")");
    gan(NUT_NHOM_NUOC, L"Nước uống (" + to_wstring(soNuoc) + L")");
    datKieuNut(NUT_NHOM_THUCAN, (tim.empty() && nhomThucDon == 0) ? KieuNut::TabChon : KieuNut::Tab);
    datKieuNut(NUT_NHOM_NUOC, (tim.empty() && nhomThucDon == 1) ? KieuNut::TabChon : KieuNut::Tab);
    wstring phamVi = tim.empty() ? L"" : L" (tìm xuyên Thức ăn & Nước uống)";
    thanhCong(to_wstring(ketQua.size()) + L" món" + phamVi + L" · " +
              (quanLy ? L"Nhấp đúp thẻ món để chỉnh sửa, hoặc dùng thanh công cụ phía trên."
                      : L"Nhấp đúp thẻ món để xem chi tiết thông tin món."));
}
