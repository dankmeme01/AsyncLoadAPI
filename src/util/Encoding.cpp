#include <AsyncLoad/util/Encoding.hpp>
#ifdef GEODE_IS_WINDOWS

#include <asp/fs/Path.hpp>
#include <Windows.h>

namespace AsyncLoad {

static bool isAscii(std::string_view s) {
    return std::ranges::all_of(s, [](char c) {
        return static_cast<unsigned char>(c) < 128;
    });
}

bool ConverterBase::_detail_to_acp() {
    // most common case is ascii: do a quick check and skip any conversion
    if (isAscii(this->view())) {
        return true;
    }

    auto wide = asp::fs::PathView{m_view}.native();
    int size = WideCharToMultiByte(CP_ACP, 0, wide.data(), (int)wide.size(), nullptr, 0, nullptr, nullptr);
    if (size == 0) {
        geode::log::error("Failed to convert string '{}' from UTF-8 to ACP: error {}", m_view, GetLastError());
        return false;
    }

    std::string result(size, '\0');
    WideCharToMultiByte(CP_ACP, 0, wide.data(), (int)wide.size(), result.data(), size, nullptr, nullptr);

    this->assignOwned(std::move(result));
    return true;
}

bool ConverterBase::_detail_to_utf8() {
    // most common case is ascii: do a quick check and skip any conversion
    if (isAscii(this->view())) {
        return true;
    }

    auto result = asp::fs::Path::fromSystemEncodingResult(m_view);
    if (!result) {
        geode::log::error("Failed to convert string '{}' from ACP to UTF-8: {}", m_view, result.unwrapErr());
        return false;
    }

    this->assignOwned(std::move(result).unwrap().string());
    return true;
}

}

#endif