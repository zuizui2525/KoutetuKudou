#include "Engine/Debug/SceneViewWindow.h"
#include "Engine/Debug/ViewportProjectionUtils.h"
#include "Engine/Zuizui.h"
#include "Engine/Base/WindowApp/WindowApp.h"
#include "Engine/Graphics/Objects/Camera/Base/BaseCamera.h"
#include "Engine/Math/Matrix/Matrix.h"
#include <windows.h>

#ifdef _USEIMGUI
#include "Engine/Graphics/PostProcess/PostProcess.h"
#include "App/Scene/Core/SceneManager.h"
#include <imgui.h>
#include <ImGuizmo.h>
#include "Engine/Debug/SceneHierarchy.h"
#include "Engine/Debug/IGameObject.h"
#include "Engine/Base/BaseResource.h"
#include "Engine/Graphics/Objects/Camera/Manager/CameraManager.h"
#include "Engine/Graphics/Objects/Camera/Debug/DebugCamera.h"
#include "Engine/Graphics/Objects/3d/Object3D.h"
#include "Engine/Graphics/Objects/2d/Sprite/SpriteObject.h"
#include "Engine/Graphics/Objects/2d/Triangle/Triangle2DObject.h"
#include "Engine/Graphics/Objects/2d/Circle/Circle2DObject.h"
#include "Engine/Graphics/Objects/2d/Ring/Ring2DObject.h"
#include "Engine/Graphics/Objects/2d/Line/Line2DObject.h"
#include "Engine/Graphics/Objects/3d/Line/LineObject.h"
#include "Engine/Graphics/Objects/Light/Directional/DirectionalLight.h"
#include "Engine/Component/GameObject.h"
#include "Engine/Component/Components/SpriteRendererComponent.h"
#include "Engine/Component/Components/TextRenderer2DComponent.h"
#include "Engine/Input/Input.h"
#include "Engine/Debug/DebugEditor.h"
#include "Engine/Debug/Command/CommandHistory.h"
#include "Engine/Debug/Command/TransformCommand.h"
#include "Engine/Debug/Command/LinePointsCommand.h"
#include <algorithm>
#include <cfloat>
#include <cmath>
#include <numbers>

namespace {
    constexpr float kZero = 0.0f;
    constexpr float kHalf = 0.5f;
    constexpr float kOne = 1.0f;
    constexpr float kTwo = 2.0f;
    constexpr float kThree = 3.0f;
    constexpr float kDegToRad = std::numbers::pi_v<float> / 180.0f;

    // ビューポートアスペクト比・枠線・ステータス表示定数
    constexpr float kGameAspectWidth = 16.0f;
    constexpr float kGameAspectHeight = 9.0f;
    constexpr float kGameAspectRatio = kGameAspectWidth / kGameAspectHeight;
    constexpr float kGameViewBorderThickness = 4.0f;
    constexpr ImU32 kPausedBorderColor = IM_COL32(235, 55, 55, 255);
    constexpr ImU32 kRunningBorderColor = IM_COL32(45, 140, 245, 255);
    constexpr ImU32 kPausedBannerBgColor = IM_COL32(200, 40, 40, 230);
    constexpr ImU32 kRunningBannerBgColor = IM_COL32(30, 95, 190, 230);
    constexpr ImU32 kStatusTextColor = IM_COL32(255, 255, 255, 255);
    constexpr float kBadgePaddingX = 8.0f;
    constexpr float kBadgePaddingY = 4.0f;
    constexpr float kBadgeMargin = 8.0f;
    constexpr float kBadgeRounding = 4.0f;

    // 2段目オーバーレイバー定数
    constexpr float kOverlayRowSpacing = 6.0f;
    constexpr float kOverlayPaddingX = 8.0f;
    constexpr float kOverlayPaddingY = 4.0f;
    constexpr float kOverlayBorderThickness = 1.0f;
    constexpr float kDefaultGizmoBarWidth = 205.0f;
    constexpr int kOverlayChannelCount = 2;
    constexpr int kOverlayBgChannel = 0;
    constexpr int kOverlayFgChannel = 1;
    constexpr ImU32 kOverlayBgColor = IM_COL32(20, 25, 35, 220);
    constexpr ImU32 kOverlayBorderColor = IM_COL32(65, 75, 95, 200);

    // ピッキング・レイキャスト定数
    constexpr int kLeftMouseButton = 0;
    constexpr int kRightMouseButton = 1;
    constexpr float kMinLineLengthSq = 0.0001f;
    constexpr float kLineClickMargin = 8.0f;
    constexpr float kLine3DHitRadius = 0.5f;
    constexpr float kCamLightHitRadius = 0.5f;
    constexpr float kMinObject3DHitRadius = 0.3f;
    constexpr float kMinGameObjectHitRadius = 0.4f;

    // ImGuizmo 定数
    constexpr float kDisabledHatchedAxisThickness = 0.0f;
    constexpr float kTransformChangeThreshold = 1e-4f;
    constexpr int kGizmoStartPointId = 0;
    constexpr int kGizmoEndPointId = 1;
    constexpr Vector3 kUnitScale = { 1.0f, 1.0f, 1.0f };
    constexpr Vector3 kZeroRotate = { 0.0f, 0.0f, 0.0f };

    // Prefab ドラッグ＆ドロップ配置定数
    constexpr const char* kPayloadPrefab = "CONTENT_BROWSER_PREFAB";
    constexpr float kDefaultPrefabSpawnDistance = 10.0f;
    constexpr Vector3 kDefaultSpawnPosition = { 0.0f, 0.0f, 0.0f };

