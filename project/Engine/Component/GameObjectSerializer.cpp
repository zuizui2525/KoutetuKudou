#include "Engine/Component/GameObjectSerializer.h"
#include "Engine/Component/GameObject.h"
#include "Engine/Base/Utils/UUIDUtility.h"
#include "Engine/Component/Components/MeshRendererComponent.h"
#include "Engine/Component/Components/SpriteRendererComponent.h"
#include "Engine/Component/Components/BoxColliderComponent.h"
#include "Engine/Component/Components/SphereColliderComponent.h"
#include "Engine/Component/Components/AudioSourceComponent.h"
#include "Engine/Component/Components/ParticleEffectComponent.h"
#include "Engine/Component/Components/GPUParticleComponent.h"
#include "Engine/Component/Components/CameraComponent.h"
#include "Engine/Component/Components/LightComponent.h"
#include "Engine/Component/Components/TextRenderer2DComponent.h"
#include "Engine/Component/Components/TextRenderer3DComponent.h"
#include "Engine/Component/Components/RotatorComponent.h"
#include "Engine/Component/Components/SinOscillatorComponent.h"
#include "Engine/Component/Components/BlinkComponent.h"
#include "Engine/Component/Components/CameraOrbitComponent.h"
#include "Engine/Component/ScriptComponent.h"
#include "Engine/Component/ScriptRegistry.h"
#include "Scripts/Player/PlayerControllerScript.h"
#include "Scripts/Stage/SkydomeScript.h"
#include "Scripts/Stage/MapRendererScript.h"
#include <cstdio>
#include <sstream>

namespace {
    // 共通数値・次元定数
    constexpr float kZero = 0.0f;
    constexpr float kOne = 1.0f;
    constexpr size_t kVector2Dimension = 2;
    constexpr size_t kVector3Dimension = 3;
    constexpr size_t kVector4Dimension = 4;
    constexpr int kIndentStep = 2;
    constexpr Vector2 kZeroVec2 = { 0.0f, 0.0f };
    constexpr Vector2 kOneVec2 = { 1.0f, 1.0f };
    constexpr Vector3 kZeroVec3 = { 0.0f, 0.0f, 0.0f };
    constexpr Vector3 kOneVec3 = { 1.0f, 1.0f, 1.0f };
    constexpr Vector4 kWhiteColor = { 1.0f, 1.0f, 1.0f, 1.0f };
    constexpr Vector4 kBlackColor = { 0.0f, 0.0f, 0.0f, 1.0f };

    // コンポーネント別デフォルト復元値定数
    constexpr int kDefaultMeshType = 0;
    constexpr int kDefaultLightingMode = 1;
    constexpr float kDefaultShininess = 30.0f;
    constexpr float kDefaultEnvCoefficient = 1.0f;

    constexpr int kDefaultSpriteShapeType = 0;
    constexpr Vector2 kDefaultSpriteSize = { 100.0f, 100.0f };
    constexpr float kDefaultSpriteRadius = 50.0f;
    constexpr float kDefaultSpriteInnerRadius = 35.0f;
    constexpr Vector2 kDefaultLineEnd = { 150.0f, 0.0f };
    constexpr float kDefaultLineThickness = 4.0f;

    constexpr float kDefaultSphereColliderRadius = 0.5f;
    constexpr float kDefaultWireThickness = 0.03f;

    constexpr float kDefaultAudioVolume = 1.0f;

    constexpr float kDefaultGpuSpawnRate = 50.0f;
    constexpr int kDefaultGpuBlendMode = 1;
    constexpr float kDefaultGpuBurstInterval = 2.0f;
    constexpr int kDefaultGpuBurstCount = 30;
    constexpr float kDefaultGpuLaunchHeight = 30.0f;
    constexpr float kDefaultGpuTextScale = 15.0f;

    constexpr float kDefaultCameraFov = 0.45f;
    constexpr float kDefaultCameraNearZ = 0.1f;
    constexpr float kDefaultCameraFarZ = 1000.0f;

    constexpr float kDefaultLightIntensity = 1.0f;
    constexpr float kDefaultLightRange = 10.0f;
    constexpr float kDefaultLightDecay = 1.0f;
    constexpr float kDefaultLightSpotAngle = 45.0f;
    constexpr float kDefaultLightSpotFalloffStart = 30.0f;

    constexpr float kDefaultText2DFontSize = 32.0f;
    constexpr int kDefaultText2DAlignment = 0;
    constexpr float kDefaultText3DFontSize = 48.0f;
    constexpr int kDefaultText3DAlignment = 1;
    constexpr float kDefaultText3DWorldScale = 0.02f;
    constexpr int kDefaultText3DLightingMode = 0;
    constexpr float kDefaultOutlineWidth = 2.0f;

    constexpr Vector3 kDefaultRotatorSpeed = { 0.0f, 0.5f, 0.0f };
    constexpr int kDefaultOscillatorTarget = 0;
    constexpr Vector3 kDefaultOscillatorAmplitude = { 0.0f, 10.0f, 0.0f };
    constexpr float kDefaultOscillatorFrequency = 2.0f;

    constexpr float kDefaultBlinkSpeed = 3.0f;
    constexpr float kDefaultBlinkMinAlpha = 0.15f;
    constexpr float kDefaultBlinkMaxAlpha = 1.0f;

    constexpr float kDefaultOrbitRadius = 25.0f;
    constexpr float kDefaultOrbitHeight = 4.0f;
    constexpr float kDefaultOrbitSpeed = 0.15f;

    constexpr float kDefaultPlayerMoveSpeed = 0.15f;
    constexpr float kDefaultSkydomeRotSpeed = 0.002f;

    std::string Trim(const std::string& str) {
        const size_t first = str.find_first_not_of(" \t\r\n");
        if (first == std::string::npos) return "";
        const size_t last = str.find_last_not_of(" \t\r\n");
        return str.substr(first, last - first + 1);
    }

    bool HasJsonKey(const std::string& block, const std::string& key) {
        return block.find("\"" + key + "\":") != std::string::npos;
    }

