#ifdef _USEIMGUI
#include "Engine/Debug/DebugHierarchyPanel.h"
#include "Engine/Debug/DebugEditor.h"
#include "Engine/Debug/SceneViewWindow.h"
#include "Engine/Debug/SceneHierarchy.h"
#include "Engine/Debug/IGameObject.h"
#include "Engine/Debug/EditorNotification.h"
#include "Engine/Debug/Command/CommandHistory.h"
#include "Engine/Debug/Command/CreateGameObjectCommand.h"
#include "Engine/Debug/Command/DeleteGameObjectCommand.h"
#include "Engine/Base/BaseResource.h"
#include "Engine/Zuizui.h"
#include "Engine/Base/Log/Log.h"
#include "Engine/Base/Utils/StringUtility.h"
#include "Engine/Graphics/Objects/Camera/Manager/CameraManager.h"
#include "Engine/Graphics/Texture/TextureManager.h"
#include "Engine/Component/GameObject.h"
#include "Engine/Component/PrefabManager.h"
#include "Engine/Component/ScriptComponent.h"
#include "Engine/Component/ScriptRegistry.h"
#include "Engine/Component/Components/MeshRendererComponent.h"
#include "Engine/Component/Components/SpriteRendererComponent.h"
#include "Engine/Component/Components/CameraComponent.h"
#include "Engine/Component/Components/LightComponent.h"
#include "Engine/Component/Components/TextRenderer2DComponent.h"
#include "Engine/Component/Components/TextRenderer3DComponent.h"
#include "App/Scene/Core/Scene.h"
#include "App/Scene/Core/SceneDirector.h"
#include "App/Scene/Core/SceneManager.h"
#include "App/Scene/Core/SceneMemoryCache.h"
#include "App/Scene/Core/SceneSerializer.h"
#include "App/Scene/Generic/GenericScene.h"
#include <imgui.h>
#include <algorithm>
#include <format>
#include <memory>
#include <vector>

namespace {
    const std::string kScenesDirectory = "resources/Scenes";
    constexpr const char* kPayloadPrefab = "CONTENT_BROWSER_PREFAB";
    constexpr const char* kIconEyeOpenKey = "sys_icon_eye_open";
    constexpr const char* kIconEyeClosedKey = "sys_icon_eye_closed";
    constexpr const char* kIconEyeOpenPath = "resources/Textures/Icons/icon_eye_open.png";
    constexpr const char* kIconEyeClosedPath = "resources/Textures/Icons/icon_eye_closed.png";
    constexpr float kMinDropAreaHeight = 32.0f;
    constexpr float kCreateBtnHeight = 24.0f;
    constexpr float kSceneNodeHeight = 24.0f;
    constexpr float kSpawnDistanceForward = 8.0f;
    constexpr float kFocusDistance = 6.0f;
    constexpr float kMinForwardLength = 0.001f;
    constexpr float kHalf = 0.5f;
    constexpr float kTwo = 2.0f;
    constexpr int kNameBufferSize = 128;

    bool sHierarchyEyeIconsLoaded = false;
    std::vector<std::unique_ptr<GameObject>> sFallbackObjects;

    enum class CreationType {
        Empty,
        Cube,
        Sphere,
        Pyramid,
        TriangularPyramid,
        Triangle,
        Square,
        Cylinder,
        Cone,
        Ring,
        Hemisphere,
        Model,
        Line3D,
        FlatRing,
        CylinderEffect,
        Text3D,
        Sprite,
        Triangle2D,
        Circle2D,
        Ring2D,
        Line2D,
        Text2D,
        Camera,
        DirectionalLight,
        PointLight,
        SpotLight,
    };

    void EnsureHierarchyEyeIconsLoaded() {
        if (sHierarchyEyeIconsLoaded) return;
        auto* texMgr = TextureResource::GetTextureManager();
        if (!texMgr) return;

        texMgr->LoadTexture(kIconEyeOpenKey, kIconEyeOpenPath);
        texMgr->LoadTexture(kIconEyeClosedKey, kIconEyeClosedPath);
        sHierarchyEyeIconsLoaded = true;
    }

    D3D12_GPU_DESCRIPTOR_HANDLE GetHierarchyIconHandle(const std::string& key) {
        if (auto* texMgr = TextureResource::GetTextureManager()) {
            if (texMgr->HasTexture(key)) {
                return texMgr->GetGpuHandle(key);
            }
        }
        D3D12_GPU_DESCRIPTOR_HANDLE nullHandle{};
        nullHandle.ptr = 0;
        return nullHandle;
    }

    Vector3 ComputeForwardVectorFromCamera(BaseCamera* activeCam) {
        const Vector3 camRot = activeCam->GetRotation();
        const Matrix4x4 rotMat = Math::MakeRotateMatrix(camRot.x, camRot.y, camRot.z);
        Vector3 forward = { rotMat.m[2][0], rotMat.m[2][1], rotMat.m[2][2] };
        if (Math::Length(forward) < kMinForwardLength) {
            forward = { 0.0f, 0.0f, 1.0f };
        }
        return forward;
    }

