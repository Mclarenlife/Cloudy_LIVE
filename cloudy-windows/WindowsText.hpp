#pragma once
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <string>
#include <vector>
#include <algorithm>
#include <cstdint>

namespace live {
// Use the system's font linking for mixed-language credits and lyrics.
// A top-down DIB has the same row order as the existing texture atlases.
inline std::wstring wide(const char *src) {
    if (!src || !*src)
        return {};
    int size = MultiByteToWideChar(CP_UTF8, 0, src, -1, nullptr, 0);
    if (size < 2)
        return {};
    std::wstring result(size, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, src, -1, result.data(), size);
    result.pop_back();
    return result;
}

struct Ink {
    int width, height;
    HDC dc;
    HBITMAP dib;
    HGDIOBJ old;
    void *bits = nullptr;

    Ink(int w, int h) : width(w), height(h), dc(CreateCompatibleDC(nullptr)) {
        BITMAPINFO info{};
        info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        info.bmiHeader.biWidth = w;
        info.bmiHeader.biHeight = -h;
        info.bmiHeader.biPlanes = 1;
        info.bmiHeader.biBitCount = 32;
        dib = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
        old = SelectObject(dc, dib);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(255, 255, 255));
        clear();
    }
    Ink(const Ink &) = delete;
    Ink &operator=(const Ink &) = delete;
    ~Ink() {
        SelectObject(dc, old);
        DeleteObject(dib);
        DeleteDC(dc);
    }
    void clear() { PatBlt(dc, 0, 0, width, height, BLACKNESS); }
    void output(uint8_t *mask, int columns) {
        if (!bits)
            return;
        GdiFlush();
        // Match the physical aspect of each sign before resampling into
        // its fixed atlas slot (the crown is wider than the flat boards).
        for (int y = 0; y < height; y++) {
            auto *row = static_cast<uint8_t *>(bits) + 4 * y * width;
            for (int x = 0; x < columns; x++)
                *mask++ = row[4 * ((2 * x + 1) * width / (2 * columns))];
        }
    }
    struct Typeface {
        HDC dc;
        HFONT font;
        HGDIOBJ prior;
        Typeface(HDC context, int size, const wchar_t *name, bool italic = false)
            : dc(context), font(CreateFontW(-size, 0, 0, 0, FW_SEMIBOLD, italic, FALSE, FALSE,
                                            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                            ANTIALIASED_QUALITY, DEFAULT_PITCH, name)),
              prior(SelectObject(dc, font)) {}
        ~Typeface() {
            SelectObject(dc, prior);
            DeleteObject(font);
        }
    };
    int measure(const std::wstring &name) const {
        SIZE size{};
        GetTextExtentPoint32W(dc, name.c_str(), int(name.size()), &size);
        return int(size.cx);
    }
    void sign(std::wstring title, std::wstring artist, int start, bool crown) {
        for (auto *value : {&title, &artist})
            for (auto &c : *value)
                if (c == L'\r' || c == L'\n')
                    c = L' ';
        bool pair = !title.empty() && !artist.empty();
        int gap = pair ? 138 : 0;
        int maxText = int(width * (crown ? .74 : .86)) - gap;
        SetTextCharacterExtra(dc, 4);
        for (int size = start; size >= 72; size -= 4) {
            Typeface font(dc, size, L"Segoe UI Semibold");
            int a = measure(title), b = measure(artist);
            if (a + b > maxText && size > 75)
                continue;
            a = std::min(a, std::max(maxText * 56 / 100, maxText - b));
            b = std::min(b, maxText - a);
            int x = (width - a - b - gap) / 2;
            auto draw = [&](const std::wstring &s, int pos, int len) {
                RECT rect{pos, 0, pos + len + 2, height};
                DrawTextW(dc, s.c_str(), int(s.size()), &rect,
                          DT_NOPREFIX | DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS);
            };
            draw(title, x, a);
            if (pair)
                draw(L"\u00b7", x + a + (gap - measure(L"\u00b7")) / 2, gap);
            draw(artist, x + a + gap, b);
            break;
        }
    }
    void lyrics(const std::wstring &text) {
        if (text.empty())
            return;
        constexpr UINT flags = DT_NOPREFIX | DT_CENTER | DT_WORDBREAK | DT_EDITCONTROL;
        for (int size = 114; size >= 30; size -= 4) {
            Typeface font(dc, size, L"Segoe UI Semibold");
            RECT box{64, 0, width - 64, height};
            int h = DrawTextW(dc, text.c_str(), int(text.size()), &box, flags | DT_CALCRECT);
            if ((h > height - 120 || box.right > width - 64) && size > 30)
                continue;
            box = {64, std::max(0, (height - h) / 2), width - 64, height};
            DrawTextW(dc, text.c_str(), int(text.size()), &box, flags | DT_END_ELLIPSIS);
            break;
        }
    }
    static void backline(uint8_t *out) {
        Ink badge(256, 80);
        for (int i = 0; i < 2; i++) {
            badge.clear();
            Typeface font(badge.dc, i ? 61 : 56, i ? L"Arial" : L"Segoe Script", true);
            RECT r{0, 0, 256, 80};
            DrawTextW(badge.dc, i ? L"aguilar" : L"Marshall", -1, &r,
                      DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            badge.output(out + i * 256 * 80, 256);
        }
    }
};
} // namespace live
