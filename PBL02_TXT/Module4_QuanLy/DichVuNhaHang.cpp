#include "DichVuNhaHang.h"
#include "DichVuTienIch.h"
#include "../Module0_CTDL/SapXepNhanh.h"
#include "../Module2_ThucDon/MonAn.h"
#include "../Module2_ThucDon/NuocUong.h"

#include <ctime>
#include <iomanip>
#include <map>
#include <sstream>
#include <stdexcept>

using namespace std;
using namespace DichVuTienIch;

// ==================== 1. Khởi tạo & ngày hiện tại ====================

bool DichVuNhaHang::khoiTao() {
    docDuLieuTxt();
    docDonDat();
    bool daCoTaiKhoan = duLieu.quanLyTaiKhoan.docDuLieu();
    canThietLap = !daCoTaiKhoan;
    dongBoLienKetTaiKhoan();
    return canThietLap;
}

string DichVuNhaHang::ngayHomNay() {
    time_t bayGio = time(nullptr);
    tm* t = localtime(&bayGio);
    if (t == nullptr) return "01/01/1970";

    ostringstream s;
    s << setfill('0') << setw(2) << t->tm_mday << '/'
      << setw(2) << (t->tm_mon + 1) << '/'
      << setw(4) << (t->tm_year + 1900);
    return s.str();
}

bool DichVuNhaHang::ngayDatHopLe(const string& ngay) const {
    if (!ngayHopLe(ngay)) return false;
    return khoaNgay(ngay) <= khoaNgay(ngayHomNay());
}

// ==================== 2. Đăng nhập, phân quyền & tài khoản ====================

bool DichVuNhaHang::daDangNhap() const {
    return !duLieu.taiKhoanHienTai.tenDangNhap.empty();
}

bool DichVuNhaHang::laQuanLy() const {
    return daDangNhap() && phien().vaiTro == "QUANLY";
}

bool DichVuNhaHang::laKhachHang() const {
    return daDangNhap() && phien().vaiTro == "KHACHHANG";
}

const TaiKhoan& DichVuNhaHang::phien() const {
    return duLieu.taiKhoanHienTai;
}

void DichVuNhaHang::yeuCauDangNhap() const {
    if (!daDangNhap()) {
        throw runtime_error("Bạn cần đăng nhập để sử dụng chức năng này.");
    }
}

void DichVuNhaHang::yeuCauQuanLy() const {
    if (!laQuanLy()) {
        throw runtime_error("Chức năng này chỉ dành cho quản lý.");
    }
}

void DichVuNhaHang::yeuCauNhanSu() const {
    yeuCauDangNhap();
    if (phien().vaiTro != "QUANLY" && phien().vaiTro != "NHANVIEN") {
        throw runtime_error("Chức năng này chỉ dành cho nhân viên và quản lý.");
    }
}

void DichVuNhaHang::yeuCauNhanVien() const {
    yeuCauDangNhap();
    if (phien().vaiTro != "NHANVIEN") {
        throw runtime_error("Bán hàng và xử lý đơn đặt chỉ dành cho nhân viên.");
    }
}

bool DichVuNhaHang::dangNhap(const string& ten, const string& matKhau) {
    dangXuat();
    if (!duLieu.quanLyTaiKhoan.kiemTraMatKhau(ten, matKhau)) {
        return false;
    }

    const TaiKhoan* tk = duLieu.quanLyTaiKhoan.tim(ten);
    if (tk->vaiTro == "NHANVIEN") {
        if (tk->maLienKet.empty() || duLieu.timNhanVien(tk->maLienKet) == nullptr) {
            return false;
        }
    }
    if (tk->vaiTro == "KHACHHANG") {
        if (tk->maLienKet.empty() || duLieu.timKhach(tk->maLienKet) == nullptr) {
            return false;
        }
    }

    duLieu.taiKhoanHienTai = *tk;
    return true;
}

void DichVuNhaHang::dangXuat() {
    duLieu.taiKhoanHienTai = TaiKhoan();
}

