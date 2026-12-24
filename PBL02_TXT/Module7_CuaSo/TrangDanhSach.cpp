#include "CuaSo.h"
#include <algorithm>
#include <stdexcept>

using namespace std;

// Trang Khach hang / Nhan vien toan chieu rong; mo cua so hop thoai rieng khi Xem/Sua.
void CuaSoNhaHang::trangDanhSach() {
    bool khach = trangHienTai == KHACH_HANG;
    bool quanLy = dichVu.laQuanLy();
    int x = BoCuc::X0, y = BoCuc::Y0, phai = phaiNoiDung(), day = dayNoiDung();
    int rongThe = phai - x;

    themThe({x, y, phai, day});

    int xNut = phai - 24;
    if (quanLy) {
        xNut -= 98;
        nut(L"Xóa", NUT_XOA, xNut, y + 20, 98, KieuNut::NguyHiem, Icon::XOA);
        xNut -= 12;
    }
    xNut -= 146;
    nut(L"Xem / Sửa", NUT_SUA, xNut, y + 20, 146, KieuNut::Chinh, Icon::HO_SO);

    themDauThe(x + 24, y + 20, xNut - x - 36, khach ? Icon::KHACH : Icon::NHAN_VIEN,
               khach ? L"Danh sách khách hàng" : L"Danh sách nhân viên",
               khach ? L"Nhấp đúp hoặc chọn dòng rồi nhấn Xem / Sửa. Thêm khách mới tại mục Tạo tài khoản."
                     : L"Nhấp đúp hoặc chọn dòng để xem, chấm công, tính lương hoặc xóa nhân viên.");

    nhap(L"", TIM_KIEM, x + 24, y + 54, rongThe - 48);
    datGoiY(TIM_KIEM, khach ? L"Tìm theo mã, họ tên, số điện thoại hoặc email"
                            : L"Tìm theo mã, họ tên, số điện thoại hoặc chức vụ");

    vector<pair<wstring, int>> cot;
    if (khach) {
        cot = {{L"Mã KH", 88}, {L"Họ và tên", 180}, {L"Điện thoại", 118}, {L"Email", 210},
               {L"Giới tính", 86}, {L"Điểm", 74}, {L"Hạng VIP", 116}};
    } else {
        cot = {{L"Mã NV", 82}, {L"Họ và tên", 174}, {L"Điện thoại", 116}, {L"Chức vụ", 118},
               {L"Lương CB", 118}, {L"Công", 58}, {L"Nghỉ", 58}, {L"Tổng lương", 136}};
    }
    bang(BANG_CHINH, x + 16, y + 134, rongThe - 32, day - y - 150, cot, khach ? 6 : -1);
    if (khach) {
        canCot(BANG_CHINH, 4, LVCFMT_CENTER);
        canCot(BANG_CHINH, 5, LVCFMT_RIGHT);
    } else {
        canCot(BANG_CHINH, 4, LVCFMT_RIGHT);
        canCot(BANG_CHINH, 5, LVCFMT_CENTER);
        canCot(BANG_CHINH, 6, LVCFMT_CENTER);
        canCot(BANG_CHINH, 7, LVCFMT_RIGHT);
    }

    EnableWindow(o(NUT_SUA), FALSE);
    if (o(NUT_XOA)) EnableWindow(o(NUT_XOA), FALSE);
}

void CuaSoNhaHang::napBang() {
    if (trangHienTai == THUC_DON) { napThucDonAnh(); return; }
    bool cu = dangVeBang;
    dangVeBang = true;
    ListView_DeleteAllItems(o(BANG_CHINH));
    maDangSua.clear();
    wstring tuKhoa = chu(TIM_KIEM);
    if (trangHienTai == KHACH_HANG) {
        const vector<KhachHang>& ds = dichVu.khachHang();
        for (size_t i = 0; i < ds.size(); i++) {
            const KhachHang& k = ds[i];
            if (!khopTuKhoa(k.getMa() + " " + k.getTen() + " " + k.getSoDienThoai() + " " + k.getEmail(), tuKhoa))
                continue;
            dongBang(BANG_CHINH, {rong(k.getMa()), rong(k.getTen()), rong(k.getSoDienThoai()), rong(k.getEmail()),
                                  tenGioiTinh(k.getGioiTinh()), so(k.getDiemTichLuy()), tenHangVip(k.getHangVip())},
                     static_cast<int>(i));
        }
    } else if (trangHienTai == NHAN_VIEN) {
        const vector<NhanVien>& ds = dichVu.nhanVien();
        for (size_t i = 0; i < ds.size(); i++) {
            const NhanVien& n = ds[i];
            if (!khopTuKhoa(n.getMa() + " " + n.getTen() + " " + n.getSoDienThoai() + " " + n.getChucVu(), tuKhoa))
                continue;
            dongBang(BANG_CHINH, {rong(n.getMa()), rong(n.getTen()), rong(n.getSoDienThoai()), rong(n.getChucVu()),
                                  tien(n.getLuongCoBan()), so(n.getSoNgayCong()), so(n.getSoNgayNghi()),
                                  tien(n.tinhLuong())},
                     static_cast<int>(i));
        }
    }
    if (o(NUT_SUA)) EnableWindow(o(NUT_SUA), FALSE);
    if (o(NUT_XOA)) EnableWindow(o(NUT_XOA), FALSE);
    dangVeBang = cu;
    thanhCong(L"Có " + to_wstring(ListView_GetItemCount(o(BANG_CHINH))) +
              L" kết quả · Nhấp đúp dòng hoặc bấm Xem / Sửa để mở cửa sổ thông tin.");
}

