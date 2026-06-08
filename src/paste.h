#pragma once
#include <string>
#include "config.h"   // PasteMode

namespace clipshot {

// Replace clipboard contents with `text` (CF_UNICODETEXT).
bool SetClipboardText(const std::wstring& text);

// Simulate Ctrl+V to the currently focused window.
void SendPaste();

// Put `path` on the clipboard; if mode == AutoPaste, also send Ctrl+V to the
// focused window. Must be called on the GUI thread (see ARCHITECTURE.md).
void DeliverPath(const std::wstring& path, PasteMode mode);

} // namespace clipshot
