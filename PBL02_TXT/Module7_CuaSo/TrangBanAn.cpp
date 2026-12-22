#include "CuaSo.h"
#include <stdexcept>

using namespace std;

void CuaSoNhaHang::trangBanAn() {
    bool quanLy = dichVu.laQuanLy();
    int phai = phaiNoiDung(), day = dayNoiDung(), y = BoCuc::Y0;
    int rongForm = 364, xForm = phai - rongForm;
    int xBang = BoCuc::X0, rongBang = xForm - BoCuc::KHOANG - xBang;

    themThe({xBang, y, xForm - BoCuc::KHOANG, day});
    themDauThe(xBang + 24, y + 20, rongBang - 48, Icon::NHA_HANG, L"Sơ đồ & Danh sách bàn ăn",
               L"Lọc bàn đang trống, bàn có người hoặc chọn bàn để thao tác.");
    nut(L"Tất cả", NUT_LOC_BAN_TATCA, xBang + 24, y + 72, 108, locBan == 0 ? KieuNut::ChipChon : KieuNut::Chip, 0, 36);
    nut(L"Bàn đang trống", NUT_LOC_BAN_TRONG, xBang + 144, y + 72, 146, locBan == 1 ? KieuNut::ChipChon : KieuNut::Chip, 0, 36);
    nut(L"Bàn có người", NUT_LOC_BAN_CONGUOI, xBang + 302, y + 72, 140, locBan == 2 ? KieuNut::ChipChon : KieuNut::Chip, 0, 36);

    bang(BANG_CHINH, xBang + 16, y + 122, rongBang - 32, day - y - 138,
         {{L"Mã bàn", 100}, {L"Tên bàn", 180}, {L"Số ghế", 100}, {L"Trạng thái", 150}}, 3);
    canCot(BANG_CHINH, 2, LVCFMT_CENTER);

    // The thao tac nhanh (Mo ban / Tra ban / Chuyen ban)
    int x = xForm + 24, w = rongForm - 48, nua = (w - 12) / 2;
    themThe({xForm, y, phai, y + 250});
    themDauThe(x, y + 18, w, Icon::DON_DAT, L"Thao tác bàn", L"Mở bàn, trả bàn hoặc chuyển sang bàn trống.");
    nut(L"Mở bàn", NUT_MO_BAN, x, y + 72, nua, KieuNut::Chinh, Icon::DANH_DAU);
    nut(L"Trả bàn", NUT_TRA_BAN, x + nua + 12, y + 72, w - nua - 12, KieuNut::Phu, Icon::LAM_MOI);
    chon(L"Chuyển sang bàn trống", O_BAN_DICH, x, y + 122, w, {L"(Chưa có bàn trống)"});
    nut(L"Chuyển bàn", NUT_CHUYEN_BAN, x, y + 196, w, KieuNut::Phu, Icon::NHA_HANG);

    // The quan tri ban (chi danh cho Quan ly)
    if (quanLy) {
        int yQ = y + 266;
        themThe({xForm, yQ, phai, min(day, yQ + 332)});
        themDauThe(x, yQ + 18, w, Icon::HO_SO, L"Thông tin bàn", L"Thêm mới hoặc sửa tên, số ghế.");
        nhap(L"Mã bàn (tự động)", O_MA, x, yQ + 68, nua);
        chiDoc(O_MA);
        nhap(L"Số ghế", O_SOGHE, x + nua + 12, yQ + 68, w - nua - 12, L"4");
        nhap(L"Tên bàn", O_TEN, x, yQ + 136, w);
        nut(L"Lưu bàn", NUT_LUU, x, yQ + 214, w - 110, KieuNut::Chinh, Icon::LUU);
        nut(L"Xóa", NUT_XOA, x + w - 98, yQ + 214, 98, KieuNut::NguyHiem, Icon::XOA);
        nut(L"Thêm bàn mới", NUT_MOI, x, yQ + 264, w, KieuNut::Phu, Icon::THEM);
        EnableWindow(o(NUT_XOA), !maDangSua.empty());
    }
    napBanAn();
}