void DichVuNhaHang::taoTaiKhoan(const string& ten, const string& matKhau,
                                const string& xacNhan, const string& vaiTro, const string& maHoSo) {
    if (!canThietLap) yeuCauQuanLy();
    if (ten == "0") throw runtime_error("Tên đăng nhập không được là 0.");
    if (matKhau != xacNhan) throw runtime_error("Hai mật khẩu không trùng nhau.");
    if (canThietLap && vaiTro != "QUANLY") throw runtime_error("Tài khoản đầu tiên phải là quản lý.");

    string maLienKet = "";
    if (vaiTro == "NHANVIEN") {
        if (duLieu.timNhanVien(maHoSo) == nullptr) {
            throw runtime_error("Mã nhân viên không tồn tại.");
        }
        maLienKet = maHoSo;
    } else if (vaiTro == "KHACHHANG") {
        if (duLieu.timKhach(maHoSo) == nullptr) {
            throw runtime_error("Mã khách hàng không tồn tại.");
        }
        maLienKet = maHoSo;
    }

    duLieu.quanLyTaiKhoan.tao(ten, matKhau, vaiTro, maLienKet);
    if (!maLienKet.empty()) luuThayDoi();
    canThietLap = false;
}

string DichVuNhaHang::taoTaiKhoanNhanVien(const string& tenDangNhap, const string& matKhau,
                                          const string& xacNhan, const string& hoTen,
                                          const string& dienThoai, const string& gioiTinh,
                                          const string& chucVu, double luong, double phuCap) {
    yeuCauQuanLy();
    if (matKhau != xacNhan) throw runtime_error("Hai mật khẩu không trùng nhau.");
    if (tenDangNhap == "0") throw runtime_error("Tên đăng nhập không được là 0.");

    // Tìm mã nhân viên mới chưa trùng (NV0001, NV0002...)
    string maMoi;
    for (int stt = 1; ; stt++) {
        maMoi = ghepMa("NV", stt);
        if (duLieu.timNhanVien(maMoi) == nullptr) break;
    }

    NhanVien hoSo(maMoi, hoTen, dienThoai, gioiTinh, chucVu, luong, phuCap);
    hoSo = chuanHoaNhanVien(hoSo, duLieu.dsNhanVien, maMoi, true);
    TaiKhoan tk = duLieu.quanLyTaiKhoan.chuanBi(tenDangNhap, matKhau, "NHANVIEN", maMoi);

    duLieu.dsNhanVien.push_back(hoSo);
    duLieu.chiMucNhanVien.chen(maMoi, duLieu.dsNhanVien.size() - 1);
    duLieu.quanLyTaiKhoan.danhSach.push_back(tk);
    duLieu.quanLyTaiKhoan.chiMucTaiKhoan.chen(tk.tenDangNhap, duLieu.quanLyTaiKhoan.danhSach.size() - 1);

    luuThayDoi(true);
    return maMoi;
}

string DichVuNhaHang::taoHoSoVaTaiKhoanKhach(const string& tenDangNhap, const string& matKhau,
                                             const string& xacNhan, const string& hoTen,
                                             const string& dienThoai, const string& gioiTinh,
                                             const string& email) {
    if (matKhau != xacNhan) throw runtime_error("Hai mật khẩu không trùng nhau.");
    if (tenDangNhap == "0") throw runtime_error("Tên đăng nhập không được là 0.");

    // Tìm mã khách hàng mới chưa trùng (KH0001, KH0002...)
    string maMoi;
    for (int stt = 1; ; stt++) {
        maMoi = ghepMa("KH", stt);
        if (duLieu.timKhach(maMoi) == nullptr) break;
    }

    KhachHang hoSo(maMoi, hoTen, dienThoai, gioiTinh, 0, email);
    hoSo = chuanHoaKhach(hoSo, duLieu.dsKhachHang, maMoi, true);
    TaiKhoan tk = duLieu.quanLyTaiKhoan.chuanBi(tenDangNhap, matKhau, "KHACHHANG", maMoi);

    duLieu.dsKhachHang.push_back(hoSo);
    duLieu.chiMucKhachHang.chen(maMoi, duLieu.dsKhachHang.size() - 1);
    duLieu.quanLyTaiKhoan.danhSach.push_back(tk);
    duLieu.quanLyTaiKhoan.chiMucTaiKhoan.chen(tk.tenDangNhap, duLieu.quanLyTaiKhoan.danhSach.size() - 1);

    luuThayDoi(true);
    return maMoi;
}

string DichVuNhaHang::taoTaiKhoanKhachHang(const string& tenDangNhap, const string& matKhau,
                                           const string& xacNhan, const string& hoTen,
                                           const string& dienThoai, const string& gioiTinh,
                                           const string& email) {
    yeuCauQuanLy();
    return taoHoSoVaTaiKhoanKhach(tenDangNhap, matKhau, xacNhan, hoTen, dienThoai, gioiTinh, email);
}

