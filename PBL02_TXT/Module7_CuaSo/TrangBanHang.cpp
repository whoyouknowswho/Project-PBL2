#include "CuaSo.h"
#include "LuoiMon.h"
#include <algorithm>
#include <stdexcept>

using namespace std;

namespace {
const int RONG_GIO = 360;

const KhachHang* timKhachTheoTuKhoa(const vector<KhachHang>& ds, const wstring& nhap) {
    wstring tk = chuThuong(catKhoangTrang(nhap));
    if (tk.empty() || tk == L"khách lẻ" || tk == L"khach le") return nullptr;
    for (const KhachHang& k : ds) {
        wstring ma = chuThuong(rong(k.getMa()));
        wstring ten = chuThuong(rong(k.getTen()));
        if (tk == ma || tk == ten || tk == ma + L" - " + ten) return &k;
    }
    for (const KhachHang& k : ds) {
        if (khopTuKhoa(k.getMa(), tk) || khopTuKhoa(k.getTen(), tk)) return &k;
    }
    return nullptr;
}
}

string CuaSoNhaHang::khachDaChon() const {
    if (!o(O_KHACH)) return "";
    const KhachHang* k = timKhachTheoTuKhoa(dichVu.khachHang(), chu(O_KHACH));
    return k ? k->getMa() : "";
}

void CuaSoNhaHang::anGoiYKhach() {
    HWND ds = o(GOI_Y_KHACH);
    if (ds && IsWindowVisible(ds)) {
        ShowWindow(ds, SW_HIDE);
        RedrawWindow(cuaSo, nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN);
    }
}

void CuaSoNhaHang::chonGoiYKhach() {
    HWND ds = o(GOI_Y_KHACH);
    if (!ds || !o(O_KHACH)) return;
    int i = static_cast<int>(SendMessageW(ds, LB_GETCURSEL, 0, 0));
    if (i < 0 || static_cast<size_t>(i) >= maKhachBanHang.size()) return;
    string ma = maKhachBanHang[i];
    wstring giaTri = L"Khách lẻ";
    for (const KhachHang& k : dichVu.khachHang()) {
        if (k.getMa() == ma) {
            giaTri = rong(k.getMa() + " - " + k.getTen());
            break;
        }
    }
    dangChonGoiYKhach = true;
    gan(O_KHACH, giaTri);
    SetFocus(o(O_KHACH));
    int n = GetWindowTextLengthW(o(O_KHACH));
    SendMessageW(o(O_KHACH), EM_SETSEL, n, n);
    dangChonGoiYKhach = false;
    khachDon = hep(giaTri);
    anGoiYKhach();
    capNhatKhachBanHang(false);
    napGio();
}

