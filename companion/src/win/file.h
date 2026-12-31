#pragma once
#include <windows.h>

#include <string>

#include "../core/payload.h"

// Un fichier lu directement là où il est, sans le copier en mémoire.
class FileView {
public:
    explicit FileView(const std::wstring& path) {
        const HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr,
                                        OPEN_EXISTING, 0, nullptr);
        if (file == INVALID_HANDLE_VALUE) return;
        LARGE_INTEGER size{};
        GetFileSizeEx(file, &size);
        if (const HANDLE mapping = CreateFileMappingW(file, nullptr, PAGE_READONLY, 0, 0, nullptr)) {
            view_ = static_cast<const std::uint8_t*>(MapViewOfFile(mapping, FILE_MAP_READ, 0, 0, 0));
            CloseHandle(mapping);
        }
        CloseHandle(file);
        if (view_) size_ = std::size_t(size.QuadPart);
    }
    ~FileView() {
        if (view_) UnmapViewOfFile(view_);
    }
    FileView(const FileView&) = delete;
    FileView& operator=(const FileView&) = delete;
    core::Bytes bytes() const { return {view_, size_}; }

private:
    const std::uint8_t* view_ = nullptr;
    std::size_t size_ = 0;
};
