#pragma once
#include <windows.h>

#include <oleidl.h>

#include <functional>
#include <string>
#include <vector>

// Sa poche : des adresses de fichiers, gardées d'un jour à l'autre et partagées entre les compagnons.
// Il ne déplace et ne copie rien lui-même : le fichier reste où il est, et on le dépose ailleurs comme depuis l'Explorateur.
namespace pocket {

inline constexpr std::size_t kRoom = 6;
std::vector<std::wstring> list();
std::size_t keep(const std::vector<std::wstring>& paths);  // combien y sont entrés
void take(const std::wstring& path);
void empty();

// Comme Ctrl+C dans l'Explorateur.
bool copyFiles(HWND window, const std::vector<std::wstring>& paths);
bool copyText(HWND window, const std::wstring& text);
// On l'emporte avec la souris ; rend la main quand on l'a déposé. Vrai s'il a été accepté quelque part.
bool dragOut(HWND window, const std::vector<std::wstring>& paths);

// Ce qu'on dépose sur lui. Toujours une copie : l'original ne bouge jamais.
class Basket final : public IDropTarget {
public:
    // `over` : des fichiers passent au-dessus. `given` : les voilà.
    Basket(std::function<void()> over, std::function<void(std::vector<std::wstring>)> given) : over_(std::move(over)), given_(std::move(given)) {}
    virtual ~Basket() = default;
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id, void** object) override;
    ULONG STDMETHODCALLTYPE AddRef() override { return 2; }  // il vit aussi longtemps que le compagnon
    ULONG STDMETHODCALLTYPE Release() override { return 1; }
    HRESULT STDMETHODCALLTYPE DragEnter(IDataObject* data, DWORD keys, POINTL at, DWORD* effect) override;
    HRESULT STDMETHODCALLTYPE DragOver(DWORD keys, POINTL at, DWORD* effect) override;
    HRESULT STDMETHODCALLTYPE DragLeave() override;
    HRESULT STDMETHODCALLTYPE Drop(IDataObject* data, DWORD keys, POINTL at, DWORD* effect) override;

private:
    DWORD effect(DWORD allowed) const;
    std::function<void()> over_;
    std::function<void(std::vector<std::wstring>)> given_;
    bool files_ = false;
};

}  // namespace pocket