    // ギズモ操作前後の Undo/Redo コマンド記録用の状態変数
    bool sWasUsingGizmo = false;
    std::string sBeforeTargetName;
    Transform sBeforeTransform{};
    bool sIsTrackingTransform = false;
    Vector2 sBeforeLineStart{};
    Vector2 sBeforeLineEnd{};
    bool sIsTrackingLine2D = false;

    ImGuizmo::OPERATION ToImGuizmoOperation(SceneViewWindow::GizmoOperation op) {
        switch (op) {
        case SceneViewWindow::GizmoOperation::Rotate:
            return ImGuizmo::ROTATE;
        case SceneViewWindow::GizmoOperation::Scale:
            return ImGuizmo::SCALE;
        case SceneViewWindow::GizmoOperation::Translate:
        default:
            return ImGuizmo::TRANSLATE;
        }
    }

    bool GetObjectTransform(IGameObject* obj, Transform& outTr) {
        if (!obj) return false;
        if (auto* go = dynamic_cast<GameObject*>(obj)) {
            outTr.translate = go->GetPosition();
            outTr.rotate = go->GetRotate();
            outTr.scale = go->GetScale();
            return true;
        } else if (auto* obj3d = dynamic_cast<Object3D*>(obj)) {
            outTr.translate = obj3d->GetPosition();
            outTr.rotate = obj3d->GetRotate();
            outTr.scale = obj3d->GetScale();
            return true;
        } else if (auto* sprite = dynamic_cast<SpriteObject*>(obj)) {
            outTr.translate = sprite->GetPosition();
            outTr.rotate = sprite->GetRotate();
            outTr.scale = sprite->GetScale();
            return true;
        } else if (auto* tri = dynamic_cast<Triangle2DObject*>(obj)) {
            outTr.translate = tri->GetPosition();
            outTr.rotate = tri->GetRotate();
            outTr.scale = tri->GetScale();
            return true;
        } else if (auto* circle = dynamic_cast<Circle2DObject*>(obj)) {
            outTr.translate = circle->GetPosition();
            outTr.rotate = circle->GetRotate();
            outTr.scale = circle->GetScale();
            return true;
        } else if (auto* ring = dynamic_cast<Ring2DObject*>(obj)) {
            outTr.translate = ring->GetPosition();
            outTr.rotate = ring->GetRotate();
            outTr.scale = ring->GetScale();
            return true;
        } else if (auto* cam = dynamic_cast<BaseCamera*>(obj)) {
            outTr.translate = cam->GetPosition();
            outTr.rotate = cam->GetRotation();
            outTr.scale = kUnitScale;
            return true;
        } else if (auto* light = dynamic_cast<DirectionalLightObject*>(obj)) {
            outTr.translate = light->GetPosition();
            outTr.rotate = light->GetRotate();
            outTr.scale = kUnitScale;
            return true;
        }
        return false;
    }

    bool IsPointInRect2D(const Vector2& pt, float x, float y, float w, float h) {
        return pt.x >= x && pt.x <= x + w && pt.y >= y && pt.y <= y + h;
    }

    bool IsPointInCircle2D(const Vector2& pt, float posX, float posY, float radius) {
        const float dx = pt.x - (posX + radius);
        const float dy = pt.y - (posY + radius);
        return (dx * dx + dy * dy) <= (radius * radius);
    }

    bool IsPointNearSegment2D(const Vector2& pt, const Vector2& start, const Vector2& end, float thickness) {
        const Vector2 ab = { end.x - start.x, end.y - start.y };
        const Vector2 ap = { pt.x - start.x, pt.y - start.y };
        const float abLenSq = ab.x * ab.x + ab.y * ab.y;
        float t = (abLenSq > kMinLineLengthSq) ? (ap.x * ab.x + ap.y * ab.y) / abLenSq : kZero;
        t = std::clamp(t, kZero, kOne);
        const Vector2 closest = { start.x + ab.x * t, start.y + ab.y * t };
        const float dx = pt.x - closest.x;
        const float dy = pt.y - closest.y;
        const float hitThreshold = thickness * kHalf + kLineClickMargin;
        return (dx * dx + dy * dy) <= (hitThreshold * hitThreshold);
    }

    bool TryRayPointDistance(const Vector3& rayOrigin, const Vector3& rayDir, const Vector3& pt, float radius, float& outDist) {
        const Vector3 v = Math::Subtract(pt, rayOrigin);
        const float tProj = Math::Dot(v, rayDir);
        if (tProj < kZero) return false;
        const Vector3 projPt = {
            rayOrigin.x + rayDir.x * tProj,
            rayOrigin.y + rayDir.y * tProj,
            rayOrigin.z + rayDir.z * tProj
        };
        const float d = Math::Length(Math::Subtract(projPt, pt));
        if (d <= radius) {
            outDist = d;
            return true;
        }
        return false;
    }

    void BeginImGuizmoFrame(bool isOrtho, const Vector2& imgPosMin, float width, float height) {
        ImGuizmo::BeginFrame();
        ImGuizmo::SetOrthographic(isOrtho);
        ImGuizmo::SetDrawlist();
        ImGuizmo::SetRect(imgPosMin.x, imgPosMin.y, width, height);
    }

