#include "CuaSo.h"
#include <algorithm>
#include <stdexcept>

using namespace std;

void CuaSoNhaHang::capNhatHienMatKhau() {
    wchar_t kyTu = daDanhDau(NUT_HIEN_MK) ? 0 : L'*';
    for (int id : {O_OLDPASS, O_PASS, O_CONFIRM}) {
        if (HWND e = o(id)) {
            SendMessageW(e, EM_SETPASSWORDCHAR, static_cast<WPARAM>(kyTu), 0);
            InvalidateRect(e, nullptr, TRUE);
        }
    }
}

void CuaSoNhaHang::trangTaiKhoan() {
    int rongTrai = min(560, phaiNoiDung() - BoCuc::X0);
    int xCard = BoCuc::X0 + max(0, (phaiNoiDung() - BoCuc::X0 - rongTrai) / 2);
    int x = xCard + 24, w = rongTrai - 48, y = BoCuc::Y0;
    int nua = (w - 16) / 2;
    int caoThe = vaiTroTao == 1 ? 456 : 566;
    themThe({xCard, y, xCard + rongTrai, y + caoThe});
    themDauThe(x, y + 20, w, Icon::TAI_KHOAN, L"Cấp tài khoản mới",
               L"Mã nhân viên (NV...) và mã khách hàng (KH...) được tạo tự động.");
    nhap(L"Tên đăng nhập", O_USER, x, y + 74, nua);
    chon(L"Vai trò", O_ROLE, x + nua + 16, y + 74, w - nua - 16, {L"Nhân viên", L"Quản lý", L"Khách hàng"});
    chonMuc(O_ROLE, vaiTroTao);
    nhap(L"Mật khẩu", O_PASS, x, y + 144, nua, L"", true);
    nhap(L"Nhập lại mật khẩu", O_CONFIRM, x + nua + 16, y + 144, w - nua - 16, L"", true);
    danhDau(L"Hiện mật khẩu", NUT_HIEN_MK, x, y + 214, 180, false);

    if (vaiTroTao == 0) {
        nhap(L"Họ và tên nhân viên", O_TEN, x, y + 250, w);
        nhap(L"Số điện thoại (10 số, đầu 0)", O_SDT, x, y + 320, nua);
        chon(L"Giới tính", O_GIOITINH, x + nua + 16, y + 320, w - nua - 16, {L"Nam", L"Nữ", L"Khác"});
        int ba = (w - 24) / 3;
        nhap(L"Chức vụ", O_CHUCVU, x, y + 390, ba);
        nhap(L"Lương cơ bản (đ)", O_LUONG, x + ba + 12, y + 390, ba, L"0");
        nhap(L"Phụ cấp (đ)", O_PHUCAP, x + 2 * (ba + 12), y + 390, w - 2 * (ba + 12), L"0");
        nut(L"Tạo tài khoản & hồ sơ nhân viên", NUT_TAOTAIKHOAN, x, y + 472, w, KieuNut::Chinh, Icon::TAI_KHOAN, 44);
        nhan(L"Mã nhân viên sẽ được cấp tự động (NV0001, NV0002...).", x, y + 526, w);
    } else if (vaiTroTao == 2) {
        nhap(L"Họ và tên khách hàng", O_TEN, x, y + 250, w);
        nhap(L"Số điện thoại (10 số, đầu 0)", O_SDT, x, y + 320, nua);
        chon(L"Giới tính", O_GIOITINH, x + nua + 16, y + 320, w - nua - 16, {L"Nam", L"Nữ", L"Khác"});
        nhap(L"Email", O_EMAIL, x, y + 390, w);
        nut(L"Tạo tài khoản & hồ sơ khách hàng", NUT_TAOTAIKHOAN, x, y + 472, w, KieuNut::Chinh, Icon::TAI_KHOAN, 44);
        nhan(L"Mã khách hàng sẽ được cấp tự động (KH0001, KH0002...).", x, y + 526, w);
    } else {
        nut(L"Tạo tài khoản quản lý", NUT_TAOTAIKHOAN, x, y + 266, w, KieuNut::Chinh, Icon::TAI_KHOAN, 44);
        nhan(L"Tài khoản quản lý không cần tạo hồ sơ nhân viên hay khách hàng.", x, y + 322, w);
    }
}

