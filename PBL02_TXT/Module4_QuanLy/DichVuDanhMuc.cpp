#include "DichVuNhaHang.h"
#include "DichVuTienIch.h"
#include "../Module0_CTDL/SapXepNhanh.h"
#include "../Module2_ThucDon/MonAn.h"
#include "../Module2_ThucDon/NuocUong.h"

#include <cmath>
#include <stdexcept>

using namespace std;
using namespace DichVuTienIch;

// ==================== 1. Quản lý Khách hàng & Nhân viên ====================

const vector<KhachHang>& DichVuNhaHang::khachHang() const {
    yeuCauNhanSu();
    return duLieu.dsKhachHang;
}

const vector<NhanVien>& DichVuNhaHang::nhanVien() const {
    yeuCauQuanLy();
    return duLieu.dsNhanVien;
}

void DichVuNhaHang::luuKhachHang(const KhachHang& khach, bool themMoi) {
    yeuCauNhanSu();
    kiemTraChuoi(khach.getMa(), "Mã khách hàng", true);

    KhachHang* banCu = duLieu.timKhach(khach.getMa());
    if (themMoi && banCu != nullptr) throw runtime_error("Mã khách hàng đã tồn tại.");
    if (!themMoi && banCu == nullptr) throw runtime_error("Không tìm thấy khách hàng cần sửa.");

    if (!laQuanLy()) {
        if (banCu != nullptr && khach.getDiemTichLuy() != banCu->getDiemTichLuy()) {
            throw runtime_error("Chỉ quản lý mới được điều chỉnh điểm tích lũy.");
        }
        if (banCu == nullptr && khach.getDiemTichLuy() != 0) {
            throw runtime_error("Chỉ quản lý mới được gán điểm khởi tạo khác 0.");
        }
    }

    bool coDoiSdt = (banCu == nullptr) || (banCu->getSoDienThoai() != catKhoang(khach.getSoDienThoai()));
    KhachHang hoSoSach = chuanHoaKhach(khach, duLieu.dsKhachHang, khach.getMa(), coDoiSdt);

    if (banCu != nullptr) {
        *banCu = hoSoSach;
    } else {
        duLieu.dsKhachHang.push_back(hoSoSach);
        duLieu.chiMucKhachHang.chen(hoSoSach.getMa(), duLieu.dsKhachHang.size() - 1);
    }
    luuThayDoi();
}

void DichVuNhaHang::luuNhanVien(const NhanVien& nv, bool themMoi) {
    yeuCauQuanLy();
    kiemTraChuoi(nv.getMa(), "Mã nhân viên", true);

    NhanVien* banCu = duLieu.timNhanVien(nv.getMa());
    if (themMoi && banCu != nullptr) throw runtime_error("Mã nhân viên đã tồn tại.");
    if (!themMoi && banCu == nullptr) throw runtime_error("Không tìm thấy nhân viên cần sửa.");

    bool coDoiSdt = (banCu == nullptr) || (banCu->getSoDienThoai() != catKhoang(nv.getSoDienThoai()));
    NhanVien hoSoSach = chuanHoaNhanVien(nv, duLieu.dsNhanVien, nv.getMa(), coDoiSdt);

    if (banCu != nullptr) {
        *banCu = hoSoSach;
    } else {
        duLieu.dsNhanVien.push_back(hoSoSach);
        duLieu.chiMucNhanVien.chen(hoSoSach.getMa(), duLieu.dsNhanVien.size() - 1);
    }
    luuThayDoi();
}

void DichVuNhaHang::xoaKhachHang(const string& ma) {
    yeuCauQuanLy();
    for (int i = 0; i < (int)duLieu.dsHoaDon.size(); i++) {
        if (duLieu.dsHoaDon[i].getMaKhachHang() == ma) {
            throw runtime_error("Không thể xóa khách hàng đã có lịch sử hóa đơn.");
        }
    }
    for (int i = 0; i < (int)cacDonDat.size(); i++) {
        if (cacDonDat[i].duTinh.getMaKhachHang() == ma) {
            throw runtime_error("Không thể xóa khách hàng đã có đơn đặt món.");
        }
    }

    bool daXoa = false;
    for (int i = 0; i < (int)duLieu.dsKhachHang.size(); i++) {
        if (duLieu.dsKhachHang[i].getMa() == ma) {
            duLieu.dsKhachHang.erase(duLieu.dsKhachHang.begin() + i);
            daXoa = true;
            break;
        }
    }
    if (!daXoa) throw runtime_error("Không tìm thấy khách hàng.");

    duLieu.capNhatChiMucKhach();
    xoaTaiKhoanLienKet("KHACHHANG", ma);
    luuThayDoi(true);
}

