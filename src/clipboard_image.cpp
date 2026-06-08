#include "clipboard_image.h"
#include "png_writer.h"

#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>

namespace clipshot {
namespace {

// Registered once per process; returns the same id for "PNG" each call.
UINT PngClipboardFormat() {
    static const UINT fmt = RegisterClipboardFormatW(L"PNG");
    return fmt;
}

bool WriteBytes(const std::wstring& path, const BYTE* data, size_t len) {
    HANDLE f = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr,
                           CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE) return false;
    DWORD written = 0;
    const bool ok = WriteFile(f, data, static_cast<DWORD>(len), &written, nullptr)
                    && written == len;
    CloseHandle(f);
    return ok;
}

// The registered "PNG" clipboard format already holds encoded PNG bytes — write
// them straight to disk (lossless, preserves whatever the source produced).
bool SavePngFormat(const std::wstring& outPath) {
    HANDLE h = GetClipboardData(PngClipboardFormat());
    if (!h) return false;
    void* p = GlobalLock(h);
    if (!p) return false;
    const SIZE_T n = GlobalSize(h);
    const bool ok = (n > 0) && WriteBytes(outPath, static_cast<BYTE*>(p), n);
    GlobalUnlock(h);
    return ok;
}

// CF_DIBV5 / CF_DIB: a BITMAPINFO(+V5) header followed by an optional color
// table / bitfield masks and then the pixel bits. Build a GDI+ bitmap over it
// and let GDI+ encode the PNG.
bool SaveDib(UINT fmt, const std::wstring& outPath) {
    HANDLE h = GetClipboardData(fmt);
    if (!h) return false;
    void* p = GlobalLock(h);
    if (!p) return false;

    auto* bi = reinterpret_cast<BITMAPINFO*>(p);
    const DWORD headerSize = bi->bmiHeader.biSize;
    DWORD paletteBytes = 0;
    if (bi->bmiHeader.biBitCount <= 8) {
        const DWORD entries = bi->bmiHeader.biClrUsed
            ? bi->bmiHeader.biClrUsed
            : (1u << bi->bmiHeader.biBitCount);
        paletteBytes = entries * sizeof(RGBQUAD);
    } else if (bi->bmiHeader.biCompression == BI_BITFIELDS &&
               headerSize == sizeof(BITMAPINFOHEADER)) {
        paletteBytes = 3 * sizeof(DWORD); // RGB masks follow a v3 header
    }
    void* bits = static_cast<BYTE*>(p) + headerSize + paletteBytes;

    bool ok = false;
    {
        Gdiplus::Bitmap bmp(bi, bits);
        if (bmp.GetLastStatus() == Gdiplus::Ok) {
            ok = SavePngFile(bmp, outPath);
        }
    } // destroy bmp before unlocking the source bits
    GlobalUnlock(h);
    return ok;
}

} // namespace

bool ClipboardHasImage() {
    return IsClipboardFormatAvailable(PngClipboardFormat()) ||
           IsClipboardFormatAvailable(CF_DIBV5) ||
           IsClipboardFormatAvailable(CF_DIB)  ||
           IsClipboardFormatAvailable(CF_BITMAP);
}

bool SaveClipboardImageAsPng(const std::wstring& outPath) {
    if (!OpenClipboard(nullptr)) return false;
    bool ok = false;
    if (IsClipboardFormatAvailable(PngClipboardFormat())) {
        ok = SavePngFormat(outPath);
    }
    if (!ok && IsClipboardFormatAvailable(CF_DIBV5)) ok = SaveDib(CF_DIBV5, outPath);
    if (!ok && IsClipboardFormatAvailable(CF_DIB))   ok = SaveDib(CF_DIB,   outPath);
    CloseClipboard();
    return ok;
}

} // namespace clipshot
