#pragma once
#include "util/config.hpp"
#include "util/SmartPBO.hpp"
#include "SpriteFrames.hpp"
#include "Images.hpp"
#include "Task.hpp"
#include "util/EventDefine.hpp"
#include <Geode/utils/cocos.hpp>
#include <Geode/utils/terminate.hpp>

namespace AsyncLoad {

struct AL_DLL ImageLoadParams {
    using Callback = geode::Function<void(geode::Result<RawImage>)>;
    /// Never change this.
    uint32_t _structVersion = 1;

    /// The path to the image file to load asynchronously.
    /// If 'isFullPath' is 'true' (by default is 'false'), the path is assumed to be a full path.
    geode::ZStringView path;
    bool isFullPath = false;

    /// The byte chunk to use for loading the image, in a format like PNG or WEBP (support depends on whether ImagePlus is installed).
    /// If this is not empty, then this is used over the path.
    CachedBufferChunk data;

    Callback callback;
};

struct AL_DLL TextureLoadParams {
    using Callback = geode::Function<void(
        geode::Result<geode::Ref<cocos2d::CCTexture2D>>
    )>;
    /// Never change this.
    uint32_t _structVersion = 1;

    /// The path to the image file to load asynchronously.
    /// If 'isFullPath' is 'true' (by default is 'false'), the path is assumed to be a full path.
    /// This will chain the image load operation followed by the texture load.
    std::string_view path;
    bool isFullPath = false;

    /// The CCImage to use for the texture. If not null, then this is used over the path.
    cocos2d::CCImage* image = nullptr;

    /// The raw image to use for the texture. If not null, then this is used over the path and the CCImage.
    std::optional<RawImage> rawImage;

    Callback callback;
};

struct AL_DLL SpriteFramesLoadParams {
    using Callback = geode::Function<void(
        geode::Result<SpriteFrameData>
    )>;
    /// Never change this.
    uint32_t _structVersion = 1;

    /// The path to the plist file to load asynchronously.
    /// If 'isFullPath' is 'true' (by default is 'false'), the path is assumed to be a full path.
    std::string_view path;
    bool isFullPath = false;

    /// The raw data of the plist file.
    /// On Apple systems, this is assumed to be a binary plist format. Everywhere else, it is XML data.
    CachedBufferChunk data;

    /// Frames to ignore
    std::unordered_set<std::string> ignoreFrames;

    Callback callback;
};

enum class SpritesheetMergeBehavior {
    /// Use the default behavior, which depends on two variables:
    /// 1. If no texture packs are added, no merging is done
    /// 2. Merging is done depending on the mod setting "Merge Candidate Sheets" (default: true)
    Default,
    /// Always merge plists
    Always,
    /// Never merge plists
    Never,
};

struct LoadedSpritesheet {
    /// If this is true, no loading was done because the spritesheet is already considered loaded in sprite frame cache.
    /// Other members will be null or empty.
    bool skipped = false;

    /// This will be the canonical texture that's used when loading this spritesheet, and is always set unless loading was skipped.
    /// When merge policy is Never, or merging otherwise did not occur (no texture packs or no merge candidates),
    /// this will be the actual texture used for all frames from this spritesheet.
    geode::Ref<cocos2d::CCTexture2D> texture;

    /// These are the candidate textures that were also loaded during the process of spritesheet merging.
    /// There are two possible states for this vector:
    /// 1. Empty: if merging did not happen or there were no candidates to merge
    /// 2. >= 2 elements: if merging happened, the canonical texture (`texture` field) is put as first element, and other candidates go after.
    std::vector<geode::Ref<cocos2d::CCTexture2D>> candidateTextures;
};

using LoadSpritesheetCallback = geode::Function<void(geode::Result<LoadedSpritesheet>)>;

struct BudgetGrant {
    ~BudgetGrant() {
        this->_return();
    }

    BudgetGrant(BudgetGrant&& other) noexcept : m_value(std::exchange(other.m_value, 0)) {}
    BudgetGrant& operator=(BudgetGrant&& other) noexcept {
        if (this != &other) {
            this->_return();
            m_value = std::exchange(other.m_value, 0);
        }
        return *this;
    }

private:
    uint64_t m_value;
    friend class ALManager;

    BudgetGrant(uint64_t value) : m_value(value) {}

    void _return();
};

struct PendingBudgetGrant {
    struct State {
        std::optional<BudgetGrant> grant;
    };

    std::shared_ptr<State> grant;

    bool fulfilled() const {
        return grant->grant.has_value();
    }
};

class AL_DLL ALManager final {
public:
    struct Impl;

    /// TODO: forgot to make `get` an event export in v1, so this exists as a temp helper
    /// In a future version we replace `get` with this but that breaks abi
    AL_EXPORT_MEMBER_STATIC(ALManager*, getInstance, (), ());

#ifndef AL_CAN_LINK
    static ALManager& get() {
        auto ptr = getInstance();
        if (!ptr) {
            geode::utils::terminate("Tried calling ALManager::get when AsyncLoad is not loaded");
        }

        return *ptr;
    }
#else
    static ALManager& get();
#endif

    ALManager(const ALManager&) = delete;
    ALManager& operator=(const ALManager&) = delete;
    ALManager(ALManager&&) = delete;
    ALManager& operator=(ALManager&&) = delete;

    ~ALManager();

    // Submission APIs - low-level APIs for high control.
    // They are fully thread-safe, and enqueue operations to happen in the background, giving you a handle to cancel it and letting you pass a callback.
    // They do not interact with any caches. For a slightly higher level API that will use cocos caches, see ALManager::loadXXXX APIs.

    /// Begins to load an image in the background and invokes the given callback on main thread when done or errored.
    AL_EXPORT_MEMBER(ALManager, TaskHandle, submitImageLoad, (ImageLoadParams&& params), (this, std::move(params)));