    float ExtractFloat(const std::string& block, const std::string& key, float defaultVal = kZero) {
        const std::string searchKey = "\"" + key + "\":";
        const size_t pos = block.find(searchKey);
        if (pos == std::string::npos) return defaultVal;

        size_t valStart = pos + searchKey.length();
        while (valStart < block.length() && (block[valStart] == ' ' || block[valStart] == '\t')) {
            ++valStart;
        }
        float val = defaultVal;
        if (sscanf_s(block.c_str() + valStart, "%f", &val) == 1) {
            return val;
        }
        return defaultVal;
    }

    int ExtractInt(const std::string& block, const std::string& key, int defaultVal = 0) {
        const std::string searchKey = "\"" + key + "\":";
        const size_t pos = block.find(searchKey);
        if (pos == std::string::npos) return defaultVal;

        size_t valStart = pos + searchKey.length();
        while (valStart < block.length() && (block[valStart] == ' ' || block[valStart] == '\t')) {
            ++valStart;
        }
        int val = defaultVal;
        if (sscanf_s(block.c_str() + valStart, "%d", &val) == 1) {
            return val;
        }
        return defaultVal;
    }

    bool ExtractBool(const std::string& block, const std::string& key, bool defaultVal = false) {
        const std::string searchKey = "\"" + key + "\":";
        const size_t pos = block.find(searchKey);
        if (pos == std::string::npos) return defaultVal;

        const size_t valStart = pos + searchKey.length();
        const size_t truePos = block.find("true", valStart);
        const size_t falsePos = block.find("false", valStart);
        const size_t commaPos = block.find_first_of(",}\r\n", valStart);

        if (truePos != std::string::npos && (commaPos == std::string::npos || truePos < commaPos)) {
            return true;
        }
        if (falsePos != std::string::npos && (commaPos == std::string::npos || falsePos < commaPos)) {
            return false;
        }
        return defaultVal;
    }

    std::vector<float> ParseFloatArray(const std::string& block, const std::string& key) {
        std::vector<float> values;
        const std::string searchKey = "\"" + key + "\":";
        const size_t pos = block.find(searchKey);
        if (pos == std::string::npos) return values;

        const size_t arrStart = block.find('[', pos);
        const size_t arrEnd = block.find(']', arrStart);
        if (arrStart == std::string::npos || arrEnd == std::string::npos) return values;

        const std::string arrContent = block.substr(arrStart + 1, arrEnd - arrStart - 1);
        std::stringstream ss(arrContent);
        std::string item;
        while (std::getline(ss, item, ',')) {
            const std::string trimmed = Trim(item);
            if (!trimmed.empty()) {
                try {
                    values.push_back(std::stof(trimmed));
                } catch (...) {
                    values.push_back(kZero);
                }
            }
        }
        return values;
    }

    Vector2 ExtractVector2(const std::string& block, const std::string& key, const Vector2& defaultVal = kZeroVec2) {
        const auto vals = ParseFloatArray(block, key);
        if (vals.size() >= kVector2Dimension) {
            return { vals[0], vals[1] };
        }
        return defaultVal;
    }

    Vector3 ExtractVector3(const std::string& block, const std::string& key, const Vector3& defaultVal = kZeroVec3) {
        const auto vals = ParseFloatArray(block, key);
        if (vals.size() >= kVector3Dimension) {
            return { vals[0], vals[1], vals[2] };
        }
        return defaultVal;
    }

    Vector4 ExtractVector4(const std::string& block, const std::string& key, const Vector4& defaultVal = kWhiteColor) {
        const auto vals = ParseFloatArray(block, key);
        if (vals.size() >= kVector4Dimension) {
            return { vals[0], vals[1], vals[2], vals[3] };
        }
        return defaultVal;
    }

    Transform ExtractOffsetTransform(const std::string& block) {
        Transform off{};
        off.translate = ExtractVector3(block, "offset_position", kZeroVec3);
        off.rotate = ExtractVector3(block, "offset_rotation", kZeroVec3);
        off.scale = ExtractVector3(block, "offset_scale", kOneVec3);
        return off;
    }

    void WriteVec2(std::ostringstream& oss, const Vector2& v) {
        oss << "[" << v.x << ", " << v.y << "]";
    }

    void WriteVec3(std::ostringstream& oss, const Vector3& v) {
        oss << "[" << v.x << ", " << v.y << ", " << v.z << "]";
    }

    void WriteVec4(std::ostringstream& oss, const Vector4& v) {
        oss << "[" << v.x << ", " << v.y << ", " << v.z << ", " << v.w << "]";
    }

    void WriteOffsetTransform(std::ostringstream& oss, const std::string& ind, const Transform& off) {
        oss << ind << "\"offset_position\": "; WriteVec3(oss, off.translate); oss << ",\n";
        oss << ind << "\"offset_rotation\": "; WriteVec3(oss, off.rotate); oss << ",\n";
        oss << ind << "\"offset_scale\": "; WriteVec3(oss, off.scale);
    }

