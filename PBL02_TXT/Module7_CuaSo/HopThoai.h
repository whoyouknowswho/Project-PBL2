#ifndef HOPTHOAI_H
#define HOPTHOAI_H

#include "ChuDe.h"
#include "AnhMon.h"
#include "TienIch.h"
#include "../Module4_QuanLy/DichVuNhaHang.h"
#include <string>

using namespace std;

// Ket qua tra ve sau khi dong hop thoai thao tac du lieu.
struct KetQuaHopThoai {
    bool daThayDoi = false;
    bool daDoiAnh = false;
    wstring thongBao;
};

// Cac hop thoai rieng cho Khach hang, Nhan vien, Thuc don, Nhap kho va Them ban.
KetQuaHopThoai moHopThoaiKhachHang(HWND chu, DichVuNhaHang& dichVu, const BoFont& font, const KhachHang& khach);
KetQuaHopThoai moHopThoaiNhanVien(HWND chu, DichVuNhaHang& dichVu, const BoFont& font, const NhanVien& nv);
KetQuaHopThoai moHopThoaiMon(HWND chu, DichVuNhaHang& dichVu, const BoFont& font, KhoAnh& anh,
                             const Mon* monSua, int loaiMacDinh = 0);
KetQuaHopThoai moHopThoaiNhapKho(HWND chu, DichVuNhaHang& dichVu, const BoFont& font, const Mon& mon);
KetQuaHopThoai moHopThoaiThemBan(HWND chu, DichVuNhaHang& dichVu, const BoFont& font);

#endif
