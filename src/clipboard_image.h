#pragma once
#include <string>

namespace clipshot {

// True if the clipboard currently holds something we can save as an image.
bool ClipboardHasImage();

// Save the current clipboard image to `outPath` as PNG. Prefers the registered
// "PNG" clipboard format (lossless); falls back to CF_DIBV5/CF_DIB via GDI+.
// Returns false if there is no usable image or saving failed. GDI+ must be
// started by the caller.
bool SaveClipboardImageAsPng(const std::wstring& outPath);

} // namespace clipshot