void DichVuNhaHang::xoaNhanVien(const string& ma) {
    yeuCauQuanLy();
    for (int i = 0; i < (int)duLieu.dsHoaDon.size(); i++) {
        if (duLieu.dsHoaDon[i].getMaNhanVien() == ma) {
            throw runtime_error("Không thể xóa nhân viên đã lập hóa đơn.");
        }
    }

    bool daXoa = false;
    for (int i = 0; i < (int)duLieu.dsNhanVien.size(); i++) {
        if (duLieu.dsNhanVien[i].getMa() == ma) {
            duLieu.dsNhanVien.erase(duLieu.dsNhanVien.begin() + i);
            daXoa = true;
            break;
        }
    }
    if (!daXoa) throw runtime_error("Không tìm thấy nhân viên.");

    duLieu.capNhatChiMucNhanVien();
    xoaTaiKhoanLienKet("NHANVIEN", ma);
    luuThayDoi(true);
}

// ==================== 2. Quản lý Thực đơn & Tồn kho ====================

const vector<unique_ptr<Mon>>& DichVuNhaHang::thucDon() const {
    yeuCauDangNhap();
    return duLieu.dsMon;
}

string DichVuNhaHang::maMonMoi(const string& loai) const {
    string tienTo = "MA";
    if (loai == "Nuoc uong" || loai == "NUOC") tienTo = "NU";

    for (int stt = 1; ; stt++) {
        string ma = ghepMa(tienTo, stt);
        bool trung = false;
        for (int i = 0; i < (int)duLieu.dsMon.size(); i++) {
            if (duLieu.dsMon[i]->getMa() == ma) {
                trung = true;
                break;
            }
        }
        if (!trung) return ma;
    }
}

string DichVuNhaHang::luuMon(const DuLieuMon& mon, bool themMoi) {
    yeuCauQuanLy();

    string maLuu = mon.ma;
    if (themMoi) maLuu = maMonMoi(mon.loai);
    string tenMon = catKhoang(mon.ten);

    kiemTraChuoi(maLuu, "Mã món", true);
    kiemTraChuoi(tenMon, "Tên món");
    if (demKyTuUtf8(tenMon) < 2 || demKyTuUtf8(tenMon) > 100) {
        throw runtime_error("Tên món cần từ 2 đến 100 ký tự.");
    }
    kiemTraKhoang(mon.gia, GIA_MON_TOI_THIEU, GIA_MON_TOI_DA, "Giá", "1.000 đến 10.000.000 đ");
    if (floor(mon.gia) != mon.gia) throw runtime_error("Giá phải là số nguyên.");
    kiemTraKhoang(mon.tonKho, 0, TON_KHO_TOI_DA, "Tồn kho", "0 đến 100.000");
    if ((int)mon.hinhAnh.size() > 500) throw runtime_error("Đường dẫn hình ảnh quá dài.");
    if (mon.loai != "Mon an" && mon.loai != "Nuoc uong") throw runtime_error("Loại món không hợp lệ.");

    // Kiểm tra trùng tên trong cùng nhóm món
    for (int i = 0; i < (int)duLieu.dsMon.size(); i++) {
        Mon* khac = duLieu.dsMon[i].get();
        if (khac->getMa() != maLuu && khac->getLoai() == mon.loai &&
            doiChuThuong(catKhoang(khac->getTen())) == doiChuThuong(tenMon)) {
            throw runtime_error("Tên món đã có trong thực đơn (" + khac->getMa() + ").");
        }
    }

    bool laMonAn = (mon.loai == "Mon an");
    string moTaKem = laMonAn ? catKhoang(mon.monKem) : catKhoang(mon.toppingKem);
    if (moTaKem.empty()) moTaKem = "Không";
    string tenTruong = laMonAn ? "Món ăn kèm" : "Topping kèm";
    kiemTraChuoi(moTaKem, tenTruong);
    if (demKyTuUtf8(moTaKem) < 2 || demKyTuUtf8(moTaKem) > 60) {
        throw runtime_error(tenTruong + " cần từ 2 đến 60 ký tự.");
    }

    // Tạo đối tượng MonAn hoặc NuocUong (đa hình OOP)
    unique_ptr<Mon> monMoi;
    if (laMonAn) {
        monMoi.reset(new MonAn(maLuu, tenMon, mon.gia, mon.tonKho, moTaKem, mon.monChay));
    } else {
        monMoi.reset(new NuocUong(maLuu, tenMon, mon.gia, mon.tonKho, moTaKem, mon.coCon));
    }
    monMoi->setHinhAnh(LuuTru::luuAnhMon(mon.hinhAnh));

    // Nếu sửa món đã có
    for (int i = 0; i < (int)duLieu.dsMon.size(); i++) {
        if (duLieu.dsMon[i]->getMa() == maLuu) {
            if (themMoi) throw runtime_error("Mã món đã tồn tại.");
            if (duLieu.dsMon[i]->getLoai() != mon.loai) throw runtime_error("Không thể đổi loại của món đã tạo.");
            int dangGiu = soLuongDangGiu(maLuu);
            if (mon.tonKho < dangGiu) {
                throw runtime_error("Tồn kho không được nhỏ hơn số lượng đang giữ (" + to_string(dangGiu) + ").");
            }
            duLieu.dsMon[i] = move(monMoi);
            luuThayDoi();
            return maLuu;
        }
    }
    if (!themMoi) throw runtime_error("Không tìm thấy món cần sửa.");

    duLieu.dsMon.push_back(move(monMoi));
    duLieu.chiMucMon.chen(maLuu, duLieu.dsMon.size() - 1);
    luuThayDoi();
    return maLuu;
}