    bool ManipulateMatrixGizmo(
        const Matrix4x4& viewMat,
        const Matrix4x4& projMat,
        ImGuizmo::OPERATION op,
        const Vector3& scale,
        const Vector3& rotate,
        const Vector3& position,
        Vector3& outPos,
        Vector3& outRotRad,
        Vector3& outScale
    ) {
        Matrix4x4 worldMat = Math::MakeAffineMatrix(scale, rotate, position);
        ImGuizmo::Manipulate(
            &viewMat.m[0][0],
            &projMat.m[0][0],
            op,
            ImGuizmo::LOCAL,
            &worldMat.m[0][0]);

        if (!ImGuizmo::IsUsing()) {
            return false;
        }

        float translation[3]{};
        float rotationDeg[3]{};
        float scaleComponents[3]{};
        ImGuizmo::DecomposeMatrixToComponents(&worldMat.m[0][0], translation, rotationDeg, scaleComponents);

        outPos = { translation[0], translation[1], translation[2] };
        outRotRad = {
            rotationDeg[0] * kDegToRad,
            rotationDeg[1] * kDegToRad,
            rotationDeg[2] * kDegToRad
        };
        outScale = { scaleComponents[0], scaleComponents[1], scaleComponents[2] };
        return true;
    }

    bool HasTransformChanged(const Transform& a, const Transform& b) {
        return std::abs(a.translate.x - b.translate.x) > kTransformChangeThreshold ||
               std::abs(a.translate.y - b.translate.y) > kTransformChangeThreshold ||
               std::abs(a.translate.z - b.translate.z) > kTransformChangeThreshold ||
               std::abs(a.rotate.x - b.rotate.x) > kTransformChangeThreshold ||
               std::abs(a.rotate.y - b.rotate.y) > kTransformChangeThreshold ||
               std::abs(a.rotate.z - b.rotate.z) > kTransformChangeThreshold ||
               std::abs(a.scale.x - b.scale.x) > kTransformChangeThreshold ||
               std::abs(a.scale.y - b.scale.y) > kTransformChangeThreshold ||
               std::abs(a.scale.z - b.scale.z) > kTransformChangeThreshold;
    }

    bool HasLine2DChanged(const Vector2& startA, const Vector2& endA, const Vector2& startB, const Vector2& endB) {
        return std::abs(startA.x - startB.x) > kTransformChangeThreshold ||
               std::abs(startA.y - startB.y) > kTransformChangeThreshold ||
               std::abs(endA.x - endB.x) > kTransformChangeThreshold ||
               std::abs(endA.y - endB.y) > kTransformChangeThreshold;
    }

    IGameObject* Pick2DObject(const std::vector<IGameObject*>& objects, const Vector2& mouse2D) {
        for (auto it = objects.rbegin(); it != objects.rend(); ++it) {
            IGameObject* obj = *it;
            if (!obj || !obj->IsVisible()) continue;

            if (auto* go = dynamic_cast<GameObject*>(obj)) {
                if (auto* sr = go->GetComponent<SpriteRendererComponent>()) {
                    const Vector3 pos = go->GetPosition();
                    const Vector3 scl = go->GetScale();
                    const auto shapeType = sr->GetShapeType();
                    if (shapeType == SpriteRendererComponent::ShapeType::Sprite ||
                        shapeType == SpriteRendererComponent::ShapeType::Triangle) {
                        const Vector2 sz = sr->GetSize();
                        if (IsPointInRect2D(mouse2D, pos.x, pos.y, sz.x * scl.x, sz.y * scl.y)) {
                            return obj;
                        }
                    } else if (shapeType == SpriteRendererComponent::ShapeType::Circle ||
                               shapeType == SpriteRendererComponent::ShapeType::Ring) {
                        if (IsPointInCircle2D(mouse2D, pos.x, pos.y, sr->GetRadius() * scl.x)) {
                            return obj;
                        }
                    } else if (shapeType == SpriteRendererComponent::ShapeType::Line) {
                        const Vector2 start = { pos.x + sr->GetLineStart().x, pos.y + sr->GetLineStart().y };
                        const Vector2 end = { pos.x + sr->GetLineEnd().x, pos.y + sr->GetLineEnd().y };
                        if (IsPointNearSegment2D(mouse2D, start, end, sr->GetLineThickness())) {
                            return obj;
                        }
                    }
                }
                if (auto* tr = go->GetComponent<TextRenderer2DComponent>()) {
                    const Vector3 pos = go->GetPosition();
                    const Vector3 scl = go->GetScale();
                    if (IsPointInRect2D(mouse2D, pos.x, pos.y, tr->GetWidth() * scl.x, tr->GetHeight() * scl.y)) {
                        return obj;
                    }
                }
            } else if (auto* sprite = dynamic_cast<SpriteObject*>(obj)) {
                const Vector3 pos = sprite->GetPosition();
                const Vector3 scl = sprite->GetScale();
                if (IsPointInRect2D(mouse2D, pos.x, pos.y, sprite->GetWidth() * scl.x, sprite->GetHeight() * scl.y)) {
                    return obj;
                }
            } else if (auto* tri = dynamic_cast<Triangle2DObject*>(obj)) {
                const Vector3 pos = tri->GetPosition();
                const Vector3 scl = tri->GetScale();
                if (IsPointInRect2D(mouse2D, pos.x, pos.y, tri->GetWidth() * scl.x, tri->GetHeight() * scl.y)) {
                    return obj;
                }
            } else if (auto* circle = dynamic_cast<Circle2DObject*>(obj)) {
                const Vector3 pos = circle->GetPosition();
                if (IsPointInCircle2D(mouse2D, pos.x, pos.y, circle->GetRadius() * circle->GetScale().x)) {
                    return obj;
                }
            } else if (auto* ring = dynamic_cast<Ring2DObject*>(obj)) {
                const Vector3 pos = ring->GetPosition();
                if (IsPointInCircle2D(mouse2D, pos.x, pos.y, ring->GetOuterRadius() * ring->GetScale().x)) {
                    return obj;
                }
            } else if (auto* line = dynamic_cast<Line2DObject*>(obj)) {
                if (IsPointNearSegment2D(mouse2D, line->GetStart(), line->GetEnd(), line->GetThickness())) {
                    return obj;
                }
            }
        }
        return nullptr;
    }

