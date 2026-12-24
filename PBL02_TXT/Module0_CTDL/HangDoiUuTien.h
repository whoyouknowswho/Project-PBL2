#ifndef CTDL_HANGDOIUUTIEN_H
#define CTDL_HANGDOIUUTIEN_H

#include <stdexcept>
#include <vector>

using namespace std;

// Hàng đợi ưu tiên (Binary Max-Heap) cài đặt bằng mảng vector.
// - Phần tử có độ ưu tiên cao nhất luôn nằm ở vị trí dong[0].
// - Với nút ở vị trí i: cha = (i - 1) / 2, con trái = 2*i + 1, con phải = 2*i + 2.
// - Độ phức tạp: day() O(log N), lay() O(log N), dau() O(1).
template <typename T, typename SoSanh>
class HangDoiUuTien {
    vector<T> dong;
    SoSanh nhoHon;  // nhoHon(a, b) == true nghĩa là b ưu tiên hơn a

    // Đẩy phần tử mới thêm từ dưới lên đúng vị trí
    void vunLen(int i) {
        while (i > 0) {
            int cha = (i - 1) / 2;
            if (!nhoHon(dong[cha], dong[i])) {
                break;
            }
            swap(dong[cha], dong[i]);
            i = cha;
        }
    }

    // Đẩy phần tử ở gốc xuống đúng vị trí sau khi lấy gốc ra
    void vunXuong(int i) {
        int n = (int)dong.size();
        while (true) {
            int trai = 2 * i + 1;
            int phai = 2 * i + 2;
            int lonNhat = i;

            if (trai < n && nhoHon(dong[lonNhat], dong[trai])) {
                lonNhat = trai;
            }
            if (phai < n && nhoHon(dong[lonNhat], dong[phai])) {
                lonNhat = phai;
            }
            if (lonNhat == i) {
                break;
            }
            swap(dong[i], dong[lonNhat]);
            i = lonNhat;
        }
    }

public:
    HangDoiUuTien(SoSanh ss = SoSanh()) {
        nhoHon = ss;
    }

    // Thêm phần tử vào heap
    void day(const T& giaTri) {
        dong.push_back(giaTri);
        vunLen((int)dong.size() - 1);
    }

    // Xem phần tử ưu tiên nhất (ở gốc)
    const T& dau() const {
        if (dong.empty()) {
            throw out_of_range("Hang doi uu tien dang rong.");
        }
        return dong[0];
    }

    // Lấy và xóa phần tử ưu tiên nhất
    T lay() {
        if (dong.empty()) {
            throw out_of_range("Hang doi uu tien dang rong.");
        }
        T ketQua = dong[0];
        dong[0] = dong.back();
        dong.pop_back();
        if (!dong.empty()) {
            vunXuong(0);
        }
        return ketQua;
    }

    bool rong() const { return dong.empty(); }
    int kichThuoc() const { return (int)dong.size(); }
};

#endif
