#pragma once
#include <Geode/utils/ZStringView.hpp>
#include "EventDefine.hpp"

namespace AsyncLoad {

template <typename T, typename D = std::decay_t<T>>
concept IsStringLike =
    std::is_same_v<D, std::string>
    || std::is_same_v<D, std::string_view>
    || std::is_same_v<D, geode::ZStringView>
    || std::is_same_v<D, const char*>
    || std::is_same_v<D, char*>;

struct ConverterBase {
    template <IsStringLike T, typename D = std::decay_t<T>>
    ConverterBase(T&& t) {
        if constexpr (std::is_same_v<T, std::string>) {
            // owned rvalue string
            this->assignOwned(std::forward<T>(t));
        } else if constexpr (std::is_same_v<D, std::string_view>) {
            // not owned - string view
            this->assignView(std::forward<T>(t), false);
        } else {
            // not owned - string ref or a null terminated c string
            auto view = std::string_view{std::forward<T>(t)};
            this->assignView(view, true);
        }
    }

    ConverterBase(const ConverterBase&) = delete;
    ConverterBase& operator=(const ConverterBase&) = delete;
    ConverterBase(ConverterBase&&) = delete;
    ConverterBase& operator=(ConverterBase&&) = delete;

    std::string take() {
        if (m_owned.empty()) {
            return std::string{m_view};
        } else {
            return std::move(m_owned);
        }
    }

    std::string_view view() const {
        return m_view;
    }

    geode::ZStringView zstr() {
        if (m_nullTerminated) {
            // NOLINTNEXTLINE(bugprone-suspicious-stringview-data-usage)
            return geode::ZStringView{m_view.data()};
        }

        // we have to null terminate
        if (m_owned.empty()) {
            this->assignOwned(std::string{m_view});
        }

        return m_owned;
    }

    bool empty() const {
        return m_view.empty();
    }

    bool errored() const {
        return m_errored;
    }

#ifdef GEODE_IS_WINDOWS
    AL_EXPORT_MEMBER(ConverterBase, bool, _detail_to_utf8, (), (this));
    AL_EXPORT_MEMBER(ConverterBase, bool, _detail_to_acp, (), (this));
#else
    bool _detail_to_utf8() {
        return true;
    }

    bool _detail_to_acp() {
        return true;
    }
#endif

protected:
    std::string m_owned;      // < only non-empty when holding an owned string
    std::string_view m_view;  // < always non-empty unless constructed with empty path
    bool m_nullTerminated = false;
    bool m_errored = false;

    void assignOwned(std::string&& s) {
        m_owned = std::move(s);
        m_view = m_owned;
        m_nullTerminated = true;
    }

    void assignView(std::string_view s, bool nullTerminated = false) {
        m_owned.clear();
        m_view = s;
        m_nullTerminated = nullTerminated;
    }
};

template <auto F>
struct Converter : ConverterBase {
    template <IsStringLike T>
    Converter(T&& t) : ConverterBase(std::forward<T>(t)) {
        if (this->empty()) {
            // do nothing
            return;
        }

        m_errored = !F(this);
    }
};

/// On Windows, converts string from UTF-8 to ACP codepage. On failure prints an error and returns the input unchanged.
/// On other platforms, returns unchanged
using ToAcp = Converter<[](auto self) {
    return self->_detail_to_acp();
}>;

/// On Windows, converts string from ACP codepage to UTF-8. On failure prints an error and returns the input unchanged.
/// On other platforms, returns unchanged
using ToUtf8 = Converter<[](auto self) {
    return self->_detail_to_utf8();
}>;

}