    IGameObject* Pick3DObject(
        const std::vector<IGameObject*>& objects,
        const BaseCamera* activeCamera,
        const Vector3& rayOrigin,
        const Vector3& rayDir
    ) {
        IGameObject* nearestObj = nullptr;
        float minDistance = FLT_MAX;

        for (auto* obj : objects) {
            float hitDist = FLT_MAX;
            if (auto* lineObj = dynamic_cast<LineObject*>(obj)) {
                const Vector3 points[2] = { lineObj->GetStartPoint(), lineObj->GetEndPoint() };
                for (const auto& pt : points) {
                    if (TryRayPointDistance(rayOrigin, rayDir, pt, kLine3DHitRadius, hitDist) && hitDist < minDistance) {
                        minDistance = hitDist;
                        nearestObj = obj;
                    }
                }
            } else if (auto* camObj = dynamic_cast<BaseCamera*>(obj)) {
                if (camObj == activeCamera) continue;
                if (TryRayPointDistance(rayOrigin, rayDir, camObj->GetPosition(), kCamLightHitRadius, hitDist) && hitDist < minDistance) {
                    minDistance = hitDist;
                    nearestObj = obj;
                }
            } else if (auto* lightObj = dynamic_cast<DirectionalLightObject*>(obj)) {
                if (TryRayPointDistance(rayOrigin, rayDir, lightObj->GetPosition(), kCamLightHitRadius, hitDist) && hitDist < minDistance) {
                    minDistance = hitDist;
                    nearestObj = obj;
                }
            } else if (auto* target3D = dynamic_cast<Object3D*>(obj)) {
                const Vector3 scale = target3D->GetScale();
                const float radius = (std::max)(kMinObject3DHitRadius, (scale.x + scale.y + scale.z) / kThree);
                if (TryRayPointDistance(rayOrigin, rayDir, target3D->GetPosition(), radius, hitDist) && hitDist < minDistance) {
                    minDistance = hitDist;
                    nearestObj = obj;
                }
            } else if (auto* targetGo = dynamic_cast<GameObject*>(obj)) {
                const Vector3 scale = targetGo->GetScale();
                const float radius = (std::max)(kMinGameObjectHitRadius, (scale.x + scale.y + scale.z) / kThree);
                if (TryRayPointDistance(rayOrigin, rayDir, targetGo->GetPosition(), radius, hitDist) && hitDist < minDistance) {
                    minDistance = hitDist;
                    nearestObj = obj;
                }
            }
        }
        return nearestObj;
    }
}

SceneViewWindow::SceneViewWindow()
    : showGizmo_(true) {
    ImGuizmo::GetStyle().HatchedAxisLineThickness = kDisabledHatchedAxisThickness;
}

void SceneViewWindow::ResetFrameState() {
    sIsSceneViewVisible_ = false;
    sIsSceneViewFocused_ = false;
    sIsMouseOnSceneView_ = false;
}

void SceneViewWindow::Draw(bool* show, const char* windowIdSuffix) {
    ResetFrameState();

    std::string windowTitle = "シーン (編集)###Scene View";
    if (windowIdSuffix && windowIdSuffix[0] != '\0') {
        windowTitle += "_";
        windowTitle += windowIdSuffix;
    }

    if (ImGui::Begin(windowTitle.c_str(), show)) {
        sIsSceneViewVisible_ = true;
        sIsSceneViewFocused_ = ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows);

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(kZero, kZero));
        ImGui::BeginChild("GameRenderArea", ImVec2(kZero, kZero), false, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

        if (PostProcess* postProcess = SceneManager::GetInstance()->GetPostProcess()) {
            const ImVec2 contentSize = ImGui::GetContentRegionAvail();
            float width = contentSize.x;
            float height = contentSize.x / kGameAspectRatio;
            if (height > contentSize.y) {
                height = contentSize.y;
                width = contentSize.y * kGameAspectRatio;
            }

            ImGui::SetCursorPos(ImVec2((contentSize.x - width) * kHalf, (contentSize.y - height) * kHalf));
            const D3D12_GPU_DESCRIPTOR_HANDLE finalSrv = postProcess->GetFinalSrvGpuHandle();
            const ImVec2 imgPosMin = ImGui::GetCursorScreenPos();
            ImGui::Image(static_cast<ImTextureID>(finalSrv.ptr), ImVec2(width, height));

            HandlePrefabDragDrop();

            sIsMouseOnSceneView_ = ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem);
            sSceneViewSize_ = { width, height };
            sSceneViewPosMin_ = { imgPosMin.x, imgPosMin.y };

            bool isPaused = false;
            if (auto* debugEditor = Zuizui::GetInstance()->GetDebugEditor()) {
                isPaused = debugEditor->IsPaused();
            }

            const Vector2 viewMin = { imgPosMin.x, imgPosMin.y };
            const Vector2 viewMax = { imgPosMin.x + width, imgPosMin.y + height };
            bool isCamOverlayHovered = false;
            bool isGizmoOverlayHovered = false;
            DrawOverlayBars(isPaused, viewMin, viewMax, isCamOverlayHovered, isGizmoOverlayHovered);

            BaseCamera* camera = CameraResource::GetCameraManager()->GetActiveCamera();
            HandleViewportPicking(camera, width, height, isCamOverlayHovered || isGizmoOverlayHovered);
            DrawGizmoAndRecordUndo(camera, viewMin, width, height);
        } else {
            ImGui::Text("No Active PostProcess");
        }

        ImGui::EndChild();
        ImGui::PopStyleVar();
    } else {
        sIsMouseOnSceneView_ = false;
    }
    ImGui::End();
}

