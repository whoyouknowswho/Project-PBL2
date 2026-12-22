#ifndef CTDL_HANGDOI_H
#define CTDL_HANGDOI_H

#include <cstddef>
#include <stdexcept>
#include <utility>

using namespace std;

// Cau truc du lieu Hang Doi (Queue - FIFO) tu cai dat bang Danh sach lien ket don.
// Do phuc tap: day Vao (enqueue) O(1), lay Ra (dequeue) O(1), xem Dau O(1).
template <typename T>
class HangDoi {
    struct Nut {
        T giaTri;
        Nut* tiep;
        explicit Nut(const T& v) : giaTri(v), tiep(nullptr) {}
    };

    Nut* nutDau = nullptr;
    Nut* nutCuoi = nullptr;
    size_t soPhanTu = 0;

   public:
    HangDoi() = default;

    HangDoi(const HangDoi& khac) {
        for (Nut* p = khac.nutDau; p != nullptr; p = p->tiep) day(p->giaTri);
    }

    HangDoi& operator=(const HangDoi& khac) {
        if (this != &khac) {
            xoaHet();
            for (Nut* p = khac.nutDau; p != nullptr; p = p->tiep) day(p->giaTri);
        }
        return *this;
    }

    ~HangDoi() { xoaHet(); }

    void xoaHet() {
        while (nutDau != nullptr) {
            Nut* tam = nutDau;
            nutDau = nutDau->tiep;
            delete tam;
        }
        nutCuoi = nullptr;
        soPhanTu = 0;
    }

    void day(const T& giaTri) {
        Nut* moi = new Nut(giaTri);
        if (nutCuoi == nullptr) {
            nutDau = nutCuoi = moi;
        } else {
            nutCuoi->tiep = moi;
            nutCuoi = moi;
        }
        soPhanTu++;
    }

    T lay() {
        if (nutDau == nullptr) throw out_of_range("Hang doi dang rong.");
        Nut* tam = nutDau;
        T ketQua = move(tam->giaTri);
        nutDau = nutDau->tiep;
        if (nutDau == nullptr) nutCuoi = nullptr;
        delete tam;
        soPhanTu--;
        return ketQua;
    }

    const T& dau() const {
        if (nutDau == nullptr) throw out_of_range("Hang doi dang rong.");
        return nutDau->giaTri;
    }

    bool rong() const { return soPhanTu == 0; }
    size_t kichThuoc() const { return soPhanTu; }
};

#endif