    void PlaceObjectInFrontOfActiveCamera(GameObject* createdObj, float distance) {
        auto* cameraMgr = CameraResource::GetCameraManager();
        BaseCamera* activeCam = cameraMgr ? cameraMgr->GetActiveCamera() : nullptr;
        if (!activeCam || !createdObj) return;

        const Vector3 camPos = activeCam->GetPosition();
        const Vector3 forward = ComputeForwardVectorFromCamera(activeCam);
        createdObj->SetPosition({
            camPos.x + forward.x * distance,
            camPos.y + forward.y * distance,
            camPos.z + forward.z * distance
        });
    }

    std::vector<GameObject*> CollectSceneGameObjects() {
        const auto& allObjects = SceneHierarchy::GetInstance()->GetObjects();
        std::vector<GameObject*> gameObjects;
        for (auto* obj : allObjects) {
            if (auto* go = dynamic_cast<GameObject*>(obj)) {
                gameObjects.push_back(go);
            }
        }
        return gameObjects;
    }

    const char* ResolveDefaultObjectName(CreationType type) {
        switch (type) {
        case CreationType::Cube:              return "Cube";
        case CreationType::Sphere:            return "Sphere";
        case CreationType::Pyramid:           return "Pyramid";
        case CreationType::TriangularPyramid: return "TriangularPyramid";
        case CreationType::Triangle:          return "Triangle";
        case CreationType::Square:            return "Square";
        case CreationType::Cylinder:          return "Cylinder";
        case CreationType::Cone:              return "Cone";
        case CreationType::Ring:              return "Ring";
        case CreationType::Hemisphere:        return "Hemisphere";
        case CreationType::Model:             return "Model";
        case CreationType::Line3D:            return "Line3D";
        case CreationType::FlatRing:          return "FlatRing";
        case CreationType::CylinderEffect:    return "CylinderEffect";
        case CreationType::Text3D:            return "Text3D";
        case CreationType::Sprite:            return "Sprite";
        case CreationType::Triangle2D:        return "Triangle2D";
        case CreationType::Circle2D:          return "Circle2D";
        case CreationType::Ring2D:            return "Ring2D";
        case CreationType::Line2D:            return "Line2D";
        case CreationType::Text2D:            return "Text2D";
        case CreationType::Camera:            return "Camera";
        case CreationType::DirectionalLight:  return "DirectionalLight";
        case CreationType::PointLight:        return "PointLight";
        case CreationType::SpotLight:         return "SpotLight";
        default:                              return "GameObject";
        }
    }

    void CreateNewGameObjectInCurrentScene(CreationType type = CreationType::Empty) {
        const std::string defaultName = ResolveDefaultObjectName(type);
        auto* currentScene = SceneManager::GetInstance()->GetCurrentScene();
        GameObject* createdObj = nullptr;
        if (auto* genericScene = dynamic_cast<GenericScene*>(currentScene)) {
            createdObj = genericScene->CreateGameObject(defaultName);
        } else {
            auto newObj = std::make_unique<GameObject>(defaultName);
            createdObj = newObj.get();
            sFallbackObjects.push_back(std::move(newObj));
        }

        if (!createdObj) return;

        if (type == CreationType::Sprite || type == CreationType::Triangle2D ||
            type == CreationType::Circle2D || type == CreationType::Ring2D ||
            type == CreationType::Line2D) {
            auto* sr = createdObj->AddComponent<SpriteRendererComponent>();
            if (type == CreationType::Sprite) {
                sr->SetShapeType(SpriteRendererComponent::ShapeType::Sprite);
            } else if (type == CreationType::Triangle2D) {
                sr->SetShapeType(SpriteRendererComponent::ShapeType::Triangle);
            } else if (type == CreationType::Circle2D) {
                sr->SetShapeType(SpriteRendererComponent::ShapeType::Circle);
            } else if (type == CreationType::Ring2D) {
                sr->SetShapeType(SpriteRendererComponent::ShapeType::Ring);
            } else if (type == CreationType::Line2D) {
                sr->SetShapeType(SpriteRendererComponent::ShapeType::Line);
            }
            createdObj->Ensure2DPosition();
        } else if (type == CreationType::Text2D) {
            createdObj->AddComponent<TextRenderer2DComponent>();
            createdObj->Ensure2DPosition();
        } else if (type == CreationType::Text3D) {
            createdObj->AddComponent<TextRenderer3DComponent>();
            PlaceObjectInFrontOfActiveCamera(createdObj, kSpawnDistanceForward);
        } else if (type == CreationType::Camera) {
            createdObj->AddComponent<CameraComponent>();
        } else if (type == CreationType::DirectionalLight) {
            auto* light = createdObj->AddComponent<LightComponent>();
            light->SetLightType(LightComponent::LightType::Directional);
        } else if (type == CreationType::PointLight) {
            auto* light = createdObj->AddComponent<LightComponent>();
            light->SetLightType(LightComponent::LightType::Point);
        } else if (type == CreationType::SpotLight) {
            auto* light = createdObj->AddComponent<LightComponent>();
            light->SetLightType(LightComponent::LightType::Spot);
        } else if (type != CreationType::Empty) {
            auto* mr = createdObj->AddComponent<MeshRendererComponent>();
            switch (type) {
            case CreationType::Cube:              mr->SetMeshType(MeshRendererComponent::MeshType::Cube); break;
            case CreationType::Sphere:            mr->SetMeshType(MeshRendererComponent::MeshType::Sphere); break;
            case CreationType::Pyramid:           mr->SetMeshType(MeshRendererComponent::MeshType::Pyramid); break;
            case CreationType::TriangularPyramid: mr->SetMeshType(MeshRendererComponent::MeshType::TriangularPyramid); break;
            case CreationType::Triangle:          mr->SetMeshType(MeshRendererComponent::MeshType::Triangle); break;
            case CreationType::Square:            mr->SetMeshType(MeshRendererComponent::MeshType::Square); break;
            case CreationType::Cylinder:          mr->SetMeshType(MeshRendererComponent::MeshType::Cylinder); break;
            case CreationType::Cone:              mr->SetMeshType(MeshRendererComponent::MeshType::Cone); break;
            case CreationType::Ring:              mr->SetMeshType(MeshRendererComponent::MeshType::Ring); break;
            case CreationType::Hemisphere:        mr->SetMeshType(MeshRendererComponent::MeshType::Hemisphere); break;
            case CreationType::Model:             mr->SetMeshType(MeshRendererComponent::MeshType::Model); break;
            case CreationType::Line3D:            mr->SetMeshType(MeshRendererComponent::MeshType::Line); break;
            case CreationType::FlatRing:          mr->SetMeshType(MeshRendererComponent::MeshType::FlatRing); break;
            case CreationType::CylinderEffect:    mr->SetMeshType(MeshRendererComponent::MeshType::CylinderEffect); break;
            default: break;
            }
            PlaceObjectInFrontOfActiveCamera(createdObj, kSpawnDistanceForward);
        }

        SceneHierarchy::GetInstance()->SetSelected(createdObj);
        CommandHistory::GetInstance()->PushCommand(std::make_unique<CreateGameObjectCommand>(createdObj));
        Log::Write(std::format(L"[Hierarchy] 新規 GameObject「{}」を作成しました。", ConvertString(createdObj->GetName())));
    }
}