void SceneViewWindow::HandlePrefabDragDrop() {
    if (!ImGui::BeginDragDropTarget()) return;

    if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload(kPayloadPrefab)) {
        const char* prefabPath = static_cast<const char*>(payload->Data);
        Vector3 spawnPos = kDefaultSpawnPosition;
        if (auto* camMgr = CameraResource::GetCameraManager()) {
            if (auto* activeCam = camMgr->GetActiveCamera()) {
                if (activeCam->IsUseTarget()) {
                    spawnPos = activeCam->GetTarget();
                } else {
                    const Vector3 rot = activeCam->GetRotation();
                    const Matrix4x4 rotMat = Math::MakeRotateMatrix(rot.x, rot.y, rot.z);
                    const Vector3 forward = { rotMat.m[2][0], rotMat.m[2][1], rotMat.m[2][2] };
                    spawnPos = Math::Add(activeCam->GetPosition(), Math::Multiply(kDefaultPrefabSpawnDistance, forward));
                }
            }
        }
        if (auto* newObj = SceneManager::GetInstance()->Instantiate(prefabPath, spawnPos)) {
            SceneHierarchy::GetInstance()->SetSelected(newObj);
        }
    }
    ImGui::EndDragDropTarget();
}

void SceneViewWindow::DrawOverlayBars(
    bool isPaused,
    const Vector2& imgPosMin,
    const Vector2& imgPosMax,
    bool& outCamOverlayHovered,
    bool& outGizmoOverlayHovered
) {
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    const ImVec2 minPt = ImVec2(imgPosMin.x, imgPosMin.y);
    const ImVec2 maxPt = ImVec2(imgPosMax.x, imgPosMax.y);
    drawList->AddRect(minPt, maxPt, isPaused ? kPausedBorderColor : kRunningBorderColor, kZero, 0, kGameViewBorderThickness);

    // 1段目: ステータスバッジ
    const char* statusText = isPaused ? " [|| 一時停止中 - シーン編集可能] " : " [> 進行中 - シーン編集可能] ";
    const ImVec2 textSize = ImGui::CalcTextSize(statusText);
    const ImVec2 badgeMin = ImVec2(imgPosMin.x + kBadgeMargin, imgPosMin.y + kBadgeMargin);
    const ImVec2 badgeMax = ImVec2(badgeMin.x + textSize.x + kBadgePaddingX * kTwo, badgeMin.y + textSize.y + kBadgePaddingY * kTwo);
    drawList->AddRectFilled(badgeMin, badgeMax, isPaused ? kPausedBannerBgColor : kRunningBannerBgColor, kBadgeRounding);
    drawList->AddText(ImVec2(badgeMin.x + kBadgePaddingX, badgeMin.y + kBadgePaddingY), kStatusTextColor, statusText);

    const ImVec2 mousePos = ImGui::GetMousePos();
    const float row2Y = badgeMax.y + kOverlayRowSpacing;
    const float row2StartX = imgPosMin.x + kBadgeMargin;

    // 2段目・左: カメラモード切替バー
    ImGui::SetCursorScreenPos(ImVec2(row2StartX + kOverlayPaddingX, row2Y + kOverlayPaddingY));
    drawList->ChannelsSplit(kOverlayChannelCount);
    drawList->ChannelsSetCurrent(kOverlayFgChannel);

    ImGui::BeginGroup();
    const bool isDebugMode = (sCameraMode_ == CameraMode::DebugCamera);
    if (ImGui::RadioButton("俯瞰", isDebugMode)) {
        sCameraMode_ = CameraMode::DebugCamera;
        if (auto* camMgr = CameraResource::GetCameraManager()) {
            camMgr->SetActiveCamera(CameraManager::kEditorCameraName);
            if (auto* dc = dynamic_cast<DebugCamera*>(camMgr->GetActiveCamera())) {
                dc->SetActive(true);
            }
        }
    }
    ImGui::SameLine();
    if (ImGui::RadioButton("Main", !isDebugMode)) {
        sCameraMode_ = CameraMode::MainCamera;
        if (auto* camMgr = CameraResource::GetCameraManager()) {
            const std::string mainCam = camMgr->GetDefaultGameCameraName();
            if (!mainCam.empty()) {
                camMgr->SetActiveCamera(mainCam);
            }
        }
    }
    ImGui::SameLine();
    if (ImGui::SmallButton("同期")) {
        if (auto* camMgr = CameraResource::GetCameraManager()) {
            BaseCamera* mainCam = camMgr->GetCamera(camMgr->GetDefaultGameCameraName());
            if (auto* dc = dynamic_cast<DebugCamera*>(camMgr->GetCamera(CameraManager::kEditorCameraName))) {
                if (mainCam) {
                    dc->SetPosition(mainCam->GetPosition());
                    dc->SetRotation(mainCam->GetCalculatedRotation());
                }
            }
        }
    }
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Debugカメラの位置・回転を現在のMainカメラと同期させます");
    }
    ImGui::EndGroup();

    const ImVec2 camBgMin = ImVec2(ImGui::GetItemRectMin().x - kOverlayPaddingX, ImGui::GetItemRectMin().y - kOverlayPaddingY);
    const ImVec2 camBgMax = ImVec2(ImGui::GetItemRectMax().x + kOverlayPaddingX, ImGui::GetItemRectMax().y + kOverlayPaddingY);
    drawList->ChannelsSetCurrent(kOverlayBgChannel);
    drawList->AddRectFilled(camBgMin, camBgMax, kOverlayBgColor, kBadgeRounding);
    drawList->AddRect(camBgMin, camBgMax, kOverlayBorderColor, kBadgeRounding, 0, kOverlayBorderThickness);
    drawList->ChannelsMerge();

    outCamOverlayHovered = (mousePos.x >= camBgMin.x && mousePos.x <= camBgMax.x &&
                            mousePos.y >= camBgMin.y && mousePos.y <= camBgMax.y);

    // 画面右上: ギズモ操作バー
    outGizmoOverlayHovered = false;
    if (!showGizmo_) return;

    static float sGizmoTotalWidth = kDefaultGizmoBarWidth;
    const float gizmoStartX = imgPosMax.x - kBadgeMargin - sGizmoTotalWidth;
    const float gizmoStartY = imgPosMin.y + kBadgeMargin;

    ImGui::SetCursorScreenPos(ImVec2(gizmoStartX + kOverlayPaddingX, gizmoStartY + kOverlayPaddingY));
    drawList->ChannelsSplit(kOverlayChannelCount);
    drawList->ChannelsSetCurrent(kOverlayFgChannel);

    ImGui::BeginGroup();
    ImGui::Text("ギズモ:");
    ImGui::SameLine();
    if (ImGui::RadioButton("移動", gizmoOperation_ == GizmoOperation::Translate)) {
        gizmoOperation_ = GizmoOperation::Translate;
    }
    ImGui::SameLine();
    if (ImGui::RadioButton("回転", gizmoOperation_ == GizmoOperation::Rotate)) {
        gizmoOperation_ = GizmoOperation::Rotate;
    }
    ImGui::SameLine();
    if (ImGui::RadioButton("拡縮", gizmoOperation_ == GizmoOperation::Scale)) {
        gizmoOperation_ = GizmoOperation::Scale;
    }
    ImGui::EndGroup();

    const ImVec2 gizmoBgMin = ImVec2(ImGui::GetItemRectMin().x - kOverlayPaddingX, ImGui::GetItemRectMin().y - kOverlayPaddingY);
    const ImVec2 gizmoBgMax = ImVec2(ImGui::GetItemRectMax().x + kOverlayPaddingX, ImGui::GetItemRectMax().y + kOverlayPaddingY);
    sGizmoTotalWidth = gizmoBgMax.x - gizmoBgMin.x;

    drawList->ChannelsSetCurrent(kOverlayBgChannel);
    drawList->AddRectFilled(gizmoBgMin, gizmoBgMax, kOverlayBgColor, kBadgeRounding);
    drawList->AddRect(gizmoBgMin, gizmoBgMax, kOverlayBorderColor, kBadgeRounding, 0, kOverlayBorderThickness);
    drawList->ChannelsMerge();

    outGizmoOverlayHovered = (mousePos.x >= gizmoBgMin.x && mousePos.x <= gizmoBgMax.x &&
                              mousePos.y >= gizmoBgMin.y && mousePos.y <= gizmoBgMax.y);
}

