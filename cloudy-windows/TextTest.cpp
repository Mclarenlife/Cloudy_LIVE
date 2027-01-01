#include "WindowsText.hpp"
#include <cassert>
#include <array>
int main() {
    using namespace live;
    assert(wide("Cloudy \xe7\x8e\xb0\xe5\x9c\xba") == L"Cloudy \u73b0\u573a");
    Ink ink(1536, 896);
    std::vector<uint8_t> mask(1536 * 896);
    auto count = [&]() {
        ink.output(mask.data(), 1536);
        return std::count_if(mask.begin(), mask.end(), [](auto p) { return p > 80; });
    };
    ink.lyrics(L"\u73b0\u573a  Live music");
    assert(count() > 1000);
    ink.clear();
    assert(count() == 0);
    ink.sign(std::wstring(100, L'W'), L"Artist", 144, true);
    assert(count() > 1000);
    std::array<uint8_t, 2 * 256 * 80> labels{};
    Ink::backline(labels.data());
    for (int i = 0; i < 2; i++) {
        auto first = labels.begin() + i * 256 * 80;
        assert(std::count_if(first, first + 256 * 80, [](auto p) { return p > 80; }) > 300);
    }
}