void DichVuNhaHang::xoaMon(const string& ma) {
    yeuCauQuanLy();
    if (soLuongDangGiu(ma) > 0) throw runtime_error("Không thể xóa món đang có trong đơn chờ.");

    for (int i = 0; i < (int)duLieu.dsHoaDon.size(); i++) {
        const vector<ChiTietHoaDon>& gio = duLieu.dsHoaDon[i].getGioHang();
        for (int j = 0; j < (int)gio.size(); j++) {
            if (gio[j].maMon == ma) {
                throw runtime_error("Không thể xóa món đã phát sinh hóa đơn. Hãy đặt tồn kho về 0.");
            }
        }
    }
    for (int i = 0; i < (int)cacDonDat.size(); i++) {
        const vector<YeuCauMon>& cacMon = cacDonDat[i].cacMon;
        for (int j = 0; j < (int)cacMon.size(); j++) {
            if (cacMon[j].maMon == ma) {
                throw runtime_error("Không thể xóa món đã phát sinh đơn đặt. Hãy đặt tồn kho về 0.");
            }
        }
    }

    bool daXoa = false;
    for (int i = 0; i < (int)duLieu.dsMon.size(); i++) {
        if (duLieu.dsMon[i]->getMa() == ma) {
            duLieu.dsMon.erase(duLieu.dsMon.begin() + i);
            daXoa = true;
            break;
        }
    }
    if (!daXoa) throw runtime_error("Không tìm thấy món.");

    duLieu.capNhatChiMucMon();
    luuThayDoi();
}

void DichVuNhaHang::nhapKho(const string& ma, int soLuong) {
    yeuCauQuanLy();
    Mon* mon = duLieu.timMon(ma);
    if (mon == nullptr) throw runtime_error("Chọn món cần nhập kho.");
    if (soLuong < 1 || soLuong > TON_KHO_TOI_DA - mon->getTonKho()) {
        throw runtime_error("Số lượng nhập phải từ 1 và tổng tồn kho không vượt 100.000.");
    }
    mon->congTonKho(soLuong);
    luuThayDoi();
}

// ==================== 3. Danh sách bàn ăn ====================

const vector<Ban>& DichVuNhaHang::danhSachBan() const {
    yeuCauDangNhap();
    return duLieu.dsBan;
}

// Thêm bàn mới (chỉ quản lý): chọn số ghế, tự cấp mã bàn và sắp xếp theo số ghế tăng dần
string DichVuNhaHang::themBan(int soGhe) {
    yeuCauQuanLy();
    kiemTraKhoang(soGhe, 1, 30, "Số ghế", "1 đến 30 ghế");

    int stt = 1;
    string maMoi;
    while (true) {
        maMoi = ghepMa("B", stt, 2);
        if (duLieu.timBan(maMoi) == nullptr) break;
        stt++;
    }

    string tenMoi = "Bàn " + ghepMa("", stt, 2);
    Ban banMoi = {maMoi, tenMoi, soGhe, "TRONG"};
    duLieu.dsBan.push_back(banMoi);

    // Sắp xếp lại danh sách bàn theo số ghế tăng dần bằng QuickSort
    quickSort(duLieu.dsBan, SoSanhBanTangDan());
    duLieu.capNhatChiMucBan();
    luuThayDoi();
    return maMoi;
}

// Đổi trạng thái bàn giữa TRONG và CO_NGUOI
void DichVuNhaHang::doiTrangThaiBan(const string& maBan, const string& trangThaiMoi) {
    yeuCauNhanVien();
    if (trangThaiMoi != "TRONG" && trangThaiMoi != "CO_NGUOI") {
        throw runtime_error("Trạng thái bàn không hợp lệ.");
    }
    Ban* ban = duLieu.timBan(maBan);
    if (ban == nullptr) throw runtime_error("Không tìm thấy bàn ăn.");
    if (trangThaiMoi == "TRONG" && coDonChoTheoBan(maBan)) {
        throw runtime_error("Bàn đang có đơn đặt chờ xử lý. Hãy thanh toán hoặc hủy đơn trước khi trả bàn.");
    }
    ban->trangThai = trangThaiMoi;
    luuThayDoi();
}
