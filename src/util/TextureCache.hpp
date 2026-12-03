#pragma once
#include <cocos2d.h>
#include <AsyncLoad/util/Encoding.hpp>

namespace AsyncLoad {

/// Simple texture cache helpers, they expect UTF-8 and properly convert

template <typename T>
inline auto getCachedTexture(T&& fullPath) {
    ToAcp acp{std::forward<T>(fullPath)};
    return (cocos2d::CCTexture2D*) cocos2d::CCTextureCache::get()->m_pTextures->objectForKey(acp.take());
}

template <typename T>
inline void setCachedTexture(T&& fullPath, cocos2d::CCTexture2D* texture) {
    // use ACP as cache key, not utf8
    ToAcp acp{std::forward<T>(fullPath)};
    cocos2d::CCTextureCache::get()->m_pTextures->setObject(texture, acp.take());
}

}