    bool TrySerializeVisualComponent(std::ostringstream& oss, IComponent* comp, const std::string& ind) {
        if (auto* mr = dynamic_cast<MeshRendererComponent*>(comp)) {
            oss << ",\n";
            oss << ind << "\"mesh_type\": " << static_cast<int>(mr->GetMeshType()) << ",\n";
            oss << ind << "\"texture_key\": \"" << mr->GetTextureKey() << "\",\n";
            oss << ind << "\"model_key\": \"" << mr->GetModelKey() << "\",\n";
            oss << ind << "\"animation_key\": \"" << mr->GetAnimationKey() << "\",\n";
            oss << ind << "\"is_animation_playing\": " << (mr->IsAnimationPlaying() ? "true" : "false") << ",\n";
            oss << ind << "\"show_skeleton\": " << (mr->IsShowSkeleton() ? "true" : "false") << ",\n";
            oss << ind << "\"env_map_key\": \"" << mr->GetEnvMapKey() << "\",\n";
            oss << ind << "\"color\": "; WriteVec4(oss, mr->GetColor()); oss << ",\n";
            oss << ind << "\"lighting_mode\": " << mr->GetLightingMode() << ",\n";
            oss << ind << "\"shininess\": " << mr->GetShininess() << ",\n";
            oss << ind << "\"environment_coefficient\": " << mr->GetEnvironmentCoefficient() << ",\n";
            oss << ind << "\"uv_scale\": "; WriteVec2(oss, mr->GetUvScale()); oss << ",\n";
            WriteOffsetTransform(oss, ind, mr->GetOffset());
            return true;
        }
        if (auto* sr = dynamic_cast<SpriteRendererComponent*>(comp)) {
            oss << ",\n";
            oss << ind << "\"shape_type\": " << static_cast<int>(sr->GetShapeType()) << ",\n";
            oss << ind << "\"texture_key\": \"" << sr->GetTextureKey() << "\",\n";
            oss << ind << "\"size\": "; WriteVec2(oss, sr->GetSize()); oss << ",\n";
            oss << ind << "\"radius\": " << sr->GetRadius() << ",\n";
            oss << ind << "\"inner_radius\": " << sr->GetInnerRadius() << ",\n";
            oss << ind << "\"line_start\": "; WriteVec2(oss, sr->GetLineStart()); oss << ",\n";
            oss << ind << "\"line_end\": "; WriteVec2(oss, sr->GetLineEnd()); oss << ",\n";
            oss << ind << "\"thickness\": " << sr->GetLineThickness() << ",\n";
            oss << ind << "\"color\": "; WriteVec4(oss, sr->GetColor()); oss << ",\n";
            WriteOffsetTransform(oss, ind, sr->GetOffset());
            return true;
        }
        if (auto* tr2 = dynamic_cast<TextRenderer2DComponent*>(comp)) {
            oss << ",\n";
            oss << ind << "\"text\": \"" << tr2->GetText() << "\",\n";
            oss << ind << "\"font_name\": \"" << tr2->GetFontName() << "\",\n";
            oss << ind << "\"font_size\": " << tr2->GetFontSize() << ",\n";
            oss << ind << "\"color\": "; WriteVec4(oss, tr2->GetColor()); oss << ",\n";
            oss << ind << "\"alignment\": " << tr2->GetAlignment() << ",\n";
            oss << ind << "\"is_bold\": " << (tr2->IsBold() ? "true" : "false") << ",\n";
            oss << ind << "\"is_italic\": " << (tr2->IsItalic() ? "true" : "false") << ",\n";
            oss << ind << "\"enable_outline\": " << (tr2->IsOutlineEnabled() ? "true" : "false") << ",\n";
            oss << ind << "\"outline_color\": "; WriteVec4(oss, tr2->GetOutlineColor()); oss << ",\n";
            oss << ind << "\"outline_width\": " << tr2->GetOutlineWidth() << ",\n";
            oss << ind << "\"is_screen_space\": " << (tr2->IsScreenSpace() ? "true" : "false") << ",\n";
            WriteOffsetTransform(oss, ind, tr2->GetOffset());
            return true;
        }
        if (auto* tr3 = dynamic_cast<TextRenderer3DComponent*>(comp)) {
            oss << ",\n";
            oss << ind << "\"text\": \"" << tr3->GetText() << "\",\n";
            oss << ind << "\"font_name\": \"" << tr3->GetFontName() << "\",\n";
            oss << ind << "\"font_size\": " << tr3->GetFontSize() << ",\n";
            oss << ind << "\"color\": "; WriteVec4(oss, tr3->GetColor()); oss << ",\n";
            oss << ind << "\"alignment\": " << tr3->GetAlignment() << ",\n";
            oss << ind << "\"billboard_mode\": " << static_cast<int>(tr3->GetBillboardMode()) << ",\n";
            oss << ind << "\"world_scale\": " << tr3->GetWorldScale() << ",\n";
            oss << ind << "\"lighting_mode\": " << tr3->GetLightingMode() << ",\n";
            oss << ind << "\"is_bold\": " << (tr3->IsBold() ? "true" : "false") << ",\n";
            oss << ind << "\"is_italic\": " << (tr3->IsItalic() ? "true" : "false") << ",\n";
            oss << ind << "\"enable_outline\": " << (tr3->IsOutlineEnabled() ? "true" : "false") << ",\n";
            oss << ind << "\"outline_color\": "; WriteVec4(oss, tr3->GetOutlineColor()); oss << ",\n";
            oss << ind << "\"outline_width\": " << tr3->GetOutlineWidth() << ",\n";
            WriteOffsetTransform(oss, ind, tr3->GetOffset());
            return true;
        }
        return false;
    }

    bool TrySerializePhysicsAndAudioComponent(std::ostringstream& oss, IComponent* comp, const std::string& ind) {
        if (auto* bc = dynamic_cast<BoxColliderComponent*>(comp)) {
            oss << ",\n";
            oss << ind << "\"center\": "; WriteVec3(oss, bc->GetCenterOffset()); oss << ",\n";
            oss << ind << "\"size\": "; WriteVec3(oss, bc->GetSize()); oss << ",\n";
            oss << ind << "\"is_trigger\": " << (bc->IsTrigger() ? "true" : "false") << ",\n";
            oss << ind << "\"show_gizmo\": " << (bc->IsShowDebugGizmo() ? "true" : "false") << ",\n";
            oss << ind << "\"wire_thickness\": " << bc->GetGizmoWireThickness();
            return true;
        }
        if (auto* sc = dynamic_cast<SphereColliderComponent*>(comp)) {
            oss << ",\n";
            oss << ind << "\"center\": "; WriteVec3(oss, sc->GetCenterOffset()); oss << ",\n";
            oss << ind << "\"radius\": " << sc->GetRadius() << ",\n";
            oss << ind << "\"is_trigger\": " << (sc->IsTrigger() ? "true" : "false") << ",\n";
            oss << ind << "\"show_gizmo\": " << (sc->IsShowDebugGizmo() ? "true" : "false") << ",\n";
            oss << ind << "\"wire_thickness\": " << sc->GetGizmoWireThickness();
            return true;
        }
        if (auto* as = dynamic_cast<AudioSourceComponent*>(comp)) {
            oss << ",\n";
            oss << ind << "\"file_path\": \"" << as->GetFilePath() << "\",\n";
            oss << ind << "\"volume\": " << as->GetVolume() << ",\n";
            oss << ind << "\"loop\": " << (as->IsLoop() ? "true" : "false") << ",\n";
            oss << ind << "\"auto_play\": " << (as->IsAutoPlay() ? "true" : "false");
            return true;
        }
        return false;
    }

