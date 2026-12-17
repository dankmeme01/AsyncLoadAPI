#pragma once

// Custom parsing for plist files containing cocos2d particles for CCParticleSystem

#include <Geode/Result.hpp>
#include <cocos2d.h>
#include <asp/iter.hpp>
#include "util/EventDefine.hpp"
#include "util/config.hpp"

namespace AsyncLoad {

struct ParticleData {
    // Counts & timing
    int totalParticles = 0;
    float duration = 0.0f;
    float life = 0.0f;
    float lifeVar = 0.0f;
    float emissionRate = 0.0f;

    // Emission angle & source position
    float angle = 0.0f;
    float angleVar = 0.0f;
    float sourcePosX = 0.0f;
    float sourcePosY = 0.0f;
    float posVarX = 0.0f;
    float posVarY = 0.0f;

    // Blend mode
    int blendFuncSrc = 0;
    int blendFuncDst = 0;

    // Particle size & spin
    float startSize = 0.0f;
    float startSizeVar = 0.0f;
    float endSize = 0.0f;
    float endSizeVar = 0.0f;
    float startSpin = 0.0f;
    float startSpinVar = 0.0f;
    float endSpin = 0.0f;
    float endSpinVar = 0.0f;

    // Start & finish colors
    float startColorR = 0.0f;
    float startColorG = 0.0f;
    float startColorB = 0.0f;
    float startColorA = 0.0f;
    float startColorVarR = 0.0f;
    float startColorVarG = 0.0f;
    float startColorVarB = 0.0f;
    float startColorVarA = 0.0f;

    float endColorR = 0.0f;
    float endColorG = 0.0f;
    float endColorB = 0.0f;
    float endColorA = 0.0f;
    float endColorVarR = 0.0f;
    float endColorVarG = 0.0f;
    float endColorVarB = 0.0f;
    float endColorVarA = 0.0f;

    // Emitter mode (e.g., kCCParticleModeGravity vs. kCCParticleModeRadius)
    int emitterMode = 0;

    // Mode A: Gravity mode
    float gravityX = 0.0f;
    float gravityY = 0.0f;
    float speed = 0.0f;
    float speedVar = 0.0f;
    float radialAccel = 0.0f;
    float radialAccelVar = 0.0f;
    float tangentialAccel = 0.0f;
    float tangentialAccelVar = 0.0f;
    bool rotationIsDir = false;

    // Mode B: Radius mode
    float startRadius = 0.0f;
    float startRadiusVar = 0.0f;
    float endRadius = 0.0f;
    float endRadiusVar = 0.0f;
    float rotatePerSecond = 0.0f;
    float rotatePerSecondVar = 0.0f;

    // Texture reference
    std::string textureFileName;
    // Inline base64 texture data
    std::string textureImageData;
};

struct ParticleParseOptions {
    bool passBufferOwnership = false;
};

AL_EXPORT(
    geode::Result<ParticleData>, parseParticleData,
    (const void* data, size_t size, const ParticleParseOptions& options = {}),
    (data, size, options)
);

/// Initializes an uninitialized CCParticleSystem with data parsed with `parseParticleData`.
AL_EXPORT(
    bool, initParticleSystem,
    (cocos2d::CCParticleSystem* system, const ParticleData& data, std::string_view dirName, bool disableScheduleUpdate = false),
    (system, data, dirName, disableScheduleUpdate)
);

}
