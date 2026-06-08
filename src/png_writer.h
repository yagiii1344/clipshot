#pragma once
#include <string>
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>

namespace clipshot {

// Find the CLSID of a GDI+ encoder by MIME type (e.g. L"image/png").
bool GetEncoderClsid(const wchar_t* mimeType, CLSID* clsid);

// Save a GDI+ bitmap as a PNG file. GDI+ must already be started by the caller.
bool SavePngFile(Gdiplus::Bitmap& bmp, const std::wstring& path);

} // namespace clipshot