    bool TrySerializeEffectAndCameraComponent(std::ostringstream& oss, IComponent* comp, const std::string& ind) {
        if (auto* pe = dynamic_cast<ParticleEffectComponent*>(comp)) {
            oss << ",\n";
            oss << ind << "\"effect_name\": \"" << pe->GetEffectName() << "\",\n";
            oss << ind << "\"offset\": "; WriteVec3(oss, pe->GetOffset()); oss << ",\n";
            oss << ind << "\"loop\": " << (pe->IsLoop() ? "true" : "false") << ",\n";
            oss << ind << "\"auto_play\": " << (pe->IsAutoPlay() ? "true" : "false");
            return true;
        }
        if (auto* gpuComp = dynamic_cast<GPUParticleComponent*>(comp)) {
            oss << ",\n";
            oss << ind << "\"preset_name\": \"" << gpuComp->GetPresetName() << "\",\n";
            oss << ind << "\"texture_key\": \"" << gpuComp->GetTextureKey() << "\",\n";
            oss << ind << "\"offset\": "; WriteVec3(oss, gpuComp->GetOffset()); oss << ",\n";
            oss << ind << "\"auto_spawn\": " << (gpuComp->IsAutoSpawning() ? "true" : "false") << ",\n";
            oss << ind << "\"blend_mode\": " << static_cast<int>(gpuComp->GetBlendMode()) << ",\n";
            oss << ind << "\"is_loop\": " << (gpuComp->IsLoop() ? "true" : "false") << ",\n";
            oss << ind << "\"spawn_rate\": " << gpuComp->GetSpawnRate() << ",\n";
            oss << ind << "\"burst_interval\": " << gpuComp->GetBurstInterval() << ",\n";
            oss << ind << "\"burst_count\": " << gpuComp->GetBurstCount() << ",\n";
            oss << ind << "\"min_lifetime\": " << gpuComp->GetMinLifeTime() << ",\n";
            oss << ind << "\"max_lifetime\": " << gpuComp->GetMaxLifeTime() << ",\n";
            oss << ind << "\"gravity\": " << gpuComp->GetGravity() << ",\n";
            oss << ind << "\"start_color\": "; WriteVec4(oss, gpuComp->GetStartColor()); oss << ",\n";
            oss << ind << "\"end_color\": "; WriteVec4(oss, gpuComp->GetEndColor()); oss << ",\n";
            oss << ind << "\"firework_text\": \"" << gpuComp->GetFireworkText() << "\",\n";
            oss << ind << "\"launch_height\": " << gpuComp->GetLaunchHeight() << ",\n";
            oss << ind << "\"text_scale\": " << gpuComp->GetTextScale();
            return true;
        }
        if (auto* cam = dynamic_cast<CameraComponent*>(comp)) {
            oss << ",\n";
            oss << ind << "\"fov\": " << cam->GetFov() << ",\n";
            oss << ind << "\"near_z\": " << cam->GetNearZ() << ",\n";
            oss << ind << "\"far_z\": " << cam->GetFarZ() << ",\n";
            oss << ind << "\"is_main_camera\": " << (cam->IsMainCamera() ? "true" : "false") << ",\n";
            oss << ind << "\"use_target\": " << (cam->IsUseTarget() ? "true" : "false") << ",\n";
            oss << ind << "\"target\": "; WriteVec3(oss, cam->GetTarget());
            return true;
        }
        if (auto* light = dynamic_cast<LightComponent*>(comp)) {
            oss << ",\n";
            std::string lightTypeStr = "Directional";
            if (light->GetLightType() == LightComponent::LightType::Point) {
                lightTypeStr = "Point";
            } else if (light->GetLightType() == LightComponent::LightType::Spot) {
                lightTypeStr = "Spot";
            }
            oss << ind << "\"light_type\": \"" << lightTypeStr << "\",\n";
            oss << ind << "\"color\": "; WriteVec4(oss, light->GetColor()); oss << ",\n";
            oss << ind << "\"intensity\": " << light->GetIntensity() << ",\n";
            oss << ind << "\"range\": " << light->GetRange() << ",\n";
            oss << ind << "\"decay\": " << light->GetDecay() << ",\n";
            oss << ind << "\"spot_angle\": " << light->GetSpotAngle() << ",\n";
            oss << ind << "\"spot_falloff_start\": " << light->GetSpotFalloffStart();
            return true;
        }
        return false;
    }

