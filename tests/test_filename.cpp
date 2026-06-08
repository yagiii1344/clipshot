// Minimal dependency-free harness for the pure filename logic
// (ExpandPattern + NextSequence). Returns non-zero if any check fails.
#include "../src/filename.h"

#include <cstdio>
#include <string>
#include <vector>

static int g_failures = 0;

static void Check(bool cond, const char* expr, int line) {
    if (!cond) {
        std::printf("FAIL line %d: %s\n", line, expr);
        ++g_failures;
    }
}
#define CHECK(cond) Check((cond), #cond, __LINE__)

using namespace clipshot;

int main() {
    // ExpandPattern: zero-padded running index.
    CHECK(ExpandPattern(L"screenshot_{seq:04}.png", 1)  == L"screenshot_0001.png");
    CHECK(ExpandPattern(L"screenshot_{seq:04}.png", 42) == L"screenshot_0042.png");
    CHECK(ExpandPattern(L"shot_{seq}.png", 7)           == L"shot_7.png");
    // Number wider than the pad width is not truncated.
    CHECK(ExpandPattern(L"shot_{seq:02}.png", 12345)    == L"shot_12345.png");
    // No token -> unchanged.
    CHECK(ExpandPattern(L"noplaceholder.png", 5)        == L"noplaceholder.png");

    // NextSequence: empty folder -> 1.
    CHECK(NextSequence(L"screenshot_{seq:04}.png", {}) == 1);

    // NextSequence: max matching index + 1, ignoring non-matching entries.
    const std::vector<std::wstring> files = {
        L"screenshot_0001.png",
        L"screenshot_0005.png",
        L"screenshot_0003.png",
        L"notes.txt",            // no prefix/suffix match
        L"screenshot_x.png",     // non-numeric middle
        L"other_0009.png",       // wrong prefix
    };
    CHECK(NextSequence(L"screenshot_{seq:04}.png", files) == 6);

    // Case-insensitive prefix/suffix (Windows filenames).
    const std::vector<std::wstring> mixed = { L"SCREENSHOT_0008.PNG" };
    CHECK(NextSequence(L"screenshot_{seq:04}.png", mixed) == 9);

    if (g_failures == 0) {
        std::printf("All filename tests passed.\n");
        return 0;
    }
    std::printf("%d test(s) failed.\n", g_failures);
    return 1;
}