void SceneViewWindow::HandleViewportPicking(BaseCamera* camera, float width, float height, bool isOverlayHovered) {
    if (!camera || !sIsMouseOnSceneView_) return;

    auto* input = InputResource::GetInput();
    const bool isCtrlPressed = input && (input->Press(DIK_LCONTROL) || input->Press(DIK_RCONTROL));
    const bool isRightPressed = input && input->MousePress(kRightMouseButton);
    const bool isBlocked = ImGuizmo::IsOver() || ImGuizmo::IsUsing() || isCtrlPressed || isRightPressed || isOverlayHovered;
    if (isBlocked || !ImGui::IsMouseClicked(kLeftMouseButton)) return;

    const Vector2 relativeMousePos = GetMousePosition();
    const auto& objects = SceneHierarchy::GetInstance()->GetObjects();
    const float scaleX = static_cast<float>(WindowApp::kClientWidth) / width;
    const float scaleY = static_cast<float>(WindowApp::kClientHeight) / height;
    const Vector2 mouse2D = { relativeMousePos.x * scaleX, relativeMousePos.y * scaleY };

    IGameObject* selected = SceneHierarchy::GetInstance()->GetSelected();
    if (IGameObject* nearest2D = Pick2DObject(objects, mouse2D)) {
        if (selected != nearest2D) {
            SceneHierarchy::GetInstance()->SetSelected(nearest2D);
        }
        return;
    }

    Vector3 rayOrigin{};
    Vector3 rayDir{};
    camera->CreateRay(relativeMousePos, width, height, rayOrigin, rayDir);

    IGameObject* nearest3D = Pick3DObject(objects, camera, rayOrigin, rayDir);
    if (!nearest3D) {
        SceneHierarchy::GetInstance()->SetSelected(nullptr);
    } else if (selected != nearest3D) {
        SceneHierarchy::GetInstance()->SetSelected(nearest3D);
    }
}

