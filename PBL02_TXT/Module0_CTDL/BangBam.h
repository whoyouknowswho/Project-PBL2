#ifndef CTDL_BANGBAM_H
#define CTDL_BANGBAM_H

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

using namespace std;

// Cau truc du lieu Bang Bam (Hash Table) tu cai dat bang Separate Chaining.
// Do phuc tap trung binh: chen O(1), tim O(1), xoa O(1).
// Tu dong mo rong (rehash) khi he so tai (load factor) > 0.75.
template <typename K, typename V>
class BangBam {
    struct Nut {
        K khoa;
        V giaTri;
        Nut* tiep;
        Nut(const K& k, const V& v, Nut* t = nullptr) : khoa(k), giaTri(v), tiep(t) {}
    };

    vector<Nut*> thung;
    size_t soPhanTu = 0;

    static size_t bamKhoa(const string& s) {
        // Ham bam FNV-1a (64-bit / 32-bit tuy kien truc)
        size_t h = 2166136261u;
        for (unsigned char c : s) {
            h ^= c;
            h *= 16777619u;
        }
        return h;
    }

    template <typename T>
    static size_t bamKhoa(const T& x) {
        return static_cast<size_t>(x) * 2654435761u;
    }

    void moRong(size_t kichThuocMoi) {
        vector<Nut*> thungMoi(kichThuocMoi, nullptr);
        for (Nut* nut : thung) {
            while (nut != nullptr) {
                Nut* keTiep = nut->tiep;
                size_t chiSo = bamKhoa(nut->khoa) % kichThuocMoi;
                nut->tiep = thungMoi[chiSo];
                thungMoi[chiSo] = nut;
                nut = keTiep;
            }
        }
        thung.swap(thungMoi);
    }

    void saoChepTu(const BangBam& khac) {
        thung.assign(khac.thung.size(), nullptr);
        soPhanTu = 0;
        for (Nut* nut : khac.thung) {
            for (Nut* p = nut; p != nullptr; p = p->tiep) chen(p->khoa, p->giaTri);
        }
    }

   public:
    explicit BangBam(size_t sucChuaBanDau = 32) : thung(sucChuaBanDau < 8 ? 8 : sucChuaBanDau, nullptr) {}

    BangBam(const BangBam& khac) { saoChepTu(khac); }

    BangBam& operator=(const BangBam& khac) {
        if (this != &khac) {
            xoaHet();
            saoChepTu(khac);
        }
        return *this;
    }

    ~BangBam() { xoaHet(); }

    void xoaHet() {
        for (Nut*& dau : thung) {
            while (dau != nullptr) {
                Nut* tam = dau;
                dau = dau->tiep;
                delete tam;
            }
        }
        soPhanTu = 0;
    }

    void chen(const K& khoa, const V& giaTri) {
        if ((soPhanTu + 1) * 4 > thung.size() * 3) moRong(thung.size() * 2);
        size_t chiSo = bamKhoa(khoa) % thung.size();
        for (Nut* p = thung[chiSo]; p != nullptr; p = p->tiep) {
            if (p->khoa == khoa) {
                p->giaTri = giaTri;
                return;
            }
        }
        thung[chiSo] = new Nut(khoa, giaTri, thung[chiSo]);
        soPhanTu++;
    }

    V* tim(const K& khoa) {
        size_t chiSo = bamKhoa(khoa) % thung.size();
        for (Nut* p = thung[chiSo]; p != nullptr; p = p->tiep) {
            if (p->khoa == khoa) return &p->giaTri;
        }
        return nullptr;
    }

    const V* tim(const K& khoa) const {
        size_t chiSo = bamKhoa(khoa) % thung.size();
        for (Nut* p = thung[chiSo]; p != nullptr; p = p->tiep) {
            if (p->khoa == khoa) return &p->giaTri;
        }
        return nullptr;
    }

    bool xoa(const K& khoa) {
        size_t chiSo = bamKhoa(khoa) % thung.size();
        Nut* truoc = nullptr;
        Nut* p = thung[chiSo];
        while (p != nullptr) {
            if (p->khoa == khoa) {
                if (truoc == nullptr) thung[chiSo] = p->tiep;
                else truoc->tiep = p->tiep;
                delete p;
                soPhanTu--;
                return true;
            }
            truoc = p;
            p = p->tiep;
        }
        return false;
    }

    size_t kichThuoc() const { return soPhanTu; }
    bool rong() const { return soPhanTu == 0; }
};

#endif