    void SerializeBehaviorOrScriptComponent(std::ostringstream& oss, IComponent* comp, const std::string& ind) {
        if (auto* rot = dynamic_cast<RotatorComponent*>(comp)) {
            oss << ",\n";
            oss << ind << "\"rotation_speed\": "; WriteVec3(oss, rot->GetRotationSpeed());
        } else if (auto* osc = dynamic_cast<SinOscillatorComponent*>(comp)) {
            oss << ",\n";
            oss << ind << "\"target_property\": " << static_cast<int>(osc->GetTargetType()) << ",\n";
            oss << ind << "\"amplitude\": "; WriteVec3(oss, osc->GetAmplitude()); oss << ",\n";
            oss << ind << "\"frequency\": " << osc->GetFrequency() << ",\n";
            oss << ind << "\"phase\": " << osc->GetPhase();
        } else if (auto* blk = dynamic_cast<BlinkComponent*>(comp)) {
            oss << ",\n";
            oss << ind << "\"blink_speed\": " << blk->GetBlinkSpeed() << ",\n";
            oss << ind << "\"min_alpha\": " << blk->GetMinAlpha() << ",\n";
            oss << ind << "\"max_alpha\": " << blk->GetMaxAlpha();
        } else if (auto* co = dynamic_cast<CameraOrbitComponent*>(comp)) {
            oss << ",\n";
            oss << ind << "\"target_center\": "; WriteVec3(oss, co->GetTargetCenter()); oss << ",\n";
            oss << ind << "\"radius\": " << co->GetRadius() << ",\n";
            oss << ind << "\"height\": " << co->GetHeight() << ",\n";
            oss << ind << "\"orbit_speed\": " << co->GetOrbitSpeed();
        } else if (auto* script = dynamic_cast<ScriptComponent*>(comp)) {
            oss << ",\n";
            oss << ind << "\"script_name\": \"" << script->GetScriptName() << "\",\n";
            oss << ind << "\"target_uuid\": \"" << script->GetTargetUUID() << "\"";
            if (auto* pc = dynamic_cast<PlayerControllerScript*>(script)) {
                oss << ",\n";
                oss << ind << "\"move_speed\": " << pc->GetMoveSpeed();
            } else if (auto* sky = dynamic_cast<SkydomeScript*>(script)) {
                oss << ",\n";
                oss << ind << "\"rotation_speed\": " << sky->GetRotationSpeed() << ",\n";
                oss << ind << "\"color\": "; WriteVec4(oss, sky->GetColor()); oss << ",\n";
                oss << ind << "\"model_key\": \"" << sky->GetModelKey() << "\",\n";
                oss << ind << "\"texture_key\": \"" << sky->GetTextureKey() << "\"";
            } else if (auto* mapRenderer = dynamic_cast<MapRendererScript*>(script)) {
                oss << ",\n";
                oss << ind << "\"map_asset_path\": \"" << mapRenderer->GetMapAssetPath() << "\"";
            }
        }
    }

    void SerializeComponentBody(std::ostringstream& oss, IComponent* comp, const std::string& ind) {
        const std::string typeName = comp->GetComponentTypeName();
        oss << ind << "\"type\": \"" << typeName << "\"";

        if (TrySerializeVisualComponent(oss, comp, ind)) return;
        if (TrySerializePhysicsAndAudioComponent(oss, comp, ind)) return;
        if (TrySerializeEffectAndCameraComponent(oss, comp, ind)) return;
        SerializeBehaviorOrScriptComponent(oss, comp, ind);
    }

    bool TryDeserializeVisualComponent(GameObject* go, const std::string& type, const std::string& compBlock) {
        if (type == "MeshRenderer") {
            auto* mr = go->AddComponent<MeshRendererComponent>();
            mr->SetMeshType(static_cast<MeshRendererComponent::MeshType>(ExtractInt(compBlock, "mesh_type", kDefaultMeshType)));
            mr->SetTextureKey(GameObjectSerializer::ExtractString(compBlock, "texture_key", "white"));
            mr->SetModelKey(GameObjectSerializer::ExtractString(compBlock, "model_key", "cube"));
            mr->SetAnimationKey(GameObjectSerializer::ExtractString(compBlock, "animation_key", ""));
            mr->SetAnimationPlaying(ExtractBool(compBlock, "is_animation_playing", false));
            mr->SetShowSkeleton(ExtractBool(compBlock, "show_skeleton", false));
            const std::string envKey = HasJsonKey(compBlock, "env_map_key")
                ? GameObjectSerializer::ExtractString(compBlock, "env_map_key", "")
                : GameObjectSerializer::ExtractString(compBlock, "envmap_key", "");
            mr->SetEnvMapKey(envKey);
            mr->SetColor(ExtractVector4(compBlock, "color", kWhiteColor));
            mr->SetLightingMode(ExtractInt(compBlock, "lighting_mode", kDefaultLightingMode));
            mr->SetShininess(ExtractFloat(compBlock, "shininess", kDefaultShininess));
            const float envCoeff = HasJsonKey(compBlock, "environment_coefficient")
                ? ExtractFloat(compBlock, "environment_coefficient", kDefaultEnvCoefficient)
                : ExtractFloat(compBlock, "env_coefficient", kDefaultEnvCoefficient);
            mr->SetEnvironmentCoefficient(envCoeff);
            mr->SetUvScale(ExtractVector2(compBlock, "uv_scale", kOneVec2));
            mr->SetOffset(ExtractOffsetTransform(compBlock));
            return true;
        }
        if (type == "SpriteRenderer") {
            auto* sr = go->AddComponent<SpriteRendererComponent>();
            sr->SetShapeType(static_cast<SpriteRendererComponent::ShapeType>(
                ExtractInt(compBlock, "shape_type", kDefaultSpriteShapeType)));
            sr->SetTextureKey(GameObjectSerializer::ExtractString(compBlock, "texture_key", "white"));
            sr->SetSize(ExtractVector2(compBlock, "size", kDefaultSpriteSize));
            sr->SetRadius(ExtractFloat(compBlock, "radius", kDefaultSpriteRadius));
            sr->SetInnerRadius(ExtractFloat(compBlock, "inner_radius", kDefaultSpriteInnerRadius));
            sr->SetLineStart(ExtractVector2(compBlock, "line_start", kZeroVec2));
            sr->SetLineEnd(ExtractVector2(compBlock, "line_end", kDefaultLineEnd));
            sr->SetLineThickness(ExtractFloat(compBlock, "thickness", kDefaultLineThickness));
            sr->SetColor(ExtractVector4(compBlock, "color", kWhiteColor));
            sr->SetOffset(ExtractOffsetTransform(compBlock));
            return true;
        }
        if (type == "TextRenderer2D") {
            auto* tr = go->AddComponent<TextRenderer2DComponent>();
            tr->SetText(GameObjectSerializer::ExtractString(compBlock, "text", "Text"));
            tr->SetFontName(GameObjectSerializer::ExtractString(compBlock, "font_name", "Yu Gothic UI"));
            tr->SetFontSize(ExtractFloat(compBlock, "font_size", kDefaultText2DFontSize));
            tr->SetColor(ExtractVector4(compBlock, "color", kWhiteColor));
            tr->SetAlignment(ExtractInt(compBlock, "alignment", kDefaultText2DAlignment));
            tr->SetBold(ExtractBool(compBlock, "is_bold", false));
            tr->SetItalic(ExtractBool(compBlock, "is_italic", false));
            tr->SetOutlineEnabled(ExtractBool(compBlock, "enable_outline", false));
            tr->SetOutlineColor(ExtractVector4(compBlock, "outline_color", kBlackColor));
            tr->SetOutlineWidth(ExtractFloat(compBlock, "outline_width", kDefaultOutlineWidth));
            tr->SetScreenSpace(ExtractBool(compBlock, "is_screen_space", false));
            tr->SetOffset(ExtractOffsetTransform(compBlock));
            return true;
        }
        if (type == "TextRenderer3D") {
            auto* tr = go->AddComponent<TextRenderer3DComponent>();
            tr->SetText(GameObjectSerializer::ExtractString(compBlock, "text", "3D Text"));
            tr->SetFontName(GameObjectSerializer::ExtractString(compBlock, "font_name", "Yu Gothic UI"));
            tr->SetFontSize(ExtractFloat(compBlock, "font_size", kDefaultText3DFontSize));
            tr->SetColor(ExtractVector4(compBlock, "color", kWhiteColor));
            tr->SetAlignment(ExtractInt(compBlock, "alignment", kDefaultText3DAlignment));
            const int bmVal = ExtractInt(compBlock, "billboard_mode", static_cast<int>(TextObject3D::BillboardMode::AllAxis));
            tr->SetBillboardMode(static_cast<TextObject3D::BillboardMode>(bmVal));
            tr->SetWorldScale(ExtractFloat(compBlock, "world_scale", kDefaultText3DWorldScale));
            tr->SetLightingMode(ExtractInt(compBlock, "lighting_mode", kDefaultText3DLightingMode));
            tr->SetBold(ExtractBool(compBlock, "is_bold", false));
            tr->SetItalic(ExtractBool(compBlock, "is_italic", false));
            tr->SetOutlineEnabled(ExtractBool(compBlock, "enable_outline", false));
            tr->SetOutlineColor(ExtractVector4(compBlock, "outline_color", kBlackColor));
            tr->SetOutlineWidth(ExtractFloat(compBlock, "outline_width", kDefaultOutlineWidth));
            tr->SetOffset(ExtractOffsetTransform(compBlock));
            return true;
        }
        return false;
    }