void SceneViewWindow::DrawGizmoAndRecordUndo(BaseCamera* camera, const Vector2& imgPosMin, float width, float height) {
    IGameObject* selected = SceneHierarchy::GetInstance()->GetSelected();
    if (!showGizmo_ || !selected || !camera) {
        sWasUsingGizmo = false;
        sIsTrackingTransform = false;
        sIsTrackingLine2D = false;
        sBeforeTargetName.clear();
        return;
    }

    ImGuizmo::GetStyle().HatchedAxisLineThickness = kDisabledHatchedAxisThickness;
    const ImGuizmo::OPERATION gizmoOp = ToImGuizmoOperation(gizmoOperation_);

    auto* targetLine2D = dynamic_cast<Line2DObject*>(selected);
    auto* targetSprite = dynamic_cast<SpriteObject*>(selected);
    auto* targetTri2D = dynamic_cast<Triangle2DObject*>(selected);
    auto* targetCircle2D = dynamic_cast<Circle2DObject*>(selected);
    auto* targetRing2D = dynamic_cast<Ring2DObject*>(selected);
    auto* targetLine = dynamic_cast<LineObject*>(selected);
    auto* target3D = dynamic_cast<Object3D*>(selected);
    auto* targetCam = dynamic_cast<BaseCamera*>(selected);
    auto* targetLight = dynamic_cast<DirectionalLightObject*>(selected);
    auto* targetGo = dynamic_cast<GameObject*>(selected);
    const bool isTargetGo2D = targetGo && targetGo->Is2D();

    Transform initialTr{};
    bool hasInitialTr = false;
    Vector2 initialLineStart{};
    Vector2 initialLineEnd{};
    if (targetLine2D) {
        initialLineStart = targetLine2D->GetStart();
        initialLineEnd = targetLine2D->GetEnd();
    } else {
        hasInitialTr = GetObjectTransform(selected, initialTr);
    }

    bool isUsingGizmoThisFrame = false;
    Vector3 outPos{};
    Vector3 outRot{};
    Vector3 outScale{};

    if (targetLine2D) {
        BeginImGuizmoFrame(true, imgPosMin, width, height);
        const Matrix4x4 viewMat = CameraResource::GetCameraManager()->GetViewMatrix2D();
        const Matrix4x4 projMat = CameraResource::GetCameraManager()->GetProjectionMatrix2D();

        ImGuizmo::PushID(kGizmoStartPointId);
        const Vector2 start2D = targetLine2D->GetStart();
        if (ManipulateMatrixGizmo(
                viewMat, projMat, gizmoOp, kUnitScale, kZeroRotate,
                { start2D.x, start2D.y, kZero }, outPos, outRot, outScale)) {
            isUsingGizmoThisFrame = true;
            targetLine2D->SetPoints({ outPos.x, outPos.y }, targetLine2D->GetEnd());
        }
        ImGuizmo::PopID();

        ImGuizmo::PushID(kGizmoEndPointId);
        const Vector2 end2D = targetLine2D->GetEnd();
        if (ManipulateMatrixGizmo(
                viewMat, projMat, gizmoOp, kUnitScale, kZeroRotate,
                { end2D.x, end2D.y, kZero }, outPos, outRot, outScale)) {
            isUsingGizmoThisFrame = true;
            targetLine2D->SetPoints(targetLine2D->GetStart(), { outPos.x, outPos.y });
        }
        ImGuizmo::PopID();
    } else if (targetSprite || targetTri2D || targetCircle2D || targetRing2D || isTargetGo2D) {
        BeginImGuizmoFrame(true, imgPosMin, width, height);
        const Matrix4x4 viewMat = CameraResource::GetCameraManager()->GetViewMatrix2D();
        const Matrix4x4 projMat = CameraResource::GetCameraManager()->GetProjectionMatrix2D();

        if (ManipulateMatrixGizmo(
                viewMat, projMat, gizmoOp, initialTr.scale, initialTr.rotate,
                initialTr.translate, outPos, outRot, outScale)) {
            isUsingGizmoThisFrame = true;
            const Vector3 newPos = { outPos.x, outPos.y, kZero };
            const Vector3 newRot = { kZero, kZero, outRot.z };
            const Vector3 newScale = { outScale.x, outScale.y, kOne };
            if (targetSprite) {
                targetSprite->SetPosition(newPos);
                targetSprite->SetRotate(newRot);
                targetSprite->SetScale(newScale);
            } else if (targetTri2D) {
                targetTri2D->SetPosition(newPos);
                targetTri2D->SetRotate(newRot);
                targetTri2D->SetScale(newScale);
            } else if (targetCircle2D) {
                targetCircle2D->SetPosition(newPos);
                targetCircle2D->SetRotate(newRot);
                targetCircle2D->SetScale(newScale);
            } else if (targetRing2D) {
                targetRing2D->SetPosition(newPos);
                targetRing2D->SetRotate(newRot);
                targetRing2D->SetScale(newScale);
            } else if (targetGo) {
                targetGo->SetPosition(newPos);
                targetGo->SetRotate(newRot);
                targetGo->SetScale(newScale);
                targetGo->UpdateMatrix();
            }
        }
    } else if (targetLine) {
        BeginImGuizmoFrame(false, imgPosMin, width, height);
        const Matrix4x4 viewMat = CameraResource::GetCameraManager()->GetViewMatrix3D();
        const Matrix4x4 projMat = CameraResource::GetCameraManager()->GetProjectionMatrix3D();

        ImGuizmo::PushID(kGizmoStartPointId);
        if (ManipulateMatrixGizmo(
                viewMat, projMat, gizmoOp, kUnitScale, kZeroRotate,
                targetLine->GetStartPoint(), outPos, outRot, outScale)) {
            isUsingGizmoThisFrame = true;
            targetLine->SetStartPoint(outPos);
        }
        ImGuizmo::PopID();

        ImGuizmo::PushID(kGizmoEndPointId);
        if (ManipulateMatrixGizmo(
                viewMat, projMat, gizmoOp, kUnitScale, kZeroRotate,
                targetLine->GetEndPoint(), outPos, outRot, outScale)) {
            isUsingGizmoThisFrame = true;
            targetLine->SetEndPoint(outPos);
        }
        ImGuizmo::PopID();
    } else if (targetCam || targetLight || target3D || (targetGo && !isTargetGo2D)) {
        BeginImGuizmoFrame(false, imgPosMin, width, height);
        const Matrix4x4 viewMat = CameraResource::GetCameraManager()->GetViewMatrix3D();
        const Matrix4x4 projMat = CameraResource::GetCameraManager()->GetProjectionMatrix3D();

        if (ManipulateMatrixGizmo(
                viewMat, projMat, gizmoOp, initialTr.scale, initialTr.rotate,
                initialTr.translate, outPos, outRot, outScale)) {
            isUsingGizmoThisFrame = true;
            if (targetCam) {
                targetCam->SetPosition(outPos);
                targetCam->SetRotation(outRot);
            } else if (targetLight) {
                targetLight->SetPosition(outPos);
                targetLight->SetRotate(outRot);
            } else if (target3D) {
                target3D->SetPosition(outPos);
                target3D->SetRotate(outRot);
                target3D->SetScale(outScale);
            } else if (targetGo) {
                targetGo->SetPosition(outPos);
                targetGo->SetRotate(outRot);
                targetGo->SetScale(outScale);
            }
        }
    }

    // ギズモ操作開始の検知（ドラッグ開始フレーム）
    if (isUsingGizmoThisFrame && !sWasUsingGizmo) {
        sBeforeTargetName = selected->GetName();
        if (targetLine2D) {
            sBeforeLineStart = initialLineStart;
            sBeforeLineEnd = initialLineEnd;
            sIsTrackingLine2D = true;
            sIsTrackingTransform = false;
        } else if (hasInitialTr) {
            sBeforeTransform = initialTr;
            sIsTrackingTransform = true;
            sIsTrackingLine2D = false;
        }
    }

    // ギズモ操作終了の検知（マウスを離した瞬間）
    if (!isUsingGizmoThisFrame && sWasUsingGizmo) {
        if (sIsTrackingTransform && selected->GetName() == sBeforeTargetName) {
            Transform currentTr{};
            if (GetObjectTransform(selected, currentTr) && HasTransformChanged(currentTr, sBeforeTransform)) {
                CommandHistory::GetInstance()->PushCommand(
                    std::make_unique<TransformCommand>(sBeforeTargetName, sBeforeTransform, currentTr));
            }
            sIsTrackingTransform = false;
        } else if (sIsTrackingLine2D && targetLine2D && selected->GetName() == sBeforeTargetName) {
            const Vector2 currentStart = targetLine2D->GetStart();
            const Vector2 currentEnd = targetLine2D->GetEnd();
            if (HasLine2DChanged(currentStart, currentEnd, sBeforeLineStart, sBeforeLineEnd)) {
                CommandHistory::GetInstance()->PushCommand(
                    std::make_unique<LinePointsCommand>(sBeforeTargetName, sBeforeLineStart, sBeforeLineEnd, currentStart, currentEnd));
            }
            sIsTrackingLine2D = false;
        }
        sBeforeTargetName.clear();
    }

    sWasUsingGizmo = isUsingGizmoThisFrame;
}
#endif