bool DebugHierarchyPanel::RenderEyeVisibilityButton(const char* strId, bool isVisible) {
    EnsureHierarchyEyeIconsLoaded();

    constexpr float kIconBtnWidth = 18.0f;
    constexpr float kIconDisplaySize = 14.0f;
    constexpr float kVerticalAlignOffsetY = -1.5f;
    constexpr float kEyeWidthRatio = 0.58f;
    constexpr float kEyeHeightRatio = 0.28f;
    constexpr float kStrokeThickness = 1.5f;
    constexpr float kPupilRadiusRatio = 0.45f;
    constexpr float kSlashWidthRatio = 0.65f;
    constexpr float kSlashHeightRatio = 0.75f;

    const float frameHeight = ImGui::GetFrameHeight();
    ImGui::SetNextItemAllowOverlap();
    const bool clicked = ImGui::InvisibleButton(strId, ImVec2(kIconBtnWidth, frameHeight));
    const bool hovered = ImGui::IsItemHovered();

    const ImVec2 rectMin = ImGui::GetItemRectMin();
    const ImVec2 rectMax = ImGui::GetItemRectMax();
    const ImVec2 center = { (rectMin.x + rectMax.x) * kHalf, (rectMin.y + rectMax.y) * kHalf + kVerticalAlignOffsetY };
    ImDrawList* drawList = ImGui::GetWindowDrawList();

    const ImU32 eyeTintColor = isVisible
        ? (hovered ? IM_COL32(255, 255, 255, 255) : IM_COL32(215, 222, 235, 230))
        : (hovered ? IM_COL32(190, 195, 205, 240) : IM_COL32(100, 105, 115, 160));

    const auto handle = GetHierarchyIconHandle(isVisible ? kIconEyeOpenKey : kIconEyeClosedKey);
    if (handle.ptr != 0) {
        const ImVec2 iconMin = { center.x - kIconDisplaySize * kHalf, center.y - kIconDisplaySize * kHalf };
        const ImVec2 iconMax = { center.x + kIconDisplaySize * kHalf, center.y + kIconDisplaySize * kHalf };
        drawList->AddImage(static_cast<ImTextureID>(handle.ptr), iconMin, iconMax, ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f), eyeTintColor);
    } else {
        const float eyeHalfW = kIconDisplaySize * kEyeWidthRatio * kHalf;
        const float eyeH = kIconDisplaySize * kEyeHeightRatio;
        const ImVec2 pL = { center.x - eyeHalfW, center.y };
        const ImVec2 pR = { center.x + eyeHalfW, center.y };

        if (isVisible) {
            drawList->AddBezierCubic(
                pL, { center.x - eyeHalfW * kHalf, center.y - eyeH },
                { center.x + eyeHalfW * kHalf, center.y - eyeH }, pR, eyeTintColor, kStrokeThickness);
            drawList->AddBezierCubic(
                pL, { center.x - eyeHalfW * kHalf, center.y + eyeH },
                { center.x + eyeHalfW * kHalf, center.y + eyeH }, pR, eyeTintColor, kStrokeThickness);
            drawList->AddCircleFilled(center, eyeH * kPupilRadiusRatio, eyeTintColor);
        } else {
            drawList->AddBezierCubic(
                pL, { center.x - eyeHalfW * kHalf, center.y + eyeH * kHalf },
                { center.x + eyeHalfW * kHalf, center.y + eyeH * kHalf }, pR, eyeTintColor, kStrokeThickness);
            drawList->AddLine(
                { center.x - eyeHalfW * kSlashWidthRatio, center.y + eyeH * kSlashHeightRatio },
                { center.x + eyeHalfW * kSlashWidthRatio, center.y - eyeH * kSlashHeightRatio },
                eyeTintColor, kStrokeThickness);
        }
    }

    if (hovered) {
        ImGui::SetTooltip(isVisible ? "表示中 (クリックで非表示)" : "非表示中 (クリックで表示)");
    }
    return clicked;
}