    bool TryDeserializePhysicsAndAudioComponent(
        GameObject* go,
        const std::string& type,
        const std::string& compBlock,
        const GameObjectSerializer::DeserializeOptions& options) {
        if (type == "BoxCollider") {
            auto* bc = go->AddComponent<BoxColliderComponent>();
            const Vector3 center = ExtractVector3(compBlock, "center_offset", ExtractVector3(compBlock, "center", kZeroVec3));
            bc->SetCenterOffset(center);
            bc->SetSize(ExtractVector3(compBlock, "size", kOneVec3));
            bc->SetTrigger(ExtractBool(compBlock, "is_trigger", false));
            bc->SetShowDebugGizmo(ExtractBool(compBlock, "show_gizmo", true));
            bc->SetGizmoWireThickness(ExtractFloat(compBlock, "wire_thickness", kDefaultWireThickness));
            return true;
        }
        if (type == "SphereCollider") {
            auto* sc = go->AddComponent<SphereColliderComponent>();
            const Vector3 center = ExtractVector3(compBlock, "center_offset", ExtractVector3(compBlock, "center", kZeroVec3));
            sc->SetCenterOffset(center);
            sc->SetRadius(ExtractFloat(compBlock, "radius", kDefaultSphereColliderRadius));
            sc->SetTrigger(ExtractBool(compBlock, "is_trigger", false));
            sc->SetShowDebugGizmo(ExtractBool(compBlock, "show_gizmo", true));
            sc->SetGizmoWireThickness(ExtractFloat(compBlock, "wire_thickness", kDefaultWireThickness));
            return true;
        }
        if (type == "AudioSource") {
            auto* as = go->AddComponent<AudioSourceComponent>();
            const std::string soundPath = GameObjectSerializer::ExtractString(compBlock, "file_path", "");
            as->SetFilePath(soundPath);
            as->SetVolume(ExtractFloat(compBlock, "volume", kDefaultAudioVolume));
            as->SetLoop(ExtractBool(compBlock, "loop", false));
            const bool autoPlay = ExtractBool(compBlock, "auto_play", false);
            as->SetAutoPlay(autoPlay);
            if (!soundPath.empty()) {
                as->Load(soundPath);
                if (options.autoPlayAudioOnLoad && autoPlay) {
                    as->Play();
                }
            }
            return true;
        }
        return false;
    }

