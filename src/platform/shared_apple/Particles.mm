#include <AsyncLoad/Particles.hpp>
#include "PlistCommon.hpp"

namespace AsyncLoad {

static bool parseKey(ParticleData& out, std::string_view key, id valueNode) {
    bool invalid = false;
    auto keyHash = hashStringRuntime(key);
    switch (keyHash) {
        assign_case(out.totalParticles, "maxParticles");
        assign_case(out.duration, "duration");

        // angle
        assign_case(out.angle, "angle");
        assign_case(out.angleVar, "angleVariance");

        // blend function
        assign_case(out.blendFuncSrc, "blendFuncSource");
        assign_case(out.blendFuncDst, "blendFuncDestination");

        // start color
        assign_case(out.startColorR, "startColorRed");
        assign_case(out.startColorG, "startColorGreen");
        assign_case(out.startColorB, "startColorBlue");
        assign_case(out.startColorA, "startColorAlpha");

        // start color variance
        assign_case(out.startColorVarR, "startColorVarianceRed");
        assign_case(out.startColorVarG, "startColorVarianceGreen");
        assign_case(out.startColorVarB, "startColorVarianceBlue");
        assign_case(out.startColorVarA, "startColorVarianceAlpha");

        // finish color
        assign_case(out.endColorR, "finishColorRed");
        assign_case(out.endColorG, "finishColorGreen");
        assign_case(out.endColorB, "finishColorBlue");
        assign_case(out.endColorA, "finishColorAlpha");

        // finish color variance
        assign_case(out.endColorVarR, "finishColorVarianceRed");
        assign_case(out.endColorVarG, "finishColorVarianceGreen");
        assign_case(out.endColorVarB, "finishColorVarianceBlue");
        assign_case(out.endColorVarA, "finishColorVarianceAlpha");

        // particle size
        assign_case(out.startSize, "startParticleSize");
        assign_case(out.startSizeVar, "startParticleSizeVariance");
        assign_case(out.endSize, "finishParticleSize");
        assign_case(out.endSizeVar, "finishParticleSizeVariance");

        // position
        assign_case(out.sourcePosX, "sourcePositionx");
        assign_case(out.sourcePosY, "sourcePositiony");
        assign_case(out.posVarX, "sourcePositionVariancex");
        assign_case(out.posVarY, "sourcePositionVariancey");

        // spinning
        assign_case(out.startSpin, "rotationStart");
        assign_case(out.startSpinVar, "rotationStartVariance");
        assign_case(out.endSpin, "rotationEnd");
        assign_case(out.endSpinVar, "rotationEndVariance");

        // emitter mode
        assign_case(out.emitterMode, "emitterType");

        // Mode A: gravity
        assign_case(out.gravityX, "gravityx");
        assign_case(out.gravityY, "gravityy");
        assign_case(out.speed, "speed");
        assign_case(out.speedVar, "speedVariance");
        assign_case(out.radialAccel, "radialAcceleration");
        assign_case(out.radialAccelVar, "radialAccelVariance");
        assign_case(out.tangentialAccel, "tangentialAcceleration");
        assign_case(out.tangentialAccelVar, "tangentialAccelVariance");
        assign_case(out.rotationIsDir, "rotationIsDir");

        // Mode B: radius
        assign_case(out.startRadius, "maxRadius");
        assign_case(out.startRadiusVar, "maxRadiusVariance");
        assign_case(out.endRadius, "minRadius");
        assign_case(out.rotatePerSecond, "rotatePerSecond");
        assign_case(out.rotatePerSecondVar, "rotatePerSecondVariance");

        // lifespan
        assign_case(out.life, "particleLifespan");
        assign_case(out.lifeVar, "particleLifespanVariance");

        // texture
        assign_case(out.textureFileName, "textureFileName");
        assign_case(out.textureImageData, "textureImageData");

        // ignore unknown keys
        default: break;
    }

    return !invalid;
}

Result<ParticleData> parseParticleData(const void* data, size_t size, const ParticleParseOptions& options) {
    @autoreleasepool {
        NSData* nsData = [NSData dataWithBytesNoCopy:(void*)data length:size freeWhenDone:options.passBufferOwnership];
        NSError* error = nil;

        NSDictionary* root = [NSPropertyListSerialization
            propertyListWithData:nsData
            options:NSPropertyListImmutable
            format:nil
            error:&error
        ];
        if (error || !root) {
            return Err("NSPropertyList failed: {}", [[error localizedDescription] UTF8String]);
        }

        __block ParticleData particle{};
        __block bool invalid = false;

        [root enumerateKeysAndObjectsUsingBlock:^(NSString* key, id valueNode, BOOL* stop) {
            if (!parseKey(particle, to_view(key), valueNode)) {
                invalid = true;
            }
        }];

        particle.emissionRate = particle.totalParticles / particle.life;

        return Ok(std::move(particle));
    }
}

}