void CuaSoNhaHang::trangMatKhau() {
    int rongCard = min(560, phaiNoiDung() - BoCuc::X0);
    int xCard = BoCuc::X0 + max(0, (phaiNoiDung() - BoCuc::X0 - rongCard) / 2);
    int x = xCard + 28, w = rongCard - 56, y = BoCuc::Y0 + 16;
    themThe({xCard, y, xCard + rongCard, y + 482});
    themDauThe(x, y + 24, w, Icon::MAT_KHAU, L"Bảo vệ tài khoản của bạn", L"Nhập đúng mật khẩu hiện tại để đổi.");
    nhap(L"Mật khẩu hiện tại", O_OLDPASS, x, y + 88, w, L"", true);
    nhap(L"Mật khẩu mới", O_PASS, x, y + 164, w, L"", true);
    nhap(L"Nhập lại mật khẩu mới", O_CONFIRM, x, y + 240, w, L"", true);
    danhDau(L"Hiện mật khẩu", NUT_HIEN_MK, x, y + 314, 180, false);
    nut(L"Cập nhật mật khẩu", NUT_DOIMATKHAU, x, y + 362, w, KieuNut::Chinh, Icon::LUU, 44);
    nhan(L"Mật khẩu mới có hiệu lực ngay cho lần đăng nhập tiếp theo.", x, y + 422, w);
}

void CuaSoNhaHang::trangHoSoKhachHang() {
    themThe({BoCuc::X0, BoCuc::Y0, phaiNoiDung(), BoCuc::Y0 + 490});
}

void CuaSoNhaHang::veHoSoKhachHang(HDC dc) {
    const KhachHang& k = dichVu.hoSoCuaToi();
    int trai = BoCuc::X0 + 28, phai = phaiNoiDung() - 28, y = BoCuc::Y0;
    wstring ten = rong(k.getTen());
    wstring chuDau = ten.empty() ? L"?" : ten.substr(0, 1);
    CharUpperBuffW(&chuDau[0], 1);
    veVongTron(dc, trai + 30, y + 58, 30, Mau::CHINH);
    veChu(dc, chuDau, {trai, y + 28, trai + 60, y + 88}, font.tieuDe, RGB(255,255,255), DT_CENTER);
    veChu(dc, ten, {trai + 76, y + 28, phai, y + 62}, font.tieuDe, Mau::CHU);
    wstring hang = tenHangVip(k.getHangVip());
    COLORREF nen, mau;
    mauHuyHieu(hang, nen, mau);
    wstring nhanHang = L"Hạng " + hang;
    int rongHang = doRongHuyHieu(dc, nhanHang, font.nhoDam);
    veHuyHieu(dc, nhanHang, {trai + 76, y + 66, trai + 76 + rongHang, y + 90}, nen, mau, font.nhoDam);
    veChu(dc, L"Mã khách hàng: " + rong(k.getMa()), {trai + 88 + rongHang, y + 66, phai, y + 90}, font.nho, Mau::CHU_MO);
    RECT ke = {trai, y + 112, phai, y + 113};
    toNen(dc, ke, Mau::VIEN);

    wstring email = rong(k.getEmail());
    const pair<wstring, wstring> truong[8] = {
        {L"Mã khách hàng", rong(k.getMa())}, {L"Điểm tích lũy", so(k.getDiemTichLuy())},
        {L"Họ và tên", ten}, {L"Hạng thành viên", hang},
        {L"Điện thoại", rong(k.getSoDienThoai())}, {L"Ưu đãi giảm giá", so(k.getPhanTramGiam()) + L"%"},
        {L"Giới tính", tenGioiTinh(k.getGioiTinh())}, {L"Email", email.empty() ? L"—" : email}};
    int cot = (phai - trai - 24) / 2;
    for (int i = 0; i < 8; i++) {
        int x = trai + (i % 2) * (cot + 24), dinh = y + 132 + (i / 2) * 76;
        veChu(dc, truong[i].first, {x, dinh, x + cot, dinh + 20}, font.nhoDam, Mau::CHU_MO);
        RECT o = {x, dinh + 24, x + cot, dinh + 64};
        veHinhBoGoc(dc, o, 10, Mau::O_CHI_DOC, Mau::VIEN);
        veChu(dc, truong[i].second, {o.left + 14, o.top, o.right - 12, o.bottom}, font.thuong, Mau::CHU);
    }
    veIcon(dc, Icon::THONG_TIN, {trai, y + 442, trai + 18, y + 464}, font.icon, Mau::CHINH);
    veChu(dc, L"Liên hệ nhân viên nếu cần cập nhật thông tin.", {trai + 26, y + 442, phai, y + 464}, font.nho, Mau::CHU_MO);
}