    bool TryDeserializeEffectAndCameraComponent(GameObject* go, const std::string& type, const std::string& compBlock) {
        if (type == "ParticleEffect") {
            auto* pe = go->AddComponent<GPUParticleComponent>();
            pe->SetEffectName(GameObjectSerializer::ExtractString(compBlock, "effect_name", "Hit"));
            pe->SetOffset(ExtractVector3(compBlock, "offset", kZeroVec3));
            pe->SetLoop(ExtractBool(compBlock, "loop", false));
            pe->SetAutoPlay(ExtractBool(compBlock, "auto_play", false));
            return true;
        }
        if (type == "GPUParticle") {
            auto* gpuComp = go->AddComponent<GPUParticleComponent>();
            gpuComp->ApplyPreset(GameObjectSerializer::ExtractString(compBlock, "preset_name", "BulletTrail"));
            gpuComp->SetTextureKey(GameObjectSerializer::ExtractString(compBlock, "texture_key", "circle"));
            gpuComp->SetOffset(ExtractVector3(compBlock, "offset", kZeroVec3));
            gpuComp->SetAutoSpawning(ExtractBool(compBlock, "auto_spawn", true));
            gpuComp->SetSpawnRate(ExtractFloat(compBlock, "spawn_rate", kDefaultGpuSpawnRate));
            gpuComp->SetBlendMode(static_cast<ParticleBlendMode>(ExtractInt(compBlock, "blend_mode", kDefaultGpuBlendMode)));
            gpuComp->SetLoop(ExtractBool(compBlock, "is_loop", ExtractBool(compBlock, "auto_spawn", true)));
            gpuComp->SetBurstInterval(ExtractFloat(compBlock, "burst_interval", kDefaultGpuBurstInterval));
            gpuComp->SetBurstCount(static_cast<uint32_t>(ExtractInt(compBlock, "burst_count", kDefaultGpuBurstCount)));
            gpuComp->SetMinLifeTime(ExtractFloat(compBlock, "min_lifetime", gpuComp->GetMinLifeTime()));
            gpuComp->SetMaxLifeTime(ExtractFloat(compBlock, "max_lifetime", gpuComp->GetMaxLifeTime()));
            gpuComp->SetGravity(ExtractFloat(compBlock, "gravity", gpuComp->GetGravity()));
            gpuComp->SetStartColor(ExtractVector4(compBlock, "start_color", gpuComp->GetStartColor()));
            gpuComp->SetEndColor(ExtractVector4(compBlock, "end_color", gpuComp->GetEndColor()));
            gpuComp->SetFireworkText(GameObjectSerializer::ExtractString(compBlock, "firework_text", "祝"));
            gpuComp->SetLaunchHeight(ExtractFloat(compBlock, "launch_height", kDefaultGpuLaunchHeight));
            gpuComp->SetTextScale(ExtractFloat(compBlock, "text_scale", kDefaultGpuTextScale));
            return true;
        }
        if (type == "Camera") {
            auto* cam = go->AddComponent<CameraComponent>();
            cam->SetFov(ExtractFloat(compBlock, "fov", kDefaultCameraFov));
            cam->SetNearZ(ExtractFloat(compBlock, "near_z", kDefaultCameraNearZ));
            cam->SetFarZ(ExtractFloat(compBlock, "far_z", kDefaultCameraFarZ));
            cam->SetMainCamera(ExtractBool(compBlock, "is_main_camera", true));
            cam->SetUseTarget(ExtractBool(compBlock, "use_target", false));
            cam->SetTarget(ExtractVector3(compBlock, "target", kZeroVec3));
            return true;
        }
        if (type == "Light") {
            auto* light = go->AddComponent<LightComponent>();
            const std::string ltStr = GameObjectSerializer::ExtractString(compBlock, "light_type", "Directional");
            if (ltStr == "Point") {
                light->SetLightType(LightComponent::LightType::Point);
            } else if (ltStr == "Spot") {
                light->SetLightType(LightComponent::LightType::Spot);
            } else {
                light->SetLightType(LightComponent::LightType::Directional);
            }
            light->SetColor(ExtractVector4(compBlock, "color", kWhiteColor));
            light->SetIntensity(ExtractFloat(compBlock, "intensity", kDefaultLightIntensity));
            light->SetRange(ExtractFloat(compBlock, "range", kDefaultLightRange));
            light->SetDecay(ExtractFloat(compBlock, "decay", kDefaultLightDecay));
            light->SetSpotAngle(ExtractFloat(compBlock, "spot_angle", kDefaultLightSpotAngle));
            light->SetSpotFalloffStart(ExtractFloat(compBlock, "spot_falloff_start", kDefaultLightSpotFalloffStart));
            return true;
        }
        return false;
    }

    void DeserializeBehaviorOrScriptComponent(GameObject* go, const std::string& type, const std::string& compBlock) {
        if (type == "Rotator") {
            auto* rot = go->AddComponent<RotatorComponent>();
            rot->SetRotationSpeed(ExtractVector3(compBlock, "rotation_speed", kDefaultRotatorSpeed));
        } else if (type == "SinOscillator") {
            auto* osc = go->AddComponent<SinOscillatorComponent>();
            osc->SetTargetType(static_cast<SinOscillatorComponent::TargetType>(
                ExtractInt(compBlock, "target_property", kDefaultOscillatorTarget)));
            osc->SetAmplitude(ExtractVector3(compBlock, "amplitude", kDefaultOscillatorAmplitude));
            osc->SetFrequency(ExtractFloat(compBlock, "frequency", kDefaultOscillatorFrequency));
            osc->SetPhase(ExtractFloat(compBlock, "phase", kZero));
        } else if (type == "Blink") {
            auto* blk = go->AddComponent<BlinkComponent>();
            blk->SetBlinkSpeed(ExtractFloat(compBlock, "blink_speed", kDefaultBlinkSpeed));
            blk->SetMinAlpha(ExtractFloat(compBlock, "min_alpha", kDefaultBlinkMinAlpha));
            blk->SetMaxAlpha(ExtractFloat(compBlock, "max_alpha", kDefaultBlinkMaxAlpha));
        } else if (type == "CameraOrbit") {
            auto* co = go->AddComponent<CameraOrbitComponent>();
            co->SetTargetCenter(ExtractVector3(compBlock, "target_center", kZeroVec3));
            co->SetRadius(ExtractFloat(compBlock, "radius", kDefaultOrbitRadius));
            co->SetHeight(ExtractFloat(compBlock, "height", kDefaultOrbitHeight));
            co->SetOrbitSpeed(ExtractFloat(compBlock, "orbit_speed", kDefaultOrbitSpeed));
        } else if (type == "ScriptComponent") {
            const std::string scriptName = GameObjectSerializer::ExtractString(compBlock, "script_name", "ScriptComponent");
            const std::string targetUUID = GameObjectSerializer::ExtractString(compBlock, "target_uuid", "");
            if (auto script = ScriptRegistry::GetInstance().CreateScript(scriptName)) {
                script->SetTargetUUID(targetUUID);
                if (auto* pc = dynamic_cast<PlayerControllerScript*>(script.get())) {
                    pc->SetMoveSpeed(ExtractFloat(compBlock, "move_speed", kDefaultPlayerMoveSpeed));
                } else if (auto* sky = dynamic_cast<SkydomeScript*>(script.get())) {
                    sky->SetRotationSpeed(ExtractFloat(compBlock, "rotation_speed", kDefaultSkydomeRotSpeed));
                    sky->SetColor(ExtractVector4(compBlock, "color", kWhiteColor));
                    sky->SetModelKey(GameObjectSerializer::ExtractString(compBlock, "model_key", "skydome"));
                    sky->SetTextureKey(GameObjectSerializer::ExtractString(compBlock, "texture_key", "skydome"));
                } else if (auto* mapRenderer = dynamic_cast<MapRendererScript*>(script.get())) {
                    const std::string mapPath = GameObjectSerializer::ExtractString(compBlock, "map_asset_path", "");
                    if (!mapPath.empty()) {
                        mapRenderer->SetMapAssetPath(mapPath);
                    }
                }
                go->AddComponentInstance(std::move(script));
            }
        }
    }

