# Quản lý nhà hàng — C++ / Win32 / File TXT

Ứng dụng cửa sổ viết bằng C++14, Windows Win32 API (GDI/GDI+) và lưu trữ dữ liệu trực tiếp trên các **tệp văn bản `.txt` (UTF-8)**. Không cần cài hệ quản trị cơ sở dữ liệu hay thư viện ngoài khi chạy.

## Chạy chương trình

Nhấp đúp **QuanLyNhaHangGUI.exe**, hoặc chạy trong PowerShell:

```powershell
.\QuanLyNhaHangGUI.exe
```

## Lưu trữ dữ liệu dạng tệp TXT (Chuẩn hóa 3NF — 11 bảng)

Toàn bộ dữ liệu được lưu trong thư mục `DuLieu/` dưới dạng 11 tệp `.txt` mã hóa UTF-8 đạt **dạng chuẩn 3NF** (tự động khởi tạo khi mở ứng dụng lần đầu), các trường phân tách bởi dấu `|`:

- `DuLieu/Mon.txt`: `maMon|loaiMon|tenMon|gia|tonKho|hinhAnh` (PK: `maMon`)
- `DuLieu/MonAn.txt`: `maMon|monKem|monChay` (PK & FK: `maMon -> Mon.maMon`)
- `DuLieu/NuocUong.txt`: `maMon|toppingKem|coCon` (PK & FK: `maMon -> Mon.maMon`)
- `DuLieu/KhachHang.txt`: `maKH|hoTen|soDienThoai|gioiTinh|diemTichLuy|email|tenDangNhap` (PK: `maKH`, FK: `tenDangNhap -> TaiKhoan.tenDangNhap`)
- `DuLieu/NhanVien.txt`: `maNV|hoTen|soDienThoai|gioiTinh|chucVu|luongCoBan|phuCap|soNgayCong|soNgayNghi|tenDangNhap` (PK: `maNV`, FK: `tenDangNhap -> TaiKhoan.tenDangNhap`)
- `DuLieu/TaiKhoan.txt`: `tenDangNhap|matKhau|vaiTro` (PK: `tenDangNhap`)
- `DuLieu/Ban.txt`: `maBan|tenBan|soGhe|trangThai` (PK: `maBan`, `TRONG`/`CO_NGUOI`)
- `DuLieu/HoaDon.txt`: `maHoaDon|ngayLap|maKhachHang|maNhanVien|phanTramGiam|maBan` (PK: `maHoaDon`, FK: `maKhachHang`, `maNhanVien`, `maBan`)
- `DuLieu/ChiTietHoaDon.txt`: `maHoaDon|stt|maMon|tenMon|soLuong|donGia` (PK: `(maHoaDon, stt)`)
- `DuLieu/DonDat.txt`: `maDonDat|ngayDat|maKhachHang|phanTramGiam|trangThai|maHoaDon|maBan` (PK: `maDonDat`, FK: `maKhachHang`, `maHoaDon`, `maBan`)
- `DuLieu/ChiTietDonDat.txt`: `maDonDat|stt|maMon|tenMon|sizeLy|coDa|soLuong|donGia` (PK: `(maDonDat, stt)`)

Tài khoản mẫu có sẵn trong `DuLieu/TaiKhoan.txt` gồm 1 quản lý (`QUANLY`), 10 nhân viên (`nhanvien01`–`nhanvien10`) và 20 khách hàng (`khachhang01`–`khachhang20`), mật khẩu chung `123456789`.

## Biên dịch

Cần MSYS2 / MinGW-w64 (`g++`, `windres`) trong `PATH`:

```powershell
powershell -ExecutionPolicy Bypass -File .\build.ps1
```

## Cấu trúc mã nguồn

Dự án tách bạch hoàn toàn **tầng lõi & nghiệp vụ (`Module0`–`Module6`)** khỏi **tầng giao diện người dùng (`Module7_CuaSo`)**:

- **main.cpp**: Điểm vào chương trình, khởi tạo `DichVuNhaHang` và tiêm vào giao diện qua `Module7_CuaSo/GiaoDien.h` (không chứa Win32 API).
- **Module0_CTDL**: 4 cấu trúc dữ liệu & thuật toán tự cài đặt bằng cú pháp cơ bản (`BangBam` — Hash Table Separate Chaining `O(1)`, `HangDoiUuTien` — Binary Max-Heap `O(log N)`, `HangDoi` — Queue FIFO danh sách liên kết đơn `O(1)`, `SapXepNhanh` — QuickSort `O(N log N)` dùng sắp xếp thực đơn và sắp xếp bàn ăn theo số ghế tăng dần).
- **Module1_ConNguoi**: Lớp cha `Nguoi`, `KhachHang` (điểm tích lũy, hạng VIP), `NhanVien` (chức vụ, ngày công/ngày nghỉ, tính lương).
- **Module2_ThucDon**: Lớp cha `Mon`, `MonAn` (món ăn kèm, món chay), `NuocUong` (topping kèm, có cồn).
- **Module3_BanHang**: `Ban`, `HoaDon` và `ChiTietHoaDon` (tạm tính, giảm giá VIP, thành tiền).
- **Module4_QuanLy**: `QuanLy` (lưu trữ và 4 chỉ mục `BangBam` `O(1)`), `DichVuTienIch.h` và lớp nghiệp vụ `DichVuNhaHang` tách gọn thành 4 tệp (`DichVuNhaHang.cpp`, `DichVuDanhMuc.cpp`, `DichVuBanHang.cpp`, `DatMonDichVu.cpp`) — thuần C++ cơ bản, độc lập với UI và Win32: giữ tồn kho khả dụng cho đơn chờ, phụ thu size (`S`/`M`/`L`) & tùy chọn đá cho nước uống, quản lý bàn ăn (Quản lý thêm bàn nhập số ghế tự sắp xếp tăng dần; Nhân viên mở/trả bàn; tự động trả bàn về `TRONG` sau khi thanh toán), hàng đợi FIFO xử lý đơn đặt, kiểm soát toàn vẹn khóa ngoại 3NF, phân quyền chặt theo vai trò và đối soát hóa đơn nhân viên.
- **Module5_LuuTru**: `LuuTruTxt` đọc/ghi 11 tệp dữ liệu `.txt` chuẩn 3NF và sao chép tệp ảnh món vào `DuLieu/AnhMon/` bằng `<fstream>`.
- **Module6_TaiKhoan**: Quản lý đăng nhập, phân quyền và đổi mật khẩu.
- **Module7_CuaSo**: Tầng giao diện thuần túy Win32/GDI+ (`GiaoDien.h`, `CuaSo.*`, `DieuKhien.cpp`, `ChuDe.*`, `AnhMon.*`, `LuoiMon.*`, `HopThoai.*` — hộp thoại modal riêng kèm xem trước ảnh món, `UngDung.ico`, các màn hình toàn chiều rộng `Trang*.cpp` bao gồm `TrangBanAn.cpp` dạng bảng đơn giản), chỉ gọi nghiệp vụ thông qua `DichVuNhaHang`.