void CuaSoNhaHang::capNhatKhachBanHang(bool hienGoiY) {
    HWND nhanKhach = o(NHAN_KHACH);
    if (!nhanKhach || !o(O_KHACH)) return;
    wstring tk = catKhoangTrang(chu(O_KHACH));
    bool laKhachLe = chuThuong(tk) == L"khách lẻ" || chuThuong(tk) == L"khach le";
    HWND ds = o(GOI_Y_KHACH);
    if (ds) {
        SendMessageW(ds, LB_RESETCONTENT, 0, 0);
        maKhachBanHang.clear();
        if (hienGoiY && GetFocus() == o(O_KHACH)) {
            SendMessageW(ds, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Khách lẻ"));
            maKhachBanHang.push_back("");
            for (const KhachHang& k : dichVu.khachHang()) {
                wstring nhanMuc = rong(k.getMa() + " - " + k.getTen());
                if (tk.empty() || laKhachLe || khopTuKhoa(k.getMa(), tk) || khopTuKhoa(k.getTen(), tk) ||
                    khopTuKhoa(k.getMa() + " - " + k.getTen(), tk)) {
                    wstring hienThi = nhanMuc + L" (" + tenHangVip(k.getHangVip()) + L")";
                    SendMessageW(ds, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(hienThi.c_str()));
                    maKhachBanHang.push_back(k.getMa());
                }
            }
            RECT rKhung = khungNhap[O_KHACH];
            int soDong = min(6, max(1, static_cast<int>(maKhachBanHang.size())));
            int rongDs = max(static_cast<int>(rKhung.right - rKhung.left), 260);
            int xDs = min(static_cast<int>(rKhung.left), phaiNoiDung() - rongDs);
            SetWindowPos(ds, HWND_TOP, xDs, rKhung.bottom + 2, rongDs, soDong * 32 + 4,
                         SWP_NOACTIVATE | SWP_SHOWWINDOW);
            InvalidateRect(ds, nullptr, TRUE);
        } else {
            anGoiYKhach();
        }
    }

    if (tk.empty() || laKhachLe) {
        mauChuNhan[nhanKhach] = laKhachLe ? Mau::TOT : Mau::CHU_NHAN;
        gan(NHAN_KHACH, laKhachLe ? L"KH: Khách lẻ" : L"Khách hàng");
        InvalidateRect(nhanKhach, nullptr, TRUE);
        if (laKhachLe) thanhCong(L"Đã chọn: Khách lẻ (không áp dụng giảm giá thành viên).");
        return;
    }
    const KhachHang* k = timKhachTheoTuKhoa(dichVu.khachHang(), tk);
    if (k) {
        mauChuNhan[nhanKhach] = Mau::TOT;
        gan(NHAN_KHACH, L"KH: " + rong(k->getMa() + " - " + k->getTen()));
        InvalidateRect(nhanKhach, nullptr, TRUE);
        thanhCong(L"Đã chọn khách hàng: " + rong(k->getMa() + " - " + k->getTen()) +
                  L" · Hạng " + tenHangVip(k->getHangVip()) + L" (Giảm " + so(k->getPhanTramGiam()) + L"%)");
    } else {
        mauChuNhan[nhanKhach] = Mau::LOI;
        gan(NHAN_KHACH, L"Khách hàng (không tìm thấy)");
        InvalidateRect(nhanKhach, nullptr, TRUE);
        thanhCong(L"Không tìm thấy khách hàng theo mã số hoặc tên đã nhập.");
    }
}

string CuaSoNhaHang::nhanVienDaChon() const {
    return dichVu.phien().maLienKet.empty() ? dichVu.phien().tenDangNhap : dichVu.phien().maLienKet;
}

string CuaSoNhaHang::banDaChon() const {
    int i = luaChon(O_BAN_CHON);
    if (i < 0 || static_cast<size_t>(i) >= dsMaBanChon.size()) return "";
    return dsMaBanChon[i];
}

// Cot trai (tim, nhom, luoi mon, so luong) va the gio hang ben phai; dung chung cho Ban hang va Dat mon.
void CuaSoNhaHang::dungLuoiDatMon(int x, int y, int w, int h) {
    bool datMon = trangHienTai == DAT_MON;
    int day = y + h;
    // Cot hep (cua so nho): o tim mot dong, hai nut nhom xuong dong duoi.
    bool hep = w < 600;
    int caoCongCu = hep ? 116 : 64;
    int rongTab = hep ? (w - 48 - 12) / 2 : 150;
    int rongTim = hep ? w - 48 : w - 48 - 2 * rongTab - 24;
    int xTab = hep ? x + 24 : x + 24 + rongTim + 12, yTab = hep ? y + 64 : y + 12;
    themThe({x, y, x + w, y + caoCongCu});
    nhap(L"", TIM_KIEM, x + 24, y - 12, rongTim);
    datGoiY(TIM_KIEM, L"Tìm tất cả món ăn & nước uống theo tên hoặc mã");
    nut(L"Thức ăn", NUT_NHOM_THUCAN, xTab, yTab, rongTab, nhomDatMon == 0 ? KieuNut::TabChon : KieuNut::Tab);
    nut(L"Nước uống", NUT_NHOM_NUOC, xTab + rongTab + 12, yTab, rongTab, nhomDatMon == 1 ? KieuNut::TabChon : KieuNut::Tab);
    taoLuoiMon(cuaSo, DANH_SACH_MON, {x - 6, y + caoCongCu + 12, x + w + 6, day - 130}, &font, &anh);

    int yDuoi = day - 118;
    themThe({x, yDuoi, x + w, day});
    nut(L"", NUT_GIAM_SL, x + 16, yDuoi + 12, 36, KieuNut::Phu, Icon::TRU);
    nhap(L"", O_SOLUONG, x + 56, yDuoi - 12, 52, L"1");
    nut(L"", NUT_TANG_SL, x + 112, yDuoi + 12, 36, KieuNut::Phu, Icon::THEM);
    nhanDam(L"Size", x + 160, yDuoi + 22, 42, NHAN_SIZE);
    chon(L"", O_SIZE, x + 206, yDuoi - 12, 108, {L"S (-5k)", L"M", L"L (+5k)"});
    chonMuc(O_SIZE, 1);
    danhDau(L"Có đá", O_CODA, x + 326, yDuoi + 18, 88, true);
    ShowWindow(o(NHAN_SIZE), SW_HIDE);
    ShowWindow(o(O_SIZE), SW_HIDE);
    ShowWindow(o(O_CODA), SW_HIDE);
    EnableWindow(o(O_SIZE), FALSE);
    EnableWindow(o(O_CODA), FALSE);
    int rongNut = min(220, w - 40 - 160);
    HWND nhanChon = nhan(L"Chọn món ở trên để thêm vào giỏ", x + 20, yDuoi + 62, w - 60 - rongNut, false, NHAN_MON_CHON, 44);
    mauChuNhan[nhanChon] = Mau::CHU_NHAN;
    nut(L"Thêm món đã chọn", NUT_THEM_GIO, x + w - 20 - rongNut, yDuoi + 62, rongNut, KieuNut::Chinh, Icon::THEM, 44);

    int xg = phaiNoiDung() - RONG_GIO, wg = RONG_GIO;
    themThe({xg, y, xg + wg, day});
    themDauThe(xg + 20, y + 18, wg - 40, Icon::BAN_HANG, datMon ? L"Giỏ món của bạn" : L"Giỏ hàng",
               datMon ? L"Tồn kho và bàn được giữ ngay khi gửi đơn." : L"Chọn món và nhấn Thanh toán.");
    bang(BANG_GIO, xg + 12, y + 72, wg - 24, max(80, h - 72 - 232), {{L"Món / tùy chọn", 170}, {L"SL", 44}, {L"Thành tiền", 116}});
    canCot(BANG_GIO, 1, LVCFMT_CENTER);
    canCot(BANG_GIO, 2, LVCFMT_RIGHT);
    tao(L"STATIC", L"", SS_LEFT, O_TONG, 0, 0, 1, 1);
    ShowWindow(o(O_TONG), SW_HIDE);
    nut(L"", NUT_GIAM_GIO, xg + 20, day - 108, 40, KieuNut::Phu, Icon::TRU);
    nut(L"", NUT_TANG_GIO, xg + 68, day - 108, 40, KieuNut::Phu, Icon::THEM);
    nut(L"Xóa", NUT_XOA_GIO, xg + 116, day - 108, 92, KieuNut::NguyHiem, Icon::XOA);
    nut(L"Hủy giỏ", NUT_HUY_GIO, xg + 216, day - 108, wg - 236, KieuNut::Phu, Icon::HUY);
    if (datMon) {
        nut(L"Gửi đơn đặt món", NUT_GUI_DON, xg + 20, day - 60, wg - 40, KieuNut::Chinh, Icon::DON_DAT, 44);
    } else {
        nut(L"Thanh toán", NUT_THANHTOAN, xg + 20, day - 60, wg - 40, KieuNut::Chinh, Icon::TIEN, 44);
    }
}

RECT CuaSoNhaHang::vungTongGio() const {
    int y = trangHienTai == DAT_MON ? (BoCuc::Y0 + 88) : (BoCuc::Y0 + 100);
    int xg = phaiNoiDung() - RONG_GIO, day = dayNoiDung();
    RECT bangR = {xg, y + 72, xg + RONG_GIO, y + 72 + max(80, day - y - 72 - 232)};
    return {xg + 20, bangR.bottom + 10, xg + RONG_GIO - 20, day - 118};
}

void CuaSoNhaHang::trangBanHang() {
    if (maHoaDon.empty()) maHoaDon = dichVu.maHoaDonMoi();
    if (ngayDon.empty()) ngayDon = homNay();
    int x = BoCuc::X0, y = BoCuc::Y0, w = phaiNoiDung() - x;
    themThe({x, y, x + w, y + 88});
    int gap = 12;
    int o5 = (w - 48 - 4 * gap) / 5;
    nhap(L"Mã hóa đơn", O_MA, x + 24, y + 8, o5, rong(maHoaDon));
    chiDoc(O_MA);
    nhap(L"Ngày lập", O_NGAY, x + 24 + (o5 + gap), y + 8, o5, rong(ngayDon));
    nhanDam(L"Khách hàng", x + 24 + 2 * (o5 + gap), y + 8, o5, NHAN_KHACH);
    nhap(L"", O_KHACH, x + 24 + 2 * (o5 + gap), y + 8, o5, rong(khachDon));
    datGoiY(O_KHACH, L"Mã hoặc tên (Khách lẻ)");

    vector<wstring> dsBanHien = {L"Mang về / Quầy"};
    dsMaBanChon = {""};
    vector<DonDatMon> dsDon = dichVu.danhSachDonDat();
    for (const Ban& b : dichVu.danhSachBan()) {
        bool coDonCho = any_of(dsDon.begin(), dsDon.end(), [&](const DonDatMon& d) {
            return d.trangThai == "CHO" && d.duTinh.getMaBan() == b.maBan;
        });
        dsMaBanChon.push_back(b.maBan);
        wstring trangThaiBan = coDonCho ? L" (Đang có đơn)" : (b.trangThai == "CO_NGUOI" ? L" (Có khách)" : L" (Trống)");
        dsBanHien.push_back(rong(b.maBan + " - " + b.tenBan) + trangThaiBan);
    }
    chon(L"Bàn ăn", O_BAN_CHON, x + 24 + 3 * (o5 + gap), y + 8, o5, dsBanHien);
    chonMuc(O_BAN_CHON, 0);

    nhap(L"Nhân viên", O_NHANVIEN, x + 24 + 4 * (o5 + gap), y + 8, w - 48 - 4 * (o5 + gap),
         rong(nhanVienDaChon()));
    chiDoc(O_NHANVIEN);
    int top = y + 100;
    dungLuoiDatMon(x, top, phaiNoiDung() - RONG_GIO - BoCuc::KHOANG - x, dayNoiDung() - top);
    HWND goiY = tao(L"LISTBOX", L"",
                    WS_BORDER | WS_VSCROLL | LBS_NOTIFY | LBS_OWNERDRAWFIXED | LBS_HASSTRINGS | LBS_NOINTEGRALHEIGHT,
                    GOI_Y_KHACH, x + 24 + 2 * (o5 + gap), y + 74, max(o5, 220), 100);
    ShowWindow(goiY, SW_HIDE);
}

void CuaSoNhaHang::trangDatMon() {
    int x = BoCuc::X0, y = BoCuc::Y0, w = phaiNoiDung() - x;
    themThe({x, y, x + w, y + 76});
    vector<wstring> dsBanHien = {L"Mang về / Không đặt bàn"};
    dsMaBanChon = {""};
    for (const Ban& b : dichVu.danhSachBan()) {
        if (b.trangThai == "CO_NGUOI") continue;
        dsMaBanChon.push_back(b.maBan);
        dsBanHien.push_back(rong(b.maBan + " - " + b.tenBan) + L" (" + so(b.soGhe) + L" ghế · Trống)");
    }
    chon(L"Chọn bàn ăn (tùy chọn)", O_BAN_CHON, x + 24, y + 6, 360, dsBanHien);
    chonMuc(O_BAN_CHON, 0);
    nhan(L"Chọn bàn trống để giữ chỗ trước khi đến nhà hàng, hoặc để Mang về.", x + 404, y + 36, w - 428);
    int top = y + 88;
    dungLuoiDatMon(x, top, phaiNoiDung() - RONG_GIO - BoCuc::KHOANG - x, dayNoiDung() - top);
    thanhCong(L"Chọn bàn (nếu dùng tại chỗ), chọn món và gửi đơn đặt cho nhà hàng.");
}

int CuaSoNhaHang::monDatDaChon() const {
    HWND luoi = o(DANH_SACH_MON);
    if (!luoi) return -1;
    return static_cast<int>(SendMessageW(luoi, LM_LAYCHON, 0, 0));
}

void CuaSoNhaHang::chonMonDat() {
    int i = monDatDaChon();
    bool hopLe = i >= 0 && static_cast<size_t>(i) < dichVu.thucDon().size();
    bool nuoc = false, conHang = false;
    if (hopLe) {
        const Mon& mon = *dichVu.thucDon()[i];
        maMonDangChon = mon.getMa();
        nuoc = mon.getLoai() == "Nuoc uong";
        int daChon = 0;
        for (const YeuCauMon& muc : gioHang) if (muc.maMon == mon.getMa()) daChon += muc.soLuong;
        conHang = dichVu.tonKhoKhaDung(mon.getMa()) > daChon;
        gan(NHAN_MON_CHON, L"Đang chọn: " + rong(mon.getTen()));
    } else {
        maMonDangChon.clear();
        gan(NHAN_MON_CHON, L"Chọn món ở trên để thêm vào giỏ");
    }
    EnableWindow(o(O_SIZE), nuoc);
    EnableWindow(o(O_CODA), nuoc);
    ShowWindow(o(NHAN_SIZE), nuoc ? SW_SHOW : SW_HIDE);
    ShowWindow(o(O_SIZE), nuoc ? SW_SHOW : SW_HIDE);
    ShowWindow(o(O_CODA), nuoc ? SW_SHOW : SW_HIDE);
    EnableWindow(o(NUT_THEM_GIO), hopLe && conHang);
}

void CuaSoNhaHang::napMonDat() {
    HWND luoi = o(DANH_SACH_MON);
    if (!luoi) return;
    bool datMon = trangHienTai == DAT_MON;
    wstring tim = catKhoangTrang(chuThuong(chu(TIM_KIEM)));
    const auto& menu = dichVu.thucDon();
    vector<TheMon> cacThe;
    int thucAn = 0, nuoc = 0, chon = -1;
    for (size_t i = 0; i < menu.size(); i++) {
        const Mon& mon = *menu[i];
        bool laNuoc = mon.getLoai() == "Nuoc uong";
        if (laNuoc) nuoc++; else thucAn++;
        if (tim.empty() && laNuoc != (nhomDatMon == 1)) continue;
        if (!tim.empty() && !khopTuKhoa(mon.getTen() + " " + mon.getMa(), tim)) continue;
        int trongGio = 0;
        for (const YeuCauMon& muc : gioHang) if (muc.maMon == mon.getMa()) trongGio += muc.soLuong;
        int con = dichVu.tonKhoKhaDung(mon.getMa()) - trongGio;
        TheMon t = taoTheMonCoBan(static_cast<int>(i), mon);
        if (con <= 0) {
            t.huyHieu = datMon ? L"Đã hết món" : L"Hết hàng";
            mauHuyHieu(t.huyHieu, t.nenHuyHieu, t.mauHuyHieu);
            t.mo = true;
        } else if (!datMon) {
            t.huyHieu = L"Còn " + to_wstring(con);
            t.nenHuyHieu = Mau::THE;
            t.mauHuyHieu = con <= 5 ? Mau::CANH_BAO : Mau::CHU_NHAN;
        }
        if (mon.getMa() == maMonDangChon) chon = static_cast<int>(i);
        cacThe.push_back(t);
    }
    luoiMonDat(luoi, cacThe, chon);
    gan(NUT_NHOM_THUCAN, L"Thức ăn (" + to_wstring(thucAn) + L")");
    gan(NUT_NHOM_NUOC, L"Nước uống (" + to_wstring(nuoc) + L")");
    datKieuNut(NUT_NHOM_THUCAN, (tim.empty() && nhomDatMon == 0) ? KieuNut::TabChon : KieuNut::Tab);
    datKieuNut(NUT_NHOM_NUOC, (tim.empty() && nhomDatMon == 1) ? KieuNut::TabChon : KieuNut::Tab);
    chonMonDat();
}

void CuaSoNhaHang::tinhTongGio(double& tamTinh, double& giam) const {
    TongGioHang tong = dichVu.tinhTamTinhGio(gioHang, dichVu.laKhachHang() ? "" : khachDaChon());
    tamTinh = tong.tamTinh;
    giam = tong.giamGia;
}

void CuaSoNhaHang::napGio() {
    HWND bangGio = o(BANG_GIO);
    if (!bangGio) return;
    ListView_DeleteAllItems(bangGio);
    for (size_t i = 0; i < gioHang.size(); i++) {
        const YeuCauMon& muc = gioHang[i];
        for (const unique_ptr<Mon>& mon : dichVu.thucDon()) {
            if (mon->getMa() != muc.maMon) continue;
            string ten = DichVuNhaHang::tenHienThiMon(*mon, muc.sizeLy, muc.coDa);
            double thanhTien = DichVuNhaHang::giaTheoSize(*mon, muc.sizeLy) * muc.soLuong;
            dongBang(BANG_GIO, {rong(ten), so(muc.soLuong), tien(thanhTien)}, static_cast<int>(i));
        }
    }
    double tamTinh, giam;
    tinhTongGio(tamTinh, giam);
    if (trangHienTai == DAT_MON)
        gan(O_TONG, L"Tạm tính: " + tien(tamTinh) + L"\r\nGiảm giá: " + tien(giam) + L"\r\nDự kiến: " + tien(tamTinh - giam));
    else
        gan(O_TONG, L"Tạm tính: " + tien(tamTinh) + L"   •   Giảm: " + tien(giam) + L"\r\nThanh toán: " + tien(tamTinh - giam));
    bool coMon = !gioHang.empty();
    ShowWindow(bangGio, coMon ? SW_SHOW : SW_HIDE);
    EnableWindow(o(NUT_THANHTOAN), coMon);
    EnableWindow(o(NUT_GUI_DON), coMon);
    EnableWindow(o(NUT_GIAM_GIO), coMon);
    EnableWindow(o(NUT_TANG_GIO), coMon);
    EnableWindow(o(NUT_XOA_GIO), coMon);
    EnableWindow(o(NUT_HUY_GIO), coMon);
    InvalidateRect(cuaSo, nullptr, FALSE);
}

void CuaSoNhaHang::veTongGio(HDC dc) {
    if (!o(BANG_GIO)) return;
    RECT r = vungTongGio();
    if (gioHang.empty()) {
        int y = BoCuc::Y0 + (trangHienTai == DAT_MON ? 88 : 100) + 72;
        int giua = (r.left + r.right) / 2;
        veVongTron(dc, giua, y + 56, 32, Mau::PHU_NEN);
        veIcon(dc, Icon::BAN_HANG, {giua - 32, y + 24, giua + 32, y + 88}, font.iconLon, Mau::CHINH);
        veChu(dc, L"Giỏ món đang trống.", {r.left, y + 100, r.right, y + 124}, font.nut, Mau::CHU, DT_CENTER);
        veChu(dc, L"Chọn món bên trái để bắt đầu.", {r.left, y + 124, r.right, y + 146}, font.nho, Mau::CHU_MO, DT_CENTER);
    }
    double tamTinh, giam;
    tinhTongGio(tamTinh, giam);
    int y = r.bottom - 104;
    veChu(dc, L"Tạm tính", {r.left, y, r.right, y + 24}, font.thuong, Mau::CHU_MO);
    veChu(dc, tien(tamTinh), {r.left, y, r.right, y + 24}, font.thuong, Mau::CHU, DT_RIGHT);
    veChu(dc, L"Giảm giá", {r.left, y + 28, r.right, y + 52}, font.thuong, Mau::CHU_MO);
    veChu(dc, giam > 0 ? L"− " + tien(giam) : tien(giam), {r.left, y + 28, r.right, y + 52}, font.thuong, Mau::TOT, DT_RIGHT);
    RECT hop = {r.left - 6, y + 60, r.right + 6, y + 104};
    veHinhBoGoc(dc, hop, 10, Mau::PHU_NEN);
    veChu(dc, trangHienTai == DAT_MON ? L"Dự kiến" : L"Thanh toán", {hop.left + 12, hop.top, hop.right, hop.bottom},
          font.nut, Mau::PHU_CHU);
    veChu(dc, tien(tamTinh - giam), {hop.left, hop.top, hop.right - 12, hop.bottom}, font.so, Mau::CHINH, DT_RIGHT);
}

void CuaSoNhaHang::doiSoLuong(int buoc) {
    int sl = 1;
    try { sl = stoi(duLieu(O_SOLUONG)); } catch (...) { sl = 1; }
    sl = max(1, min(999, sl + buoc));
    gan(O_SOLUONG, to_wstring(sl));
}

void CuaSoNhaHang::doiSoLuongGio(int buoc) {
    int i = dongChon(BANG_GIO);
    if (i < 0 || static_cast<size_t>(i) >= gioHang.size())
        throw runtime_error("Chọn một món trong giỏ hàng để tăng hoặc giảm số lượng.");
    YeuCauMon& muc = gioHang[i];
    if (buoc > 0) {
        int tongTrongGio = 0;
        for (const YeuCauMon& m : gioHang) if (m.maMon == muc.maMon) tongTrongGio += m.soLuong;
        int khaDung = dichVu.tonKhoKhaDung(muc.maMon);
        if (tongTrongGio + buoc > khaDung)
            throw runtime_error("Số lượng vượt quá tồn kho khả dụng còn lại của món này.");
        muc.soLuong += buoc;
    } else {
        muc.soLuong += buoc;
        if (muc.soLuong <= 0) gioHang.erase(gioHang.begin() + i);
    }
    napGio();
    napMonDat();
    if (!gioHang.empty()) {
        int chonLai = min(i, static_cast<int>(gioHang.size()) - 1);
        ListView_SetItemState(o(BANG_GIO), chonLai, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
    }
}

void CuaSoNhaHang::themVaoGio() {
    int i = monDatDaChon();
    if (i < 0) throw runtime_error("Chọn một món trong danh sách bên trái trước.");
    const Mon& mon = *dichVu.thucDon().at(i);
    int sl = static_cast<int>(soNhap(O_SOLUONG, "Số lượng", true));
    int daChon = 0;
    for (const YeuCauMon& muc : gioHang) if (muc.maMon == mon.getMa()) daChon += muc.soLuong;
    int khaDung = dichVu.tonKhoKhaDung(mon.getMa());
    if (sl < 1 || sl > khaDung - daChon)
        throw runtime_error("Số lượng phải lớn hơn 0 và không vượt tồn kho khả dụng còn lại.");
    YeuCauMon muc;
    muc.maMon = mon.getMa();
    muc.soLuong = sl;
    if (mon.getLoai() == "Nuoc uong") {
        int idxSize = luaChon(O_SIZE);
        muc.sizeLy = (idxSize == 0) ? "S" : (idxSize == 2 ? "L" : "M");
        muc.coDa = daDanhDau(O_CODA);
    } else {
        muc.sizeLy = "";
        muc.coDa = false;
    }
    bool gop = false;
    for (YeuCauMon& cu : gioHang) {
        if (cu.maMon == muc.maMon && cu.sizeLy == muc.sizeLy && cu.coDa == muc.coDa) {
            cu.soLuong += sl;
            gop = true;
            break;
        }
    }
    if (!gop) gioHang.push_back(muc);
    napGio();
    napMonDat();
    thanhCong(L"Đã thêm " + rong(DichVuNhaHang::tenHienThiMon(mon, muc.sizeLy, muc.coDa)) + L" vào giỏ.");
}

void CuaSoNhaHang::thanhToan() {
    string ma = duLieu(O_MA), ngay = duLieu(O_NGAY), kh = khachDaChon(), nv = nhanVienDaChon(), ban = banDaChon();
    wstring tk = catKhoangTrang(chu(O_KHACH));
    if (!tk.empty() && chuThuong(tk) != L"khách lẻ" && chuThuong(tk) != L"khach le" && kh.empty())
        throw runtime_error("Không tìm thấy khách hàng theo mã số hoặc tên đã nhập. Hãy kiểm tra lại hoặc xóa trống cho Khách lẻ.");
    HoaDon truoc = dichVu.xemTruocHoaDon(ma, ngay, kh, nv, gioHang, ban);
    if (!xacNhan(L"Xác nhận thanh toán " + tien(truoc.tongTien()) + L" và lưu hóa đơn?")) return;
    HoaDon daLuu = dichVu.thanhToan(ma, ngay, kh, nv, gioHang, ban);
    gioHang.clear();
    khachDon.clear();
    if (o(O_KHACH)) gan(O_KHACH, L"");
    maHoaDon = dichVu.maHoaDonMoi();
    gan(O_MA, rong(maHoaDon));
    hienTrang(BAN_HANG);
    thanhCong(L"Đã thanh toán và lưu hóa đơn " + rong(daLuu.getMa()));
    xemHoaDon(cuaSo, daLuu, font);
}
