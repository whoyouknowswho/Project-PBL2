#ifndef CTDL_SAPXEPNHANH_H
#define CTDL_SAPXEPNHANH_H

#include <vector>

using namespace std;

// Thuật toán sắp xếp nhanh QuickSort (chia để trị - trung bình O(N log N)).
// Chọn phần tử giữa làm chốt (pivot), đưa các phần tử nhỏ hơn sang trái, lớn hơn sang phải.
template <typename T, typename SoSanh>
void phanHoachQuickSort(vector<T>& a, int trai, int phai, SoSanh nhoHon) {
    if (trai >= phai) return;

    int i = trai;
    int j = phai;
    T chot = a[(trai + phai) / 2];

    while (i <= j) {
        while (nhoHon(a[i], chot)) i++;
        while (nhoHon(chot, a[j])) j--;
        if (i <= j) {
            swap(a[i], a[j]);
            i++;
            j--;
        }
    }

    if (trai < j) phanHoachQuickSort(a, trai, j, nhoHon);
    if (i < phai) phanHoachQuickSort(a, i, phai, nhoHon);
}

template <typename T, typename SoSanh>
void quickSort(vector<T>& a, SoSanh nhoHon) {
    if (a.size() > 1) {
        phanHoachQuickSort(a, 0, (int)a.size() - 1, nhoHon);
    }
}

#endif