    /// Begins to load a texture in the background and invokes the given callback on main thread when done or errored.
    AL_EXPORT_MEMBER(ALManager, TaskHandle, submitTextureLoad, (TextureLoadParams&& params), (this, std::move(params)));

    /// Begins to load sprite frames from a .plist file in the background and invokes the given callback on main thread when done or errored.
    /// This does not load the actual texture of the spritesheet, only the sprite frames. Use submitTextureLoad() for that.
    AL_EXPORT_MEMBER(ALManager, TaskHandle, submitSpriteFramesLoad, (SpriteFramesLoadParams&& params), (this, std::move(params)));

    /// This function may be called at any time to push forward any pending asynchronous tasks that are waiting for the main thread.
    /// Note: this MUST only be called from the thread owning the OpenGL context, otherwise behavior is undefined.
    /// This is useful when you are blocking the main thread for a while to wait for resources to load,
    /// or if you are rewriting the game core loop and want to make it so the game actually does work instead of sleeping between frames.
    AL_EXPORT_MEMBER(ALManager, void, lendMainThread, (), (this));

    /// Enqueues the task to be polled by a worker thread or the main thread again soon.
    /// This should not be used generally, only if you are implementing a custom task type and using `Suspend` as the result for asynchronous waiting.
    void enqueueSuspendedTask(TaskHandle handle, bool mainThread = false);

    SmartPBO requestPBO(size_t capacity);
    void returnPBO(SmartPBO pbo);

    std::optional<BudgetGrant> requestMemoryBudget(uint64_t bytes);
    PendingBudgetGrant requestMemoryBudgetOrWait(uint64_t bytes, TaskHandle handle);

    AL_EXPORT_MEMBER(ALManager, void, _returnMemoryBudget, (uint64_t value), (this, value));

private:
    std::unique_ptr<Impl> m_impl;

    ALManager();
};

inline void BudgetGrant::_return() {
    if (m_value) ALManager::get()._returnMemoryBudget(m_value);
    m_value = 0;
}

// The functions below are for the event based API, which can be used without linking to the mod, unlike ALManager

// High-level load APIs - high-level safe APIs that will use caches
// Note that those may invoke the given callback *instantly* if cache is available.
// In that case, they may return a blank TaskHandle.

/// Creates a CCTexture2D from the image at the given path, invokes callback on main thread when done or errored.
/// Uses CCTextureCache to skip loading if the texture is already loaded.
/// Due to the use of cache, this function is NOT thread safe. Use lower-level alternatives for speed & thread-safety.
///
/// If another task with the same `path` value is already in progress, this does not spawn a duplicate task to load it again.
/// Instead, it will join that task and invoke the callback when that task is done.
///
/// NOTE: if the texture exists in cache, this will never invoke the callback immediately.
/// There is a guarantee that the callback will be invoked to run as soon as possible (usually next frame, on main thread),
/// and if that is not enough, you can use `loadTextureEager`.
AL_EXPORT(TaskHandle, loadTexture, (
    std::string_view path,
    TextureLoadParams::Callback callback,
    bool fullPath = false
), (path, std::move(callback), fullPath));

/// Like `loadTexture`, but if the texture is already in cache, the callback will be invoked immediately,
/// and the returned handle will be empty.
AL_EXPORT(TaskHandle, loadTextureEager, (
    std::string_view path,
    TextureLoadParams::Callback callback,
    bool fullPath = false
), (path, std::move(callback), fullPath));

/// Loads a spritesheet file by the given name, invokes callback on main thread when done or errored.
/// This loads the appropriate .png and .plist files in parallel and uses caches to avoid excessive loading.
/// You must pass the name without any extension to this function, e.g. `GJ_GameSheet_01`.
/// Due to the use of cache, this function is NOT thread safe. Use lower-level alternatives for speed & thread-safety.
///
/// If the same sheet is already being loaded, this does not spawn a duplicate task to load it again.
/// Instead, it will join that task and invoke the callback when that task is done.
AL_EXPORT(TaskHandle, loadSpritesheet, (
    std::string_view name,
    LoadSpritesheetCallback callback,
    SpritesheetMergeBehavior mergeBehavior = SpritesheetMergeBehavior::Default
), (name, std::move(callback), mergeBehavior));

/// Like `loadSpritesheet`, but if the spritesheet is already in cache, the callback will be invoked immediately,
/// and the returned handle will be empty.
AL_EXPORT(TaskHandle, loadSpritesheetEager, (
    std::string_view name,
    LoadSpritesheetCallback callback,
    SpritesheetMergeBehavior mergeBehavior = SpritesheetMergeBehavior::Default
), (name, std::move(callback), mergeBehavior));

/// Asynchronously loads the texture by the given path (must be a `.png` file) and puts it into `CCTextureCache`.
/// The path need not to be a full path, if it's a relative path it will be resolved using fullPathForFilename.
/// If the texture is already cached, succeeds and does nothing. If the mod is not loaded, returns an error.
/// If the texture fails to load, the error is swallowed. To be able to handle errors or know when the texture finishes loading,
/// use `loadTexture` instead.
///
/// This function is a very high level, one-shot API for mods that want to preload certain resources
/// on game launch, to avoid lagspikes when using `CCSprite::create` some time later.
AL_EXPORT(geode::Result<>, preload, (std::string_view path), (path));

/// Gets a CCTexture2D from the texture cache by the given path. Not thread-safe.
/// The path may or may not end with the `.png` extension.
/// The path does not need to be a full path, it will be resolved using fullPathForFilename.
AL_EXPORT(geode::Ref<cocos2d::CCTexture2D>, getTexture, (std::string_view path), (path));

}