void DebugHierarchyPanel::CacheCurrentSceneAction(const std::string& currentSceneName) {
    if (currentSceneName.empty() || currentSceneName == "None") return;
    const auto gameObjects = CollectSceneGameObjects();
    const std::string jsonStr = SceneSerializer::SerializeToString(currentSceneName, gameObjects);
    SceneMemoryCache::GetInstance()->SetCache(currentSceneName, jsonStr);
}

void DebugHierarchyPanel::SaveCurrentSceneAction(const std::string& currentSceneName) {
    if (currentSceneName.empty() || currentSceneName == "None") {
        Log::Write(L"[Scene] 有効なシーンが開かれていないため、保存をスキップしました。");
        return;
    }

    const std::string scenePath = kScenesDirectory + "/" + currentSceneName + ".json";
    const auto gameObjects = CollectSceneGameObjects();
    if (SceneSerializer::SaveScene(scenePath, currentSceneName, gameObjects)) {
        SceneMemoryCache::GetInstance()->ClearCache(currentSceneName);
        Log::Write(std::format(L"[Scene] 現在のシーン「{}」({} 個の GameObject) を「{}」に正常保存しました！",
            ConvertString(currentSceneName), gameObjects.size(), ConvertString(scenePath)));
        EditorNotification::ShowSuccess("シーン「" + currentSceneName + "」を保存しました");
    } else {
        Log::Write(std::format(L"[Scene] シーン「{}」の保存に失敗しました。", ConvertString(currentSceneName)));
        EditorNotification::ShowWarning("シーン「" + currentSceneName + "」の保存に失敗しました");
    }
}

bool DebugHierarchyPanel::ConfirmExitAndSave(HWND hwnd) {
    const std::string currentSceneName = SceneManager::GetInstance()->GetCurrentSceneName();
    const std::wstring msg =
        L"エディタでの変更を保存してから終了しますか？\n\n"
        L"【はい】: 変更を保存して終了\n"
        L"【いいえ】: 保存せずに終了 (変更を破棄して元通りにする)\n"
        L"【キャンセル】: 終了を取り消す";
    const int result = MessageBoxW(hwnd, msg.c_str(), L"終了の確認 - ZuizuiEngine", MB_YESNOCANCEL | MB_ICONQUESTION);
    if (result == IDYES) {
        if (!currentSceneName.empty() && currentSceneName != "None") {
            CacheCurrentSceneAction(currentSceneName);
        }
        SceneMemoryCache::GetInstance()->SaveAllDirtyToDisk(kScenesDirectory);
        return true;
    } else if (result == IDNO) {
        SceneMemoryCache::GetInstance()->ClearAll();
        return true;
    }
    return false;
}

void DebugHierarchyPanel::FocusOnSelectedObject() {
    IGameObject* selected = SceneHierarchy::GetInstance()->GetSelected();
    if (!selected) return;

    Vector3 targetPos = { 0.0f, 0.0f, 0.0f };
    if (auto* go = dynamic_cast<GameObject*>(selected)) {
        targetPos = go->GetPosition();
    } else if (auto* baseCam = dynamic_cast<BaseCamera*>(selected)) {
        targetPos = baseCam->GetPosition();
    }

    auto* cameraMgr = CameraResource::GetCameraManager();
    BaseCamera* activeCam = cameraMgr ? cameraMgr->GetActiveCamera() : nullptr;
    if (!activeCam) return;

    const Vector3 forward = ComputeForwardVectorFromCamera(activeCam);
    const Vector3 newCamPos = {
        targetPos.x - forward.x * kFocusDistance,
        targetPos.y - forward.y * kFocusDistance,
        targetPos.z - forward.z * kFocusDistance
    };
    activeCam->SetPosition(newCamPos);

    auto* currentScene = SceneManager::GetInstance()->GetCurrentScene();
    const std::string activeName = cameraMgr->GetActiveCameraName();
    if (auto* genericScene = dynamic_cast<GenericScene*>(currentScene)) {
        for (const auto& obj : genericScene->GetGameObjects()) {
            if (obj && obj->GetName() == activeName && obj->GetComponent<CameraComponent>()) {
                obj->SetPosition(newCamPos);
                break;
            }
        }
    }

    Log::Write(std::format(L"[Editor] 選択オブジェクト「{}」にカメラをフォーカスしました (Fキー)。",
        ConvertString(selected->GetName())));
}