void CuaSoNhaHang::chonDong() {
    int viTri = trangHienTai == THUC_DON ? monThucDonDaChon() : dongChon(BANG_CHINH);
    if (viTri < 0) return;

    if (trangHienTai == KHACH_HANG) {
        maDangSua = dichVu.khachHang().at(viTri).getMa();
        if (o(NUT_SUA)) EnableWindow(o(NUT_SUA), TRUE);
        if (o(NUT_XOA)) EnableWindow(o(NUT_XOA), dichVu.laQuanLy());
    } else if (trangHienTai == NHAN_VIEN) {
        maDangSua = dichVu.nhanVien().at(viTri).getMa();
        if (o(NUT_SUA)) EnableWindow(o(NUT_SUA), TRUE);
        if (o(NUT_XOA)) EnableWindow(o(NUT_XOA), TRUE);
    } else if (trangHienTai == THUC_DON) {
        maDangSua = dichVu.thucDon().at(viTri)->getMa();
        if (o(NUT_SUA)) EnableWindow(o(NUT_SUA), TRUE);
        if (o(NUT_NHAPKHO)) EnableWindow(o(NUT_NHAPKHO), dichVu.laQuanLy());
        if (o(NUT_XOA)) EnableWindow(o(NUT_XOA), dichVu.laQuanLy());
    } else if (trangHienTai == BAN_AN) {
        chonBanAn();
    } else if (trangHienTai == DON_DAT) {
        chiTietDonDat();
    } else if (trangHienTai == BAO_CAO || trangHienTai == HOA_DON_CUA_TOI || trangHienTai == HOA_DON_NHAN_VIEN) {
        EnableWindow(o(NUT_HOADON), TRUE);
    }
}

void CuaSoNhaHang::moChiTiet() {
    KetQuaHopThoai kq;
    if (trangHienTai == KHACH_HANG) {
        int i = dongChon(BANG_CHINH);
        if (i < 0 || static_cast<size_t>(i) >= dichVu.khachHang().size())
            throw runtime_error("Hãy chọn một khách hàng trong danh sách.");
        kq = moHopThoaiKhachHang(cuaSo, dichVu, font, dichVu.khachHang().at(i));
    } else if (trangHienTai == NHAN_VIEN) {
        int i = dongChon(BANG_CHINH);
        if (i < 0 || static_cast<size_t>(i) >= dichVu.nhanVien().size())
            throw runtime_error("Hãy chọn một nhân viên trong danh sách.");
        kq = moHopThoaiNhanVien(cuaSo, dichVu, font, dichVu.nhanVien().at(i));
    } else if (trangHienTai == THUC_DON) {
        int i = monThucDonDaChon();
        if (i < 0 || static_cast<size_t>(i) >= dichVu.thucDon().size())
            throw runtime_error("Hãy chọn một món trong thực đơn.");
        kq = moHopThoaiMon(cuaSo, dichVu, font, anh, dichVu.thucDon().at(i).get(), nhomThucDon);
    } else {
        return;
    }

    if (kq.daThayDoi) {
        if (kq.daDoiAnh) anh.xoaDemRieng();
        napBang();
        if (!kq.thongBao.empty()) thanhCong(kq.thongBao);
    }
}

void CuaSoNhaHang::moThemMoi() {
    KetQuaHopThoai kq;
    if (trangHienTai == THUC_DON) {
        kq = moHopThoaiMon(cuaSo, dichVu, font, anh, nullptr, nhomThucDon);
    } else {
        return;
    }

    if (kq.daThayDoi) {
        if (kq.daDoiAnh) anh.xoaDemRieng();
        napBang();
        if (!kq.thongBao.empty()) thanhCong(kq.thongBao);
    }
}

void CuaSoNhaHang::xoaBanGhi() {
    if (maDangSua.empty()) throw runtime_error("Chọn một dòng trong bảng trước khi xóa.");
    if (!xacNhan(L"Xóa bản ghi " + rong(maDangSua) + L"? Thao tác này không thể hoàn tác.")) return;
    string ma = maDangSua;
    if (trangHienTai == KHACH_HANG) dichVu.xoaKhachHang(ma);
    if (trangHienTai == NHAN_VIEN) dichVu.xoaNhanVien(ma);
    if (trangHienTai == THUC_DON) dichVu.xoaMon(ma);
    maDangSua.clear();
    napBang();
    thanhCong(L"Đã xóa bản ghi " + rong(ma) + L".");
}