    void DeserializeComponent(
        GameObject* go,
        const std::string& compBlock,
        const GameObjectSerializer::DeserializeOptions& options
    ) {
        const std::string type = GameObjectSerializer::ExtractString(compBlock, "type");
        if (TryDeserializeVisualComponent(go, type, compBlock)) return;
        if (TryDeserializePhysicsAndAudioComponent(go, type, compBlock, options)) return;
        if (TryDeserializeEffectAndCameraComponent(go, type, compBlock)) return;
        DeserializeBehaviorOrScriptComponent(go, type, compBlock);
    }
}

std::string GameObjectSerializer::ExtractString(
    const std::string& block,
    const std::string& key,
    const std::string& defaultVal
) {
    const std::string searchKey = "\"" + key + "\":";
    const size_t pos = block.find(searchKey);
    if (pos == std::string::npos) return defaultVal;

    const size_t quoteStart = block.find('\"', pos + searchKey.length());
    if (quoteStart == std::string::npos) return defaultVal;

    const size_t quoteEnd = block.find('\"', quoteStart + 1);
    if (quoteEnd == std::string::npos) return defaultVal;

    return block.substr(quoteStart + 1, quoteEnd - quoteStart - 1);
}

std::vector<std::string> GameObjectSerializer::ExtractObjectsFromArray(
    const std::string& json,
    const std::string& arrayKey
) {
    std::vector<std::string> objects;
    const std::string searchKey = "\"" + arrayKey + "\":";
    const size_t arrStart = json.find(searchKey);
    if (arrStart == std::string::npos) return objects;

    const size_t openBracket = json.find('[', arrStart);
    if (openBracket == std::string::npos) return objects;

    int depth = 0;
    size_t objStart = std::string::npos;
    for (size_t i = openBracket + 1; i < json.length(); ++i) {
        const char c = json[i];
        if (c == ']' && depth == 0) {
            break;
        } else if (c == '{') {
            if (depth == 0) {
                objStart = i;
            }
            ++depth;
        } else if (c == '}') {
            --depth;
            if (depth == 0 && objStart != std::string::npos) {
                objects.push_back(json.substr(objStart, i - objStart + 1));
                objStart = std::string::npos;
            }
        }
    }
    return objects;
}

void GameObjectSerializer::SerializeGameObject(
    std::ostringstream& oss,
    GameObject* gameObject,
    bool includeUuid,
    int baseIndentSpaces
) {
    if (!gameObject) return;

    const std::string ind0(static_cast<size_t>(baseIndentSpaces), ' ');
    const std::string ind1(static_cast<size_t>(baseIndentSpaces + kIndentStep), ' ');
    const std::string ind2(static_cast<size_t>(baseIndentSpaces + kIndentStep * 2), ' ');
    const std::string ind3(static_cast<size_t>(baseIndentSpaces + kIndentStep * 3), ' ');

    const auto& t = gameObject->GetTransform();
    oss << ind0 << "{\n";
    if (includeUuid) {
        oss << ind1 << "\"uuid\": \"" << gameObject->GetUUID() << "\",\n";
    }
    oss << ind1 << "\"name\": \"" << gameObject->GetName() << "\",\n";
    oss << ind1 << "\"visible\": " << (gameObject->IsVisible() ? "true" : "false") << ",\n";
    oss << ind1 << "\"transform\": {\n";
    oss << ind2 << "\"position\": "; WriteVec3(oss, t.translate); oss << ",\n";
    oss << ind2 << "\"rotation\": "; WriteVec3(oss, t.rotate); oss << ",\n";
    oss << ind2 << "\"scale\": "; WriteVec3(oss, t.scale); oss << "\n";
    oss << ind1 << "},\n";

    oss << ind1 << "\"components\": [\n";
    const auto& components = gameObject->GetComponents();
    bool firstComp = true;
    for (const auto& comp : components) {
        if (!comp) continue;
        if (!firstComp) {
            oss << ",\n";
        }
        firstComp = false;
        oss << ind2 << "{\n";
        SerializeComponentBody(oss, comp.get(), ind3);
        oss << "\n" << ind2 << "}";
    }
    oss << "\n" << ind1 << "]\n";
    oss << ind0 << "}";
}

std::unique_ptr<GameObject> GameObjectSerializer::DeserializeGameObject(
    const std::string& goBlock,
    const DeserializeOptions& options
) {
    const std::string name = ExtractString(goBlock, "name", options.defaultObjectName);
    const bool visible = ExtractBool(goBlock, "visible", true);

    auto go = std::make_unique<GameObject>(name);
    if (options.generateNewUuid) {
        go->SetUUID(UUIDUtility::GenerateUUID());
    } else {
        const std::string uuid = ExtractString(goBlock, "uuid", "");
        if (!uuid.empty()) {
            go->SetUUID(uuid);
        }
    }
    go->SetVisible(visible);

    // Transform ブロック（存在すればその範囲内から抽出して誤マッチを防止）
    const size_t transPos = goBlock.find("\"transform\":");
    std::string transBlock = goBlock;
    if (transPos != std::string::npos) {
        const size_t transEnd = goBlock.find('}', transPos);
        if (transEnd != std::string::npos) {
            transBlock = goBlock.substr(transPos, transEnd - transPos + 1);
        }
    }
    go->SetPosition(ExtractVector3(transBlock, "position", kZeroVec3));
    go->SetRotate(ExtractVector3(transBlock, "rotation", kZeroVec3));
    go->SetScale(ExtractVector3(transBlock, "scale", kOneVec3));
    go->UpdateMatrix();

    const auto compBlocks = ExtractObjectsFromArray(goBlock, "components");
    for (const auto& compBlock : compBlocks) {
        DeserializeComponent(go.get(), compBlock, options);
    }

    return go;
}