void DebugHierarchyPanel::DestroyGameObjectInCurrentScene(GameObject* gameObject) {
    if (!gameObject) return;
    const std::string name = gameObject->GetName();

    if (auto engine = EngineResource::GetEngine()) {
        if (auto dxCommon = engine->GetDxCommon()) {
            dxCommon->FlushGPU();
        }
    }

    auto* currentScene = SceneManager::GetInstance()->GetCurrentScene();
    std::unique_ptr<GameObject> detached;
    if (currentScene) {
        detached = currentScene->DetachGameObject(gameObject);
    }
    if (!detached) {
        SceneHierarchy::GetInstance()->Unregister(gameObject);
        auto it = std::find_if(sFallbackObjects.begin(), sFallbackObjects.end(),
            [gameObject](const std::unique_ptr<GameObject>& ptr) {
                return ptr.get() == gameObject;
            });
        if (it != sFallbackObjects.end()) {
            detached = std::move(*it);
            sFallbackObjects.erase(it);
        }
    }

    if (detached) {
        CommandHistory::GetInstance()->PushCommand(std::make_unique<DeleteGameObjectCommand>(std::move(detached)));
    }

    Log::Write(std::format(L"[Hierarchy] GameObject「{}」を削除しました。", ConvertString(name)));
}

void DebugHierarchyPanel::ClearFallbackObjects() {
    sFallbackObjects.clear();
}

void DebugHierarchyPanel::RenderCreateGameObjectMenuItems() {
    if (ImGui::MenuItem("Create Empty")) {
        CreateNewGameObjectInCurrentScene(CreationType::Empty);
    }
    ImGui::Separator();
    if (ImGui::BeginMenu("3D Object")) {
        struct MenuItemDef { const char* label; CreationType type; };
        constexpr MenuItemDef k3DItems[] = {
            { "Cube",               CreationType::Cube },
            { "Sphere",             CreationType::Sphere },
            { "Cylinder",           CreationType::Cylinder },
            { "Cone",               CreationType::Cone },
            { "Pyramid",            CreationType::Pyramid },
            { "Triangular Pyramid", CreationType::TriangularPyramid },
            { "Square (Plane)",     CreationType::Square },
            { "Triangle",           CreationType::Triangle },
            { "Ring",               CreationType::Ring },
            { "Hemisphere",         CreationType::Hemisphere },
            { "Line (3D)",          CreationType::Line3D },
            { "Flat Ring",          CreationType::FlatRing },
            { "Cylinder Effect",    CreationType::CylinderEffect },
            { "Model",              CreationType::Model },
            { "Text (3D)",          CreationType::Text3D }
        };
        for (const auto& item : k3DItems) {
            if (ImGui::MenuItem(item.label)) {
                CreateNewGameObjectInCurrentScene(item.type);
            }
        }
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("2D Object")) {
        struct MenuItemDef { const char* label; CreationType type; };
        constexpr MenuItemDef k2DItems[] = {
            { "Sprite",        CreationType::Sprite },
            { "Triangle (2D)", CreationType::Triangle2D },
            { "Circle (2D)",   CreationType::Circle2D },
            { "Ring (2D)",     CreationType::Ring2D },
            { "Line (2D)",     CreationType::Line2D },
            { "Text (2D)",     CreationType::Text2D }
        };
        for (const auto& item : k2DItems) {
            if (ImGui::MenuItem(item.label)) {
                CreateNewGameObjectInCurrentScene(item.type);
            }
        }
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("Light")) {
        if (ImGui::MenuItem("Directional Light")) {
            CreateNewGameObjectInCurrentScene(CreationType::DirectionalLight);
        }
        if (ImGui::MenuItem("Point Light")) {
            CreateNewGameObjectInCurrentScene(CreationType::PointLight);
        }
        if (ImGui::MenuItem("Spot Light")) {
            CreateNewGameObjectInCurrentScene(CreationType::SpotLight);
        }
        ImGui::EndMenu();
    }
    if (ImGui::MenuItem("Camera")) {
        CreateNewGameObjectInCurrentScene(CreationType::Camera);
    }
}

