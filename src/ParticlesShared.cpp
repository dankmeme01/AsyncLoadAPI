#include <AsyncLoad/Particles.hpp>
#include <Geode/utils/base64.hpp>
#include <gtl/phmap.hpp>

using namespace geode::prelude;

static gtl::flat_hash_map<std::string, Ref<CCTexture2D>> g_textureCache;

namespace AsyncLoad {

static Ref<CCTexture2D> getTexture(const ParticleData& data, std::string_view dirName) {
    std::string textureName = data.textureFileName;

    size_t rpos = textureName.rfind('/');
    if (rpos != std::string::npos) {
        auto textureDir = data.textureFileName.substr(0, rpos + 1);
        if (!dirName.empty() && textureDir != dirName) {
            textureName = std::string{dirName} + textureName.substr(rpos + 1);
        }
    } else if (!dirName.empty()) {
        textureName = std::string{dirName} + textureName;
    }

    if (!textureName.empty()) {
        auto it = g_textureCache.find(textureName);
        if (it != g_textureCache.end()) {
            return it->second;
        }

        auto tc = CCTextureCache::get();
        if (auto texture = tc->addImage(textureName.c_str(), false)) {
            g_textureCache.emplace_hint(it, std::move(textureName), texture);
            return texture;
        }
    }

    // no texture name, fallback to inline textureImageData
    // this is never used by gd probably

    if (data.textureImageData.empty()) {
        return nullptr;
    }

    auto result = utils::base64::decode(data.textureImageData, utils::base64::Base64Variant::Url);
    if (!result) {
        log::error("Failed to decode base64 texture data: {}", result.unwrapErr());
        return nullptr;
    }

    auto gzipped = std::move(result).unwrap();

    std::unique_ptr<uint8_t[]> out;
    auto outlen = ZipUtils::ccInflateMemory(gzipped.data(), gzipped.size(), (uint8_t**)&out);
    if (!out) {
        log::error("Failed to decompress base64 texture data for particle");
        return nullptr;
    }

    auto image = Ref<CCImage>::adopt(new CCImage());
    if (!image->initWithImageData(out.get(), outlen)) {
        log::error("Failed to initialize image for particle");
        return nullptr;
    }

    auto tex = CCTextureCache::get()->addUIImage(image, textureName.c_str());
    if (!tex) {
        log::error("Failed to create texture for particle");
        return nullptr;
    }

    return tex;
}

bool initParticleSystem(CCParticleSystem* system, const ParticleData& data, std::string_view dirName, bool disableScheduleUpdate) {
    if (!system->initWithTotalParticles(data.totalParticles, disableScheduleUpdate)) {
        return false;
    }

    system->m_fAngle = data.angle;
    system->m_fAngleVar = data.angleVar;
    system->m_fDuration = data.duration;

    system->m_tBlendFunc.src = data.blendFuncSrc;
    system->m_tBlendFunc.dst = data.blendFuncDst;

    system->m_tStartColor.r = data.startColorR;
    system->m_tStartColor.g = data.startColorG;
    system->m_tStartColor.b = data.startColorB;
    system->m_tStartColor.a = data.startColorA;

    system->m_tStartColorVar.r = data.startColorVarR;
    system->m_tStartColorVar.g = data.startColorVarG;
    system->m_tStartColorVar.b = data.startColorVarB;
    system->m_tStartColorVar.a = data.startColorVarA;

    system->m_tEndColor.r = data.endColorR;
    system->m_tEndColor.g = data.endColorG;
    system->m_tEndColor.b = data.endColorB;
    system->m_tEndColor.a = data.endColorA;

    system->m_tEndColorVar.r = data.endColorVarR;
    system->m_tEndColorVar.g = data.endColorVarG;
    system->m_tEndColorVar.b = data.endColorVarB;
    system->m_tEndColorVar.a = data.endColorVarA;

    system->m_fStartSize = data.startSize;
    system->m_fStartSizeVar = data.startSizeVar;
    system->m_fEndSize = data.endSize;
    system->m_fEndSizeVar = data.endSizeVar;

    system->setPosition({data.sourcePosX, data.sourcePosY});
    system->m_tPosVar.x = data.posVarX;
    system->m_tPosVar.y = data.posVarY;

    system->m_fStartSpin = data.startSpin;
    system->m_fStartSpinVar = data.startSpinVar;
    system->m_fEndSpin = data.endSpin;
    system->m_fEndSpinVar = data.endSpinVar;

    system->m_nEmitterMode = data.emitterMode;

    if (data.emitterMode == kCCParticleModeGravity) {
        system->modeA.gravity.x = data.gravityX;
        system->modeA.gravity.y = data.gravityY;
        system->modeA.speed = data.speed;
        system->modeA.speedVar = data.speedVar;
        system->modeA.radialAccel = data.radialAccel;
        system->modeA.radialAccelVar = data.radialAccelVar;
        system->modeA.tangentialAccel = data.tangentialAccel;
        system->modeA.tangentialAccelVar = data.tangentialAccelVar;
        system->modeA.rotationIsDir = data.rotationIsDir;
    } else if (data.emitterMode == kCCParticleModeRadius) {
        system->modeB.startRadius = data.startRadius;
        system->modeB.startRadiusVar = data.startRadiusVar;
        system->modeB.endRadius = data.endRadius;
        system->modeB.endRadiusVar = data.endRadiusVar;
        system->modeB.rotatePerSecond = data.rotatePerSecond;
        system->modeB.rotatePerSecondVar = data.rotatePerSecondVar;
    } else {
        log::error("Unknown emitter mode: {}", data.emitterMode);
        return false;
    }

    system->m_fLife = data.life;
    system->m_fLifeVar = data.lifeVar;
    system->m_fEmissionRate = system->m_uTotalParticles / system->m_fLife;

    if (system->m_pBatchNode) {
        return true;
    }

    // init internal texture
    system->m_bOpacityModifyRGB = false;

    auto tex = getTexture(data, dirName);
    if (!tex) {
        return false;
    }

    system->setTexture(tex);
    return true;
}

}

$on_game(TexturesUnloaded) {
    g_textureCache.clear();
}
