#pragma once
#include <Geode/Result.hpp>
#include <AsyncLoad/util/hash.hpp>
#include <AsyncLoad/util/Parse.hpp>
#include <pugixml.hpp>

using namespace geode::prelude;

// This is to ensure that Geode's pugixml header is not included
static_assert(std::is_trivially_destructible_v<pugi::xml_node>);

#define assign_or_bail(var, val) if (auto _res = (val)) { var = std::move(_res).value(); } else { return false; }
#define assign_case(var, keystr) case AL_STRING_HASH(keystr): { assign_or_bail(var, parseNode<decltype(var)>(valueNode)); } break;

namespace AsyncLoad {

template <typename T>
std::optional<T> parseNode(pugi::xml_node node) {
    auto str = node.child_value();

    if constexpr (std::is_same_v<T, float>) {
        return geode::utils::numFromString<float>(str).ok();
    } else if constexpr (std::is_same_v<T, int>) {
        return geode::utils::numFromString<int>(str).ok();
    } else if constexpr (std::is_same_v<T, bool>) {
        return std::string_view{node.name()} == "true";
    } else if constexpr (std::is_same_v<T, CCPoint> || std::is_same_v<T, CCSize>) {
        return parsePoint(str);
    } else if constexpr(std::is_same_v<T, CCRect>) {
        return parseRect(str);
    } else if constexpr(std::is_same_v<T, std::string>) {
        return std::string{str};
    } else {
        static_assert(std::is_void_v<T>, "unsupported type");
    }
}

struct ParsedXMLFile {
    pugi::xml_document doc;
    pugi::xml_node root; // the root <dict> inside <plist>
};

inline Result<ParsedXMLFile> parsePlistDict(const void* data, size_t size, bool passBufferOwnership = false) {
    ParsedXMLFile out{};

    pugi::xml_parse_result result;
    if (passBufferOwnership) {
        result = out.doc.load_buffer_inplace_own((void*)data, size);
    } else {
        result = out.doc.load_buffer_inplace((void*)data, size);
    }

    if (!result) {
        return Err("Failed to parse XML: {}", result.description());
    }

    pugi::xml_node plist = out.doc.child("plist");
    if (!plist) {
        return Err("Failed to find root <plist> node");
    }

    out.root = plist.child("dict");
    if (!out.root) {
        return Err("Failed to find root <dict> node");
    }

    return Ok(std::move(out));
}

}
