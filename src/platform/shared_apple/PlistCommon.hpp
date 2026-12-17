#pragma once
#include <AsyncLoad/util/hash.hpp>
#include <AsyncLoad/util/Parse.hpp>
#include <Geode/Geode.hpp>
#include <optional>

#define CommentType CommentTypeDummy
#import <Foundation/Foundation.h>
#undef CommentType

using namespace geode::prelude;

namespace AsyncLoad {

// Helper to convert NSString to string_view without copying
static inline std::string_view to_view(NSString* s) {
    if (!s) return {};
    return std::string_view([s UTF8String], [s lengthOfBytesUsingEncoding:NSUTF8StringEncoding]);
}

template <typename T>
std::optional<T> parseNode(id node) {
    if (!node) return std::nullopt;

    if constexpr (std::is_same_v<T, float>) {
        return [node floatValue];
    } else if constexpr (std::is_same_v<T, int>) {
        return [node intValue];
    } else if constexpr (std::is_same_v<T, bool>) {
        return (bool)[node boolValue];
    } else if constexpr (std::is_same_v<T, CCPoint> || std::is_same_v<T, CCSize> || std::is_same_v<T, CCRect>) {
        if ([node isKindOfClass:[NSString class]]) {
            if constexpr (std::is_same_v<T, CCRect>) return parseRect(to_view(node));
            else return parsePoint(to_view(node));
        }
    }
    return std::nullopt;
}

}

#define assign_or_bail(var, val) if (auto _res = (val)) { var = std::move(_res).value(); } else { invalid = true; }
#define assign_case(var, keystr) case AL_STRING_HASH(keystr): { assign_or_bail(var, parseNode<decltype(var)>(valueNode)); } break;
