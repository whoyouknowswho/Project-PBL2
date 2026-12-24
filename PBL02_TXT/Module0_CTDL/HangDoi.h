#ifndef CTDL_HANGDOI_H
#define CTDL_HANGDOI_H

#include <stdexcept>

using namespace std;

// Hàng đợi (Queue - vào trước ra trước FIFO) cài đặt bằng danh sách liên kết đơn.
// - day() vào cuối hàng: O(1)
// - lay() ở đầu hàng: O(1)
template <typename T>
class HangDoi {
    struct Nut {
        T giaTri;
        Nut* tiep;
    };

    Nut* nutDau;
    Nut* nutCuoi;
    int soPhanTu;

public:
    HangDoi() {
        nutDau = nullptr;
        nutCuoi = nullptr;
        soPhanTu = 0;
    }

    // Hàm hủy: giải phóng toàn bộ bộ nhớ khi hàng đợi kết thúc
    ~HangDoi() {
        xoaHet();
    }

    void xoaHet() {
        while (nutDau != nullptr) {
            Nut* tam = nutDau;
            nutDau = nutDau->tiep;
            delete tam;
        }
        nutCuoi = nullptr;
        soPhanTu = 0;
    }

    // Thêm một phần tử vào cuối hàng đợi
    void day(const T& giaTri) {
        Nut* moi = new Nut{giaTri, nullptr};
        if (nutCuoi == nullptr) {
            nutDau = moi;
            nutCuoi = moi;
        } else {
            nutCuoi->tiep = moi;
            nutCuoi = moi;
        }
        soPhanTu++;
    }

    // Lấy và xóa phần tử ở đầu hàng đợi
    T lay() {
        if (nutDau == nullptr) {
            throw out_of_range("Hang doi dang rong.");
        }
        Nut* tam = nutDau;
        T ketQua = tam->giaTri;
        nutDau = nutDau->tiep;
        if (nutDau == nullptr) {
            nutCuoi = nullptr;
        }
        delete tam;
        soPhanTu--;
        return ketQua;
    }

    // Xem phần tử đầu hàng (không xóa)
    const T& dau() const {
        if (nutDau == nullptr) {
            throw out_of_range("Hang doi dang rong.");
        }
        return nutDau->giaTri;
    }

    bool rong() const { return soPhanTu == 0; }
    int kichThuoc() const { return soPhanTu; }
};

#endif