string DichVuNhaHang::dangKyKhachHang(const string& hoTen, const string& dienThoai, const string& email,
                                      const string& gioiTinh, const string& tenDangNhap,
                                      const string& matKhau, const string& xacNhan) {
    if (canThietLap || duLieu.quanLyTaiKhoan.danhSach.empty()) {
        throw runtime_error("Nhà hàng cần tạo tài khoản quản lý đầu tiên trước.");
    }
    if (daDangNhap()) {
        throw runtime_error("Hãy đăng xuất trước khi đăng ký tài khoản mới.");
    }
    return taoHoSoVaTaiKhoanKhach(tenDangNhap, matKhau, xacNhan, hoTen, dienThoai, gioiTinh, email);
}

void DichVuNhaHang::doiMatKhau(const string& cu, const string& moi, const string& xacNhan) {
    yeuCauDangNhap();
    if (!duLieu.quanLyTaiKhoan.kiemTraMatKhau(phien().tenDangNhap, cu)) {
        throw runtime_error("Mật khẩu hiện tại chưa đúng.");
    }
    if (moi != xacNhan) throw runtime_error("Hai mật khẩu mới không trùng nhau.");
    if (moi == cu) throw runtime_error("Mật khẩu mới phải khác mật khẩu hiện tại.");
    duLieu.quanLyTaiKhoan.doiMatKhau(phien().tenDangNhap, moi);
}

void DichVuNhaHang::xoaTaiKhoanLienKet(const string& vaiTro, const string& maHoSo) {
    vector<TaiKhoan>& ds = duLieu.quanLyTaiKhoan.danhSach;
    for (int i = 0; i < (int)ds.size(); ) {
        if (ds[i].vaiTro == vaiTro && ds[i].maLienKet == maHoSo) {
            ds.erase(ds.begin() + i);
        } else {
            i++;
        }
    }
    duLieu.quanLyTaiKhoan.capNhatChiMuc();
}

// ==================== 3. Đọc & ghi đồng bộ 11 tệp TXT ====================

void DichVuNhaHang::dongBoLienKetTaiKhoan() {
    vector<TaiKhoan>& ds = duLieu.quanLyTaiKhoan.danhSach;
    for (int i = 0; i < (int)ds.size(); i++) {
        string ten = ds[i].tenDangNhap;
        if (lienKetTaiKhoanDoc.count(ten) > 0) {
            ds[i].maLienKet = lienKetTaiKhoanDoc[ten];
        } else {
            ds[i].maLienKet = "";
        }
    }
}

void DichVuNhaHang::luuThayDoi(bool kemTaiKhoan) {
    // Tạo bảng tra ngược: mã hồ sơ -> tên đăng nhập
    map<string, string> tkKhach;
    map<string, string> tkNV;
    for (int i = 0; i < (int)duLieu.quanLyTaiKhoan.danhSach.size(); i++) {
        const TaiKhoan& tk = duLieu.quanLyTaiKhoan.danhSach[i];
        if (tk.maLienKet.empty()) continue;
        if (tk.vaiTro == "KHACHHANG") tkKhach[tk.maLienKet] = tk.tenDangNhap;
        else if (tk.vaiTro == "NHANVIEN") tkNV[tk.maLienKet] = tk.tenDangNhap;
    }

    LuuTru::CacDong dsMon, dsMonAn, dsNuocUong, dsKhach, dsNV, dsHD, dsChiTietHD, dsBan;

    for (int i = 0; i < (int)duLieu.dsMon.size(); i++) {
        Mon* mon = duLieu.dsMon[i].get();
        dsMon.push_back(mon->cacCot());
        if (mon->getLoai() == "Nuoc uong") dsNuocUong.push_back(mon->cacCotChiTiet());
        else dsMonAn.push_back(mon->cacCotChiTiet());
    }

    for (int i = 0; i < (int)duLieu.dsKhachHang.size(); i++) {
        const KhachHang& k = duLieu.dsKhachHang[i];
        LuuTru::Dong cot = k.cacCot();
        if (tkKhach.count(k.getMa()) > 0) cot.push_back(tkKhach[k.getMa()]);
        else cot.push_back("");
        dsKhach.push_back(cot);
    }

    for (int i = 0; i < (int)duLieu.dsNhanVien.size(); i++) {
        const NhanVien& n = duLieu.dsNhanVien[i];
        LuuTru::Dong cot = n.cacCot();
        if (tkNV.count(n.getMa()) > 0) cot.push_back(tkNV[n.getMa()]);
        else cot.push_back("");
        dsNV.push_back(cot);
    }

    for (int i = 0; i < (int)duLieu.dsHoaDon.size(); i++) {
        const HoaDon& hd = duLieu.dsHoaDon[i];
        dsHD.push_back(hd.cacCot());
        LuuTru::CacDong dsCT = hd.cacDongChiTiet();
        for (int j = 0; j < (int)dsCT.size(); j++) {
            dsChiTietHD.push_back(dsCT[j]);
        }
    }

    for (int i = 0; i < (int)duLieu.dsBan.size(); i++) {
        dsBan.push_back(duLieu.dsBan[i].cacCot());
    }

    vector<pair<LuuTru::Bang, LuuTru::CacDong>> cacBang = {
        {LuuTru::Mon, dsMon}, {LuuTru::MonAn, dsMonAn}, {LuuTru::NuocUong, dsNuocUong},
        {LuuTru::KhachHang, dsKhach}, {LuuTru::NhanVien, dsNV},
        {LuuTru::HoaDon, dsHD}, {LuuTru::ChiTietHoaDon, dsChiTietHD},
        {LuuTru::DonDat, noiDungDonDat()}, {LuuTru::ChiTietDonDat, noiDungChiTietDonDat()},
        {LuuTru::Ban, dsBan}
    };
    if (kemTaiKhoan) {
        cacBang.push_back({LuuTru::TaiKhoan, duLieu.quanLyTaiKhoan.cacDongTaiKhoan(duLieu.quanLyTaiKhoan.danhSach)});
    }

    try {
        LuuTru::luu(cacBang);
    } catch (...) {
        // Nếu ghi file lỗi thì nạp lại dữ liệu cũ từ ổ cứng
        docDuLieuTxt();
        docDonDat();
        if (kemTaiKhoan) duLieu.quanLyTaiKhoan.docDuLieu();
        dongBoLienKetTaiKhoan();
        throw;
    }
}

