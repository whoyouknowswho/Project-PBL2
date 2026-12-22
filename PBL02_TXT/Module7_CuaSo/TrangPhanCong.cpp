#include "CuaSo.h"
#include <stdexcept>

using namespace std;

void CuaSoNhaHang::trangPhanCong() {
    bool quanLy = dichVu.laQuanLy();
    int phai = phaiNoiDung(), day = dayNoiDung(), y = BoCuc::Y0;
    int rongForm = quanLy ? 364 : 0;
    int xForm = phai - rongForm;
    int xBang = BoCuc::X0;
    int rongBang = quanLy ? (xForm - BoCuc::KHOANG - xBang) : (phai - xBang);

    themThe({xBang, y, xBang + rongBang, day});
    themDauThe(xBang + 24, y + 20, rongBang - 48, Icon::DON_DAT,
               quanLy ? L"Bảng phân công nhiệm vụ nhân viên" : L"Nhiệm vụ được phân công cho bạn",
               quanLy ? L"Chọn dòng để chỉnh sửa hoặc thêm nhiệm vụ mới bên phải."
                      : L"Danh sách nhiệm vụ quản lý đã phân công theo tài khoản của bạn.");
    nhap(L"", TIM_KIEM, xBang + 24, y + 52, rongBang - 48);
    datGoiY(TIM_KIEM, L"Tìm theo mã nhân viên, tên nhiệm vụ hoặc ngày");
    bang(BANG_CHINH, xBang + 16, y + 132, rongBang - 32, day - y - 148,
         {{L"Mã PC", 86}, {L"Mã NV", 86}, {L"Nhiệm vụ được giao", 300}, {L"Ngày giao", 110}});

    if (quanLy) {
        int x = xForm + 24, w = rongForm - 48;
        themThe({xForm, y, phai, y + 452});
        themDauThe(x, y + 20, w, Icon::NHAN_VIEN, L"Giao / Sửa nhiệm vụ",
                   L"Chọn nhân viên và nhập nội dung công việc.");
        nhap(L"Mã phân công (tự động)", O_MA, x, y + 72, w);
        chiDoc(O_MA);

        vector<wstring> dsTenNV;
        dsMaNvPhanCong.clear();
        for (const NhanVien& nv : dichVu.nhanVien()) {
            dsMaNvPhanCong.push_back(nv.getMa());
            dsTenNV.push_back(rong(nv.getMa() + " - " + nv.getTen() + " (" + nv.getChucVu() + ")"));
        }
        if (dsTenNV.empty()) dsTenNV.push_back(L"(Chưa có nhân viên)");
        chon(L"Nhân viên", O_PC_NV, x, y + 140, w, dsTenNV);
        nhap(L"Ngày phân công (dd/mm/yyyy)", O_PC_NGAY, x, y + 208, w, rong(homNay()));
        nhap(L"Nhiệm vụ", O_PC_NHIEMVU, x, y + 276, w);
        nut(L"Lưu phân công", NUT_LUU, x, y + 354, w - 110, KieuNut::Chinh, Icon::LUU);
        nut(L"Xóa", NUT_XOA, x + w - 98, y + 354, 98, KieuNut::NguyHiem, Icon::XOA);
        nut(L"Thêm nhiệm vụ mới", NUT_MOI, x, y + 402, w, KieuNut::Phu, Icon::THEM);
        EnableWindow(o(NUT_XOA), !maDangSua.empty());
    }
    napPhanCong();
}

void CuaSoNhaHang::napPhanCong() {
    bool cu = dangVeBang;
    dangVeBang = true;
    ListView_DeleteAllItems(o(BANG_CHINH));
    phanCongHienThi.clear();
    wstring tk = chu(TIM_KIEM);
    for (const PhanCong& pc : dichVu.danhSachPhanCong()) {
        if (!khopTuKhoa(pc.maPhanCong + " " + pc.maNhanVien + " " + pc.nhiemVu + " " + pc.ngayPhanCong, tk))
            continue;
        int idx = static_cast<int>(phanCongHienThi.size());
        phanCongHienThi.push_back(pc);
        dongBang(BANG_CHINH, {rong(pc.maPhanCong), rong(pc.maNhanVien), rong(pc.nhiemVu), rong(pc.ngayPhanCong)}, idx);
    }
    dangVeBang = cu;
    thanhCong(L"Hiển thị " + to_wstring(phanCongHienThi.size()) + L" mục phân công nhiệm vụ.");
}

void CuaSoNhaHang::chonPhanCong() {
    if (!dichVu.laQuanLy()) return;
    int i = dongChon(BANG_CHINH);
    if (i < 0 || static_cast<size_t>(i) >= phanCongHienThi.size()) return;
    const PhanCong& pc = phanCongHienThi[i];
    maDangSua = pc.maPhanCong;
    gan(O_MA, rong(pc.maPhanCong));
    gan(O_PC_NHIEMVU, rong(pc.nhiemVu));
    gan(O_PC_NGAY, rong(pc.ngayPhanCong));
    for (size_t k = 0; k < dsMaNvPhanCong.size(); ++k) {
        if (dsMaNvPhanCong[k] == pc.maNhanVien) {
            chonMuc(O_PC_NV, static_cast<int>(k));
            break;
        }
    }
    EnableWindow(o(NUT_XOA), TRUE);
}
