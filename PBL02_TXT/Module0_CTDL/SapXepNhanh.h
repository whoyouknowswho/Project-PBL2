#ifndef CTDL_SAPXEPNHANH_H
#define CTDL_SAPXEPNHANH_H

#include <utility>
#include <vector>

using namespace std;

// Thuat toan QuickSort (Chia de tri - trung binh O(N log N)):
template <typename T, typename SoSanh>
void phanHoachQuickSort(vector<T>& a, int trai, int phai, SoSanh nhoHon) {
    if (trai >= phai) return;
    int i = trai, j = phai;
    T chot = a[trai + (phai - trai) / 2];
    while (i <= j) {
        while (nhoHon(a[i], chot)) i++;
        while (nhoHon(chot, a[j])) j--;
        if (i <= j) {
            swap(a[i++], a[j--]);
        }
    }
    if (trai < j) phanHoachQuickSort(a, trai, j, nhoHon);
    if (i < phai) phanHoachQuickSort(a, i, phai, nhoHon);
}

template <typename T, typename SoSanh>
void quickSort(vector<T>& a, SoSanh nhoHon) {
    if (a.size() > 1) phanHoachQuickSort(a, 0, static_cast<int>(a.size()) - 1, nhoHon);
}

#endif