void DebugHierarchyPanel::DrawHierarchyWindow(
    bool* show,
    const char* wsSuffix,
    SceneViewWindow* sceneViewWindow,
    bool& isSceneSelected,
    bool& showInternalObjects
) {
    const std::string hierarchyTitle = DebugEditor::FormatWorkspaceWindowName("ヒエラルキー", "Hierarchy", wsSuffix);
    if (ImGui::Begin(hierarchyTitle.c_str(), show)) {
        if (ImGui::Button("+ Create GameObject", ImVec2(-1.0f, kCreateBtnHeight))) {
            ImGui::OpenPopup("CreateGameObjectPopup");
        }
        if (ImGui::BeginPopup("CreateGameObjectPopup")) {
            RenderCreateGameObjectMenuItems();
            ImGui::EndPopup();
        }
        ImGui::Separator();

        if (auto* currentSceneObj = dynamic_cast<Scene*>(SceneManager::GetInstance()->GetCurrentScene())) {
            constexpr ImVec4 kSceneActiveBgColor = { 0.18f, 0.32f, 0.52f, 1.0f };
            constexpr ImVec4 kSceneNormalBgColor = { 0.10f, 0.15f, 0.24f, 0.85f };
            constexpr ImVec4 kSceneActiveTextColor = { 0.45f, 0.85f, 1.0f, 1.0f };
            constexpr int kPushedSceneColorCount = 3;

            const std::string sceneTitle = "[Scene] " + currentSceneObj->GetSceneName() + " [Active]";
            ImGui::PushStyleColor(ImGuiCol_Header, isSceneSelected ? kSceneActiveBgColor : kSceneNormalBgColor);
            ImGui::PushStyleColor(ImGuiCol_HeaderHovered, kSceneActiveBgColor);
            ImGui::PushStyleColor(ImGuiCol_Text, kSceneActiveTextColor);
            const bool isNodeClicked = ImGui::Selectable(sceneTitle.c_str(), isSceneSelected, 0, ImVec2(0.0f, kSceneNodeHeight));
            ImGui::PopStyleColor(kPushedSceneColorCount);

            if (isNodeClicked) {
                isSceneSelected = true;
                SceneHierarchy::GetInstance()->SetSelected(nullptr);
            }

            if (ImGui::BeginPopupContextItem("SceneContextMenu")) {
                ImGui::TextColored(kSceneActiveTextColor, "[Scene] %s", currentSceneObj->GetSceneName().c_str());
                ImGui::Separator();

                if (ImGui::MenuItem("Inspect SceneDirector (ディレクターを開く)")) {
                    isSceneSelected = true;
                    SceneHierarchy::GetInstance()->SetSelected(nullptr);
                }

                if (auto* director = currentSceneObj->GetDirector()) {
                    const auto registeredScripts = ScriptRegistry::GetInstance().GetRegisteredScriptNames();
                    if (ImGui::BeginMenu("+ Attach Script (スクリプトを追加)")) {
                        if (registeredScripts.empty()) {
                            ImGui::TextDisabled("登録済みスクリプトがありません");
                        } else {
                            for (const auto& sName : registeredScripts) {
                                if (ImGui::MenuItem(sName.c_str())) {
                                    if (auto newScript = ScriptRegistry::GetInstance().CreateScript(sName)) {
                                        director->AddScript(std::move(newScript));
                                    }
                                }
                            }
                        }
                        ImGui::EndMenu();
                    }
                }

                ImGui::Separator();
                if (ImGui::MenuItem("Save Scene (シーン保存)")) {
                    SaveCurrentSceneAction(currentSceneObj->GetSceneName());
                }
                if (ImGui::MenuItem("Reload Scene (シーン再読み込み)")) {
                    SceneMemoryCache::GetInstance()->ClearCache(currentSceneObj->GetSceneName());
                    SceneManager::GetInstance()->ChangeSceneImmediate(currentSceneObj->GetSceneName());
                }
                ImGui::EndPopup();
            }

            ImGui::Spacing();
            ImGui::TextDisabled("── GameObjects ──");
            ImGui::SameLine();
            ImGui::Checkbox("内部表示##ShowInternal", &showInternalObjects);
        }

        const auto& objects = SceneHierarchy::GetInstance()->GetObjects();
        IGameObject* selected = SceneHierarchy::GetInstance()->GetSelected();
        GameObject* objToDelete = nullptr;

        for (size_t i = 0; i < objects.size(); ++i) {
            auto* obj = objects[i];
            if (!obj) continue;
            if (!showInternalObjects && obj->IsHiddenInHierarchy()) {
                continue;
            }

            ImGui::PushID(static_cast<int>(i));
            auto* go = dynamic_cast<GameObject*>(obj);
            const bool isSelected = (obj == selected);

            if (go) {
                constexpr float kEyeBtnWidth = 18.0f;
                constexpr float kDeleteBtnWidth = 14.0f;
                constexpr float kItemSpacing = 4.0f;
                constexpr float kRightPadding = 4.0f;
                constexpr ImVec4 kNormalTextColor = { 0.5f, 0.5f, 0.5f, 0.7f };
                constexpr ImVec4 kHoveredTextColor = { 1.0f, 1.0f, 1.0f, 1.0f };
                constexpr ImVec4 kActiveCamColor = { 0.35f, 0.85f, 1.0f, 1.0f };

                const float rowStartX = ImGui::GetCursorPosX();
                const float rowStartY = ImGui::GetCursorPosY();
                const float availWidth = ImGui::GetContentRegionAvail().x;
                const float frameHeight = ImGui::GetFrameHeight();

                const ImVec2 rowScreenMin = ImGui::GetCursorScreenPos();
                const ImVec2 rowScreenMax = ImVec2(rowScreenMin.x + availWidth, rowScreenMin.y + frameHeight);
                const ImVec2 mousePos = ImGui::GetIO().MousePos;
                const bool isMouseInRow = (mousePos.x >= rowScreenMin.x && mousePos.x <= rowScreenMax.x &&
                                           mousePos.y >= rowScreenMin.y && mousePos.y <= rowScreenMax.y) &&
                                          ImGui::IsWindowHovered(ImGuiHoveredFlags_RootAndChildWindows);

                bool isActiveCam = false;
                if (auto* cameraMgr = CameraResource::GetCameraManager()) {
                    if (go->GetComponent<CameraComponent>() && obj->GetName() == cameraMgr->GetActiveCameraName()) {
                        isActiveCam = true;
                    }
                }

                std::string label = obj->GetName();
                if (isActiveCam) {
                    label += " [Active]";
                    ImGui::PushStyleColor(ImGuiCol_Text, kActiveCamColor);
                }

                ImGuiSelectableFlags selectableFlags = ImGuiSelectableFlags_AllowOverlap;
                if (isMouseInRow && !isSelected) {
                    selectableFlags |= ImGuiSelectableFlags_Highlight;
                }

                ImGui::Selectable(label.c_str(), isSelected, selectableFlags, ImVec2(0.0f, 0.0f));
                const float nextRowY = ImGui::GetCursorPosY();

                if (isActiveCam) {
                    ImGui::PopStyleColor();
                }

                const bool isRowHovered = ImGui::IsItemHovered();
                const bool isRowDoubleClicked = isRowHovered && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left);
                const bool isRowClickedL = ImGui::IsItemClicked(ImGuiMouseButton_Left);
                const bool isRowClickedM = ImGui::IsItemClicked(ImGuiMouseButton_Middle);
                const bool isRowClickedR = ImGui::IsItemClicked(ImGuiMouseButton_Right);

                if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_SourceAllowNullID)) {
                    const std::string& uuid = go->GetUUID();
                    ImGui::SetDragDropPayload("DND_GAMEOBJECT_UUID", uuid.c_str(), (uuid.length() + 1) * sizeof(char));
                    ImGui::Text("GameObject: %s", go->GetName().c_str());
                    ImGui::EndDragDropSource();
                }

                if (ImGui::BeginPopupContextItem()) {
                    if (ImGui::MenuItem("Save as Prefab (プレハブとして保存)")) {
                        const std::string prefabFilePath = "resources/Prefabs/" + go->GetName() + ".prefab";
                        PrefabManager::GetInstance().SavePrefab(prefabFilePath, go);
                        EditorNotification::ShowSuccess("プレハブ「" + go->GetName() + "」を保存しました");
                    }
                    ImGui::Separator();
                    if (ImGui::MenuItem("削除 (Delete)")) {
                        objToDelete = go;
                    }
                    ImGui::EndPopup();
                }

                const float iconsTotalWidth = kEyeBtnWidth + kItemSpacing + kDeleteBtnWidth + kRightPadding;
                const float iconsStartX = (std::max)(rowStartX, rowStartX + availWidth - iconsTotalWidth);
                ImGui::SetCursorPos(ImVec2(iconsStartX, rowStartY));

                const bool isVisible = obj->IsVisible();
                const std::string eyeBtnId = "##eye_vis_" + obj->GetName() + "_" + std::to_string(i);
                const bool eyeClicked = RenderEyeVisibilityButton(eyeBtnId.c_str(), isVisible);
                const bool isEyeHovered = ImGui::IsItemHovered();
                if (eyeClicked) {
                    obj->SetVisible(!isVisible);
                }

                ImGui::SameLine();
                ImGui::SetNextItemAllowOverlap();
                const ImVec2 btnPos = ImGui::GetCursorPos();
                bool delClicked = false;
                if (ImGui::InvisibleButton("##del_btn", ImVec2(kDeleteBtnWidth, ImGui::GetTextLineHeight()))) {
                    delClicked = true;
                    objToDelete = go;
                }
                const bool isDelHovered = ImGui::IsItemHovered();

                ImGui::SetCursorPos(btnPos);
                ImGui::TextColored(isDelHovered ? kHoveredTextColor : kNormalTextColor, "x");

                const bool isIconActive = isEyeHovered || isDelHovered || eyeClicked || delClicked;
                if (!isIconActive) {
                    if (isRowDoubleClicked) {
                        isSceneSelected = false;
                        SceneHierarchy::GetInstance()->SetSelected(obj);
                        FocusOnSelectedObject();
                    } else if (isRowClickedL) {
                        isSceneSelected = false;
                        SceneHierarchy::GetInstance()->SetSelected(obj);
                        if (sceneViewWindow) {
                            sceneViewWindow->SetGizmoOperation(SceneViewWindow::GizmoOperation::Translate);
                        }
                    } else if (isRowClickedM) {
                        isSceneSelected = false;
                        SceneHierarchy::GetInstance()->SetSelected(obj);
                        if (sceneViewWindow) {
                            sceneViewWindow->SetGizmoOperation(SceneViewWindow::GizmoOperation::Rotate);
                        }
                    } else if (isRowClickedR) {
                        isSceneSelected = false;
                        SceneHierarchy::GetInstance()->SetSelected(obj);
                        if (sceneViewWindow) {
                            sceneViewWindow->SetGizmoOperation(SceneViewWindow::GizmoOperation::Scale);
                        }
                    }
                }

                ImGui::SetCursorPos(ImVec2(rowStartX, nextRowY));
            } else {
                ImGui::Selectable(obj->GetName().c_str(), isSelected);
                if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                    SceneHierarchy::GetInstance()->SetSelected(obj);
                    if (sceneViewWindow) {
                        sceneViewWindow->SetGizmoOperation(SceneViewWindow::GizmoOperation::Translate);
                    }
                } else if (ImGui::IsItemClicked(ImGuiMouseButton_Middle)) {
                    SceneHierarchy::GetInstance()->SetSelected(obj);
                    if (sceneViewWindow) {
                        sceneViewWindow->SetGizmoOperation(SceneViewWindow::GizmoOperation::Rotate);
                    }
                } else if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) {
                    SceneHierarchy::GetInstance()->SetSelected(obj);
                    if (sceneViewWindow) {
                        sceneViewWindow->SetGizmoOperation(SceneViewWindow::GizmoOperation::Scale);
                    }
                }

                if (ImGui::BeginDragDropTarget()) {
                    if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload(kPayloadPrefab)) {
                        const char* prefabPath = static_cast<const char*>(payload->Data);
                        if (auto* newObj = SceneManager::GetInstance()->Instantiate(prefabPath)) {
                            SceneHierarchy::GetInstance()->SetSelected(newObj);
                        }
                    }
                    ImGui::EndDragDropTarget();
                }
            }

            ImGui::PopID();
        }

        if (objToDelete) {
            DestroyGameObjectInCurrentScene(objToDelete);
        }

        const ImVec2 remainingSpace = ImGui::GetContentRegionAvail();
        const float dropHeight = (remainingSpace.y > kMinDropAreaHeight) ? remainingSpace.y : kMinDropAreaHeight;
        ImGui::Dummy(ImVec2(remainingSpace.x, dropHeight));
        if (ImGui::BeginDragDropTarget()) {
            if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload(kPayloadPrefab)) {
                const char* prefabPath = static_cast<const char*>(payload->Data);
                if (auto* newObj = SceneManager::GetInstance()->Instantiate(prefabPath)) {
                    SceneHierarchy::GetInstance()->SetSelected(newObj);
                }
            }
            ImGui::EndDragDropTarget();
        }

        if (ImGui::BeginPopupContextWindow("HierarchyContextMenu", ImGuiPopupFlags_MouseButtonRight | ImGuiPopupFlags_NoOpenOverItems)) {
            RenderCreateGameObjectMenuItems();
            ImGui::EndPopup();
        }
    }
    ImGui::End();
}