// -------------------------------------------------------------
// 静的関数の実装（_USEIMGUIの定義に関わらず利用可能）
// -------------------------------------------------------------

bool SceneViewWindow::IsMouseOnSceneView() {
#ifdef _USEIMGUI
    return sIsMouseOnSceneView_;
#else
    return true;
#endif
}

Vector2 SceneViewWindow::GetSceneViewSize() {
#ifdef _USEIMGUI
    return sSceneViewSize_;
#else
    return ViewportProjectionUtils::GetClientWindowSize();
#endif
}

Vector2 SceneViewWindow::GetMousePosition() {
#ifdef _USEIMGUI
    ImVec2 mousePos = ImGui::GetMousePos();
    Vector2 localPos = Vector2{ mousePos.x - sSceneViewPosMin_.x, mousePos.y - sSceneViewPosMin_.y };
    if (sSceneViewSize_.x > ViewportProjectionUtils::kZeroCoord && sSceneViewSize_.y > ViewportProjectionUtils::kZeroCoord) {
        localPos.x = std::clamp(localPos.x, ViewportProjectionUtils::kZeroCoord, sSceneViewSize_.x);
        localPos.y = std::clamp(localPos.y, ViewportProjectionUtils::kZeroCoord, sSceneViewSize_.y);
    }
    return localPos;
#else
    return ViewportProjectionUtils::GetClampedClientMousePosition(GetSceneViewSize());
#endif
}

Vector2 SceneViewWindow::GetSceneViewPosMin() {
#ifdef _USEIMGUI
    return sSceneViewPosMin_;
#else
    return Vector2{ ViewportProjectionUtils::kZeroCoord, ViewportProjectionUtils::kZeroCoord };
#endif
}

bool SceneViewWindow::WorldToScreen(
    const Vector3& worldPos,
    const BaseCamera* camera,
    Vector2& outScreenPos,
    float vpOffsetXRatio,
    float vpWidthRatio
) {
    return ViewportProjectionUtils::WorldToViewportScreen(
        worldPos, camera, GetSceneViewPosMin(), GetSceneViewSize(), outScreenPos, vpOffsetXRatio, vpWidthRatio);
}
