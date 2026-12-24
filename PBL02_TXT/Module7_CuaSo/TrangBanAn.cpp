#include "CuaSo.h"
#include <stdexcept>

using namespace std;

// Trang Ban an: Quan ly duoc Them ban; Nhan vien duoc Mo ban va Tra ban ve trang thai Trong.
void CuaSoNhaHang::trangBanAn() {
    bool quanLy = dichVu.laQuanLy();
    int x = BoCuc::X0, y = BoCuc::Y0, phai = phaiNoiDung(), day = dayNoiDung();
    int rongThe = phai - x;

    themThe({x, y, phai, day});
    if (quanLy) {
        nut(L"Thêm bàn", NUT_THEM_BAN, phai - 24 - 134, y + 20, 134, KieuNut::Chinh, Icon::THEM);
        nhap(L"", O_SOGHE, phai - 24 - 134 - 12 - 110, y - 4, 110, L"4");
        datGoiY(O_SOGHE, L"Số ghế (1–30)");
        themDauThe(x + 24, y + 20, rongThe - 48 - 270, Icon::NHA_HANG, L"Danh sách bàn ăn",
                   L"Sắp xếp theo số ghế tăng dần · Nhập số ghế rồi nhấn Thêm bàn.");
    } else {
        nut(L"Trả bàn", NUT_TRA_BAN, phai - 24 - 124, y + 20, 124, KieuNut::Chinh, Icon::LAM_MOI);
        nut(L"Mở bàn", NUT_MO_BAN, phai - 24 - 124 - 12 - 124, y + 20, 124, KieuNut::Phu, Icon::NHA_HANG);
        themDauThe(x + 24, y + 20, rongThe - 48 - 270, Icon::NHA_HANG, L"Danh sách bàn ăn",
                   L"Chọn bàn để Mở bàn hoặc Trả bàn · Thanh toán xong bàn tự động về Trống.");
    }

    bang(BANG_CHINH, x + 16, y + 76, rongThe - 32, day - y - 92,
         {{L"Mã bàn", 120}, {L"Tên bàn", 240}, {L"Số ghế", 120}, {L"Trạng thái", 180}}, 3);
    canCot(BANG_CHINH, 2, LVCFMT_CENTER);
    napBanAn();
}

void CuaSoNhaHang::napBanAn() {
    bool cu = dangVeBang;
    dangVeBang = true;
    ListView_DeleteAllItems(o(BANG_CHINH));

    const vector<Ban>& ds = dichVu.danhSachBan();
    int soTrong = 0;
    for (int i = 0; i < (int)ds.size(); i++) {
        const Ban& b = ds[i];
        bool trong = (b.trangThai != "CO_NGUOI");
        if (trong) soTrong++;
        wstring trangThai = trong ? L"Trống" : L"Có người";
        dongBang(BANG_CHINH, {rong(b.maBan), rong(b.tenBan), so(b.soGhe), trangThai}, i);
    }

    if (o(NUT_MO_BAN)) EnableWindow(o(NUT_MO_BAN), FALSE);
    if (o(NUT_TRA_BAN)) EnableWindow(o(NUT_TRA_BAN), FALSE);
    dangVeBang = cu;
    thanhCong(L"Tổng " + to_wstring(ds.size()) + L" bàn · " + to_wstring(soTrong) +
              L" bàn trống, " + to_wstring((int)ds.size() - soTrong) + L" bàn có người.");
}

void CuaSoNhaHang::chonBanAn() {
    if (dichVu.laQuanLy()) return;
    int i = dongChon(BANG_CHINH);
    const vector<Ban>& ds = dichVu.danhSachBan();
    if (i < 0 || i >= (int)ds.size()) return;
    bool trong = (ds[i].trangThai != "CO_NGUOI");
    if (o(NUT_MO_BAN)) EnableWindow(o(NUT_MO_BAN), trong);
    if (o(NUT_TRA_BAN)) EnableWindow(o(NUT_TRA_BAN), !trong);
}

void CuaSoNhaHang::xuLyBanAn(int id) {
    if (id == NUT_THEM_BAN) {
        int soGhe = (int)soNhap(O_SOGHE, "Số ghế", true);
        string maMoi = dichVu.themBan(soGhe);
        napBanAn();
        thanhCong(L"Đã thêm bàn mới " + rong(maMoi) + L" (" + to_wstring(soGhe) +
                  L" ghế) và sắp xếp theo số ghế tăng dần.");
        return;
    }

    int i = dongChon(BANG_CHINH);
    const vector<Ban>& ds = dichVu.danhSachBan();
    if (i < 0 || i >= (int)ds.size()) throw runtime_error("Hãy chọn một bàn trong danh sách.");
    string maBan = ds[i].maBan;

    if (id == NUT_MO_BAN) {
        dichVu.doiTrangThaiBan(maBan, "CO_NGUOI");
        napBanAn();
        thanhCong(L"Đã mở bàn " + rong(maBan) + L" (Có người).");
    } else if (id == NUT_TRA_BAN) {
        dichVu.doiTrangThaiBan(maBan, "TRONG");
        napBanAn();
        thanhCong(L"Đã trả bàn " + rong(maBan) + L" về trạng thái Trống.");
    }
}