void DebugHierarchyPanel::DrawInspectorWindow(bool* show, const char* wsSuffix, bool isSceneSelected) {
    const std::string inspectorTitle = DebugEditor::FormatWorkspaceWindowName("インスペクター", "Inspector", wsSuffix);
    if (ImGui::Begin(inspectorTitle.c_str(), show)) {
        IGameObject* selected = SceneHierarchy::GetInstance()->GetSelected();
        auto* currentSceneObj = dynamic_cast<Scene*>(SceneManager::GetInstance()->GetCurrentScene());

        if (isSceneSelected && currentSceneObj && currentSceneObj->GetDirector()) {
            currentSceneObj->GetDirector()->DrawInspector();
        } else if (selected) {
            char nameBuf[kNameBufferSize];
            strcpy_s(nameBuf, selected->GetName().c_str());

            auto* selectedGo = dynamic_cast<GameObject*>(selected);
            const float availWidth = ImGui::GetContentRegionAvail().x;
            const char* kPrefabBtnText = "Save as Prefab";
            const float prefabBtnWidth = ImGui::CalcTextSize(kPrefabBtnText).x + ImGui::GetStyle().FramePadding.x * kTwo;
            const float nameFieldWidth = selectedGo
                ? (availWidth - prefabBtnWidth - ImGui::GetStyle().ItemSpacing.x)
                : availWidth;

            ImGui::SetNextItemWidth(nameFieldWidth);
            if (ImGui::InputText("##ObjectName", nameBuf, sizeof(nameBuf), ImGuiInputTextFlags_EnterReturnsTrue)) {
                selected->SetName(nameBuf);
            }
            if (ImGui::IsItemHovered()) {
                ImGui::SetTooltip("オブジェクト名 (Enterで確定)");
            }

            if (selectedGo) {
                ImGui::SameLine();
                if (ImGui::Button(kPrefabBtnText, ImVec2(prefabBtnWidth, 0.0f))) {
                    const std::string prefabFilePath = "resources/Prefabs/" + selectedGo->GetName() + ".prefab";
                    PrefabManager::GetInstance().SavePrefab(prefabFilePath, selectedGo);
                    EditorNotification::ShowSuccess("プレハブ「" + selectedGo->GetName() + "」を保存しました");
                }
                if (ImGui::IsItemHovered()) {
                    ImGui::SetTooltip("このオブジェクトをプレハブとして保存します (resources/Prefabs/)");
                }
            }

            ImGui::Separator();
            selected->DrawInspector();
        } else {
            ImGui::Text("オブジェクトが選択されていません。");
        }
    }
    ImGui::End();
}
#endif
