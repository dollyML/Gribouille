#pragma once

// Rend l'objet COM quand on n'en a plus besoin.
template <typename T>
struct Com {
    T* p = nullptr;
    Com() = default;
    ~Com() {
        if (p) p->Release();
    }
    Com(const Com&) = delete;
    Com& operator=(const Com&) = delete;
    T** operator&() { return &p; }
    T* operator->() const { return p; }
};