void CuaSoNhaHang::napBanAn() {
    bool cu = dangVeBang;
    dangVeBang = true;
    ListView_DeleteAllItems(o(BANG_CHINH));
    banHienThi.clear();
    dsMaBanDich.clear();
    int soTrong = 0, soCoNguoi = 0;
    const vector<Ban>& ds = dichVu.danhSachBan();
    for (const Ban& b : ds) {
        bool trong = b.trangThai != "CO_NGUOI";
        if (trong) {
            soTrong++;
            dsMaBanDich.push_back(b.maBan);
        } else {
            soCoNguoi++;
        }
        if ((locBan == 1 && !trong) || (locBan == 2 && trong)) continue;
        int idx = static_cast<int>(banHienThi.size());
        banHienThi.push_back(b);
        dongBang(BANG_CHINH, {rong(b.maBan), rong(b.tenBan), so(b.soGhe) + L" ghế",
                              trong ? L"Bàn trống" : L"Có người"}, idx);
    }
    if (HWND hop = o(O_BAN_DICH)) {
        SendMessageW(hop, CB_RESETCONTENT, 0, 0);
        for (const string& ma : dsMaBanDich) {
            for (const Ban& b : ds) {
                if (b.maBan == ma) {
                    wstring muc = rong(b.maBan + " - " + b.tenBan) + L" (" + so(b.soGhe) + L" ghế)";
                    SendMessageW(hop, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(muc.c_str()));
                    break;
                }
            }
        }
        if (dsMaBanDich.empty())
            SendMessageW(hop, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"(Không còn bàn trống)"));
        SendMessageW(hop, CB_SETCURSEL, 0, 0);
    }
    datKieuNut(NUT_LOC_BAN_TATCA, locBan == 0 ? KieuNut::ChipChon : KieuNut::Chip);
    datKieuNut(NUT_LOC_BAN_TRONG, locBan == 1 ? KieuNut::ChipChon : KieuNut::Chip);
    datKieuNut(NUT_LOC_BAN_CONGUOI, locBan == 2 ? KieuNut::ChipChon : KieuNut::Chip);
    gan(NUT_LOC_BAN_TATCA, L"Tất cả (" + to_wstring(ds.size()) + L")");
    gan(NUT_LOC_BAN_TRONG, L"Trống (" + to_wstring(soTrong) + L")");
    gan(NUT_LOC_BAN_CONGUOI, L"Có người (" + to_wstring(soCoNguoi) + L")");
    EnableWindow(o(NUT_MO_BAN), FALSE);
    EnableWindow(o(NUT_TRA_BAN), FALSE);
    EnableWindow(o(NUT_CHUYEN_BAN), FALSE);
    dangVeBang = cu;
    thanhCong(L"Tổng " + to_wstring(ds.size()) + L" bàn · " + to_wstring(soTrong) + L" bàn trống · " +
              to_wstring(soCoNguoi) + L" bàn đang có khách.");
}

void CuaSoNhaHang::chonBanAn() {
    int i = dongChon(BANG_CHINH);
    if (i < 0 || static_cast<size_t>(i) >= banHienThi.size()) return;
    const Ban& b = banHienThi[i];
    maDangSua = b.maBan;
    bool trong = b.trangThai != "CO_NGUOI";
    EnableWindow(o(NUT_MO_BAN), trong);
    EnableWindow(o(NUT_TRA_BAN), !trong);
    EnableWindow(o(NUT_CHUYEN_BAN), !trong && !dsMaBanDich.empty());
    if (dichVu.laQuanLy()) {
        gan(O_MA, rong(b.maBan));
        gan(O_TEN, rong(b.tenBan));
        gan(O_SOGHE, so(b.soGhe));
        EnableWindow(o(NUT_XOA), trong);
    }
}

void CuaSoNhaHang::xuLyBanAn(int id) {
    if (id == NUT_LOC_BAN_TATCA || id == NUT_LOC_BAN_TRONG || id == NUT_LOC_BAN_CONGUOI) {
        locBan = (id == NUT_LOC_BAN_TRONG) ? 1 : (id == NUT_LOC_BAN_CONGUOI ? 2 : 0);
        maDangSua.clear();
        napBanAn();
        return;
    }
    if (maDangSua.empty()) throw runtime_error("Hãy chọn một bàn trong danh sách trước.");
    if (id == NUT_MO_BAN) {
        dichVu.doiTrangThaiBan(maDangSua, "CO_NGUOI");
        string ma = maDangSua;
        napBanAn();
        thanhCong(L"Đã mở bàn " + rong(ma) + L" (Có người).");
    } else if (id == NUT_TRA_BAN) {
        dichVu.doiTrangThaiBan(maDangSua, "TRONG");
        string ma = maDangSua;
        napBanAn();
        thanhCong(L"Đã trả bàn " + rong(ma) + L" (Bàn trống).");
    } else if (id == NUT_CHUYEN_BAN) {
        int idx = luaChon(O_BAN_DICH);
        if (idx < 0 || static_cast<size_t>(idx) >= dsMaBanDich.size())
            throw runtime_error("Không còn bàn trống để chuyển.");
        string dich = dsMaBanDich[idx];
        dichVu.chuyenBan(maDangSua, dich);
        string nguon = maDangSua;
        maDangSua.clear();
        napBanAn();
        thanhCong(L"Đã chuyển khách từ bàn " + rong(nguon) + L" sang bàn " + rong(dich) + L".");
    }
}