void CuaSoNhaHang::trangLichSuKhachHang() {
    const KhachHang& k = dichVu.hoSoCuaToi();
    int x = BoCuc::X0, y = BoCuc::Y0, phai = phaiNoiDung(), day = dayNoiDung();
    themThe({x, y, phai, day});
    nut(L"Xem hóa đơn đã chọn", NUT_HOADON, phai - 24 - 230, y + 18, 230, KieuNut::Chinh, Icon::HOA_DON);
    themDauThe(x + 24, y + 18, phai - x - 48 - 242, Icon::HOA_DON, L"Khách hàng: " + rong(k.getMa() + " - " + k.getTen()),
               L"Chọn hóa đơn rồi nhấn Xem, hoặc nhấp đúp vào dòng.");
    bang(BANG_CHINH, x + 12, y + 72, phai - x - 24, day - y - 84,
         {{L"Mã hóa đơn", 280}, {L"Ngày lập", 150}, {L"Số loại món", 130}, {L"Thanh toán", 180}});
    canCot(BANG_CHINH, 2, LVCFMT_CENTER);
    canCot(BANG_CHINH, 3, LVCFMT_RIGHT);
    hoaDonBaoCao = dichVu.hoaDonCuaToi();
    reverse(hoaDonBaoCao.begin(), hoaDonBaoCao.end());
    for (size_t i = 0; i < hoaDonBaoCao.size(); i++) {
        const HoaDon& h = hoaDonBaoCao[i];
        dongBang(BANG_CHINH, {rong(h.getMa()), rong(h.getNgayLap()), to_wstring(h.getGioHang().size()), tien(h.tongTien())},
                 static_cast<int>(i));
    }
    EnableWindow(o(NUT_HOADON), !hoaDonBaoCao.empty());
    thanhCong(L"Có " + to_wstring(hoaDonBaoCao.size()) + L" hóa đơn thuộc tài khoản của bạn.");
}

void CuaSoNhaHang::trangLichSuNhanVien() {
    int x = BoCuc::X0, y = BoCuc::Y0, phai = phaiNoiDung(), day = dayNoiDung();
    themThe({x, y, phai, day});
    nut(L"Xem hóa đơn đã chọn", NUT_HOADON, phai - 24 - 230, y + 18, 230, KieuNut::Chinh, Icon::HOA_DON);
    themDauThe(x + 24, y + 18, phai - x - 48 - 242, Icon::HOA_DON,
               L"Hóa đơn do bạn lập · " + rong(nhanVienDaChon()),
               L"Mới nhất ở đầu · Chọn hóa đơn rồi nhấn Xem, hoặc nhấp đúp vào dòng.");
    bang(BANG_CHINH, x + 12, y + 72, phai - x - 24, day - y - 84,
         {{L"Mã hóa đơn", 240}, {L"Ngày lập", 130}, {L"Khách hàng", 130}, {L"Bàn", 100}, {L"Thanh toán", 160}});
    canCot(BANG_CHINH, 4, LVCFMT_RIGHT);
    hoaDonBaoCao = dichVu.hoaDonCuaNhanVien();
    reverse(hoaDonBaoCao.begin(), hoaDonBaoCao.end());
    for (size_t i = 0; i < hoaDonBaoCao.size(); i++) {
        const HoaDon& h = hoaDonBaoCao[i];
        wstring kh = h.getMaKhachHang().empty() ? L"Khách lẻ" : rong(h.getMaKhachHang());
        wstring ban = h.getMaBan().empty() ? L"Mang về" : rong(h.getMaBan());
        dongBang(BANG_CHINH, {rong(h.getMa()), rong(h.getNgayLap()), kh, ban, tien(h.tongTien())},
                 static_cast<int>(i));
    }
    EnableWindow(o(NUT_HOADON), !hoaDonBaoCao.empty());
    thanhCong(L"Có " + to_wstring(hoaDonBaoCao.size()) + L" hóa đơn do bạn lập.");
}

string CuaSoNhaHang::vaiTroDuocChon() const {
    int vaiTro = luaChon(O_ROLE);
    if (vaiTro == 0) return "NHANVIEN";
    if (vaiTro == 1) return "QUANLY";
    if (vaiTro == 2) return "KHACHHANG";
    throw runtime_error("Hãy chọn vai trò tài khoản.");
}
