#include "png_writer.h"

#include <vector>
#include <cwchar>

namespace clipshot {

bool GetEncoderClsid(const wchar_t* mimeType, CLSID* clsid) {
    UINT num = 0, size = 0;
    if (Gdiplus::GetImageEncodersSize(&num, &size) != Gdiplus::Ok || size == 0)
        return false;

    std::vector<BYTE> buffer(size);
    auto* codecs = reinterpret_cast<Gdiplus::ImageCodecInfo*>(buffer.data());
    if (Gdiplus::GetImageEncoders(num, size, codecs) != Gdiplus::Ok)
        return false;

    for (UINT i = 0; i < num; ++i) {
        if (wcscmp(codecs[i].MimeType, mimeType) == 0) {
            *clsid = codecs[i].Clsid;
            return true;
        }
    }
    return false;
}

bool SavePngFile(Gdiplus::Bitmap& bmp, const std::wstring& path) {
    CLSID png;
    if (!GetEncoderClsid(L"image/png", &png)) return false;
    return bmp.Save(path.c_str(), &png, nullptr) == Gdiplus::Ok;
}

} // namespace clipshot
