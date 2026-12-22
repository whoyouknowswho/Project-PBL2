#ifndef CTDL_HANGDOIUUTIEN_H
#define CTDL_HANGDOIUUTIEN_H

#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

using namespace std;

// Cau truc du lieu Hang Doi Uu Tien (Binary Max-Heap) tu cai dat.
// Do phuc tap: day Vao O(log N), lay Ra O(log N), xem Dau O(1).
template <typename T, typename SoSanh>
class HangDoiUuTien {
    vector<T> dong;
    SoSanh nhoHon;  // nhoHon(a, b) == true nghia la b co do uu tien cao hon a

    void vunLen(size_t i) {
        while (i > 0) {
            size_t cha = (i - 1) / 2;
            if (!nhoHon(dong[cha], dong[i])) break;
            swap(dong[cha], dong[i]);
            i = cha;
        }
    }

    void vunXuong(size_t i) {
        size_t n = dong.size();
        while (true) {
            size_t trai = 2 * i + 1;
            size_t phai = 2 * i + 2;
            size_t uuTienNhat = i;
            if (trai < n && nhoHon(dong[uuTienNhat], dong[trai])) uuTienNhat = trai;
            if (phai < n && nhoHon(dong[uuTienNhat], dong[phai])) uuTienNhat = phai;
            if (uuTienNhat == i) break;
            swap(dong[i], dong[uuTienNhat]);
            i = uuTienNhat;
        }
    }

   public:
    explicit HangDoiUuTien(SoSanh ss = SoSanh()) : nhoHon(ss) {}

    void day(const T& giaTri) {
        dong.push_back(giaTri);
        vunLen(dong.size() - 1);
    }

    const T& dau() const {
        if (dong.empty()) throw out_of_range("Hang doi uu tien dang rong.");
        return dong[0];
    }

    T lay() {
        if (dong.empty()) throw out_of_range("Hang doi uu tien dang rong.");
        T ketQua = move(dong[0]);
        if (dong.size() > 1) {
            dong[0] = move(dong.back());
            dong.pop_back();
            vunXuong(0);
        } else {
            dong.pop_back();
        }
        return ketQua;
    }

    bool rong() const { return dong.empty(); }
    size_t kichThuoc() const { return dong.size(); }
};

#endif