void DichVuNhaHang::docDuLieuTxt() {
    duLieu.dsKhachHang.clear();
    duLieu.dsNhanVien.clear();
    duLieu.dsMon.clear();
    duLieu.dsHoaDon.clear();
    duLieu.dsBan.clear();
    lienKetTaiKhoanDoc.clear();

    // 1. Đọc MonAn.txt và NuocUong.txt (thuộc tính riêng của từng loại món)
    map<string, pair<string, bool>> chiTietMonAn;
    LuuTru::CacDong bangMonAn = LuuTru::doc(LuuTru::MonAn);
    for (int i = 0; i < (int)bangMonAn.size(); i++) {
        const LuuTru::Dong& d = bangMonAn[i];
        if ((int)d.size() < 3 || d[0].empty()) continue;
        string moTa = d[1].empty() ? "Không" : d[1];
        bool monChay = (LuuTru::docSoNguyen(d[2]) != 0);
        chiTietMonAn[d[0]] = {moTa, monChay};
    }

    map<string, pair<string, bool>> chiTietNuoc;
    LuuTru::CacDong bangNuoc = LuuTru::doc(LuuTru::NuocUong);
    for (int i = 0; i < (int)bangNuoc.size(); i++) {
        const LuuTru::Dong& d = bangNuoc[i];
        if ((int)d.size() < 3 || d[0].empty()) continue;
        string moTa = d[1].empty() ? "Không" : d[1];
        bool coCon = (LuuTru::docSoNguyen(d[2]) != 0);
        chiTietNuoc[d[0]] = {moTa, coCon};
    }

    // Đọc Mon.txt và ghép thành đối tượng MonAn / NuocUong (đa hình OOP)
    LuuTru::CacDong bangMon = LuuTru::doc(LuuTru::Mon);
    for (int i = 0; i < (int)bangMon.size(); i++) {
        const LuuTru::Dong& d = bangMon[i];
        if ((int)d.size() < 6 || d[0].empty()) continue;

        bool laNuoc = (d[1] == "NUOC");
        double gia = LuuTru::docSoThuc(d[3]);
        int tonKho = LuuTru::docSoNguyen(d[4]);
        string moTaKem = "Không";
        bool thuocTinh = false;

        if (laNuoc && chiTietNuoc.count(d[0]) > 0) {
            moTaKem = chiTietNuoc[d[0]].first;
            thuocTinh = chiTietNuoc[d[0]].second;
        } else if (!laNuoc && chiTietMonAn.count(d[0]) > 0) {
            moTaKem = chiTietMonAn[d[0]].first;
            thuocTinh = chiTietMonAn[d[0]].second;
        }

        unique_ptr<Mon> mon;
        if (laNuoc) {
            mon.reset(new NuocUong(d[0], d[2], gia, tonKho, moTaKem, thuocTinh));
        } else {
            mon.reset(new MonAn(d[0], d[2], gia, tonKho, moTaKem, thuocTinh));
        }
        mon->setHinhAnh(LuuTru::luuAnhMon(d[5]));
        duLieu.dsMon.push_back(move(mon));
    }

    // 2. Đọc KhachHang.txt
    LuuTru::CacDong bangKH = LuuTru::doc(LuuTru::KhachHang);
    for (int i = 0; i < (int)bangKH.size(); i++) {
        const LuuTru::Dong& d = bangKH[i];
        if ((int)d.size() < 6 || d[0].empty()) continue;
        string gt = d[3];
        if (gt.empty()) gt = "Khác";
        KhachHang kh(d[0], d[1], d[2], gt, LuuTru::docSoNguyen(d[4]), d[5]);
        duLieu.dsKhachHang.push_back(kh);
        if ((int)d.size() >= 7 && !d[6].empty()) {
            lienKetTaiKhoanDoc[d[6]] = d[0];
        }
    }

    // 3. Đọc NhanVien.txt
    LuuTru::CacDong bangNV = LuuTru::doc(LuuTru::NhanVien);
    for (int i = 0; i < (int)bangNV.size(); i++) {
        const LuuTru::Dong& d = bangNV[i];
        if ((int)d.size() < 7 || d[0].empty()) continue;
        string gt = d[3];
        if (gt.empty()) gt = "Khác";

        int ngayCong = 26;
        int ngayNghi = 0;
        string tenTK = "";
        if ((int)d.size() >= 10) {
            if (!d[7].empty()) ngayCong = LuuTru::docSoNguyen(d[7]);
            if (!d[8].empty()) ngayNghi = LuuTru::docSoNguyen(d[8]);
            tenTK = d[9];
        } else if ((int)d.size() >= 8) {
            tenTK = d[7];
        }

        NhanVien nv(d[0], d[1], d[2], gt, d[4],
                    LuuTru::docSoThuc(d[5]), LuuTru::docSoThuc(d[6]), ngayCong, ngayNghi);
        duLieu.dsNhanVien.push_back(nv);
        if (!tenTK.empty()) {
            lienKetTaiKhoanDoc[tenTK] = d[0];
        }
    }

    // 4. Đọc Ban.txt và sắp xếp theo số bàn từ nhỏ đến lớn
    LuuTru::CacDong bangBan = LuuTru::doc(LuuTru::Ban);
    for (int i = 0; i < (int)bangBan.size(); i++) {
        const LuuTru::Dong& d = bangBan[i];
        if ((int)d.size() < 4 || d[0].empty()) continue;
        string tenBan = d[1];
        if (tenBan.empty()) tenBan = d[0];
        int soGhe = LuuTru::docSoNguyen(d[2]);
        if (soGhe <= 0) soGhe = 4;
        string trangThai = "TRONG";
        if (d[3] == "CO_NGUOI") trangThai = "CO_NGUOI";
        duLieu.dsBan.push_back({d[0], tenBan, soGhe, trangThai});
    }
    quickSort(duLieu.dsBan, SoSanhBanTangDan());

    // 5. Đọc HoaDon.txt và ChiTietHoaDon.txt
    map<string, int> viTriHD;
    LuuTru::CacDong bangHD = LuuTru::doc(LuuTru::HoaDon);
    for (int i = 0; i < (int)bangHD.size(); i++) {
        const LuuTru::Dong& d = bangHD[i];
        if ((int)d.size() < 5 || d[0].empty()) continue;
        viTriHD[d[0]] = (int)duLieu.dsHoaDon.size();
        duLieu.dsHoaDon.push_back(HoaDon::tuCacCot(d));
    }

    LuuTru::CacDong bangCT = LuuTru::doc(LuuTru::ChiTietHoaDon);
    for (int i = 0; i < (int)bangCT.size(); i++) {
        const LuuTru::Dong& d = bangCT[i];
        if ((int)d.size() < 6 || d[0].empty()) continue;
        if (viTriHD.count(d[0]) == 0) continue;
        ChiTietHoaDon ct;
        ct.maMon = d[2];
        ct.tenMon = d[3];
        ct.soLuong = LuuTru::docSoNguyen(d[4]);
        ct.donGia = LuuTru::docSoThuc(d[5]);
        duLieu.dsHoaDon[viTriHD[d[0]]].themMon(ct);
    }

    // 6. Dựng lại 4 bảng băm để tra cứu nhanh O(1)
    duLieu.capNhatTatCaChiMuc();
}
