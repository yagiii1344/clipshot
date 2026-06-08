#pragma once
#include <string>
#include <vector>

namespace clipshot {

// Expand a filename pattern for a given sequence number.
// Supported token: {seq} or {seq:0N} (zero-padded to width N). A pattern with no
// token is returned unchanged.
std::wstring ExpandPattern(const std::wstring& pattern, int seq);

// Given the pattern and a list of existing filenames (names only, no path),
// return the next sequence number: (highest matching index) + 1, or 1 if none
// match. Matching requires the literal prefix/suffix around the {seq} token and
// is case-insensitive (Windows filenames). Pure — unit tested.
int NextSequence(const std::wstring& pattern,
                 const std::vector<std::wstring>& existing);

// Scan `folder` and return the absolute path for the next file:
// folder + ExpandPattern(pattern, NextSequence(...)). Thin filesystem glue over
// the pure functions above.
std::wstring NextFilePath(const std::wstring& folder, const std::wstring& pattern);

} // namespace clipshot
