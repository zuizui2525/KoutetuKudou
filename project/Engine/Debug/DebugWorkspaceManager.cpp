#ifdef _USEIMGUI
#include "Engine/Debug/DebugWorkspaceManager.h"
#include <imgui.h>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace {
    constexpr const char* kWorkspacesConfigFilePath = "resources/Config/Workspaces.json";
    constexpr const char* kLayoutsDirectoryPath     = "resources/Config/Layouts";
    constexpr const char* kLayoutFileExtension      = ".ini";
    constexpr const char* kDefaultWorkspaceId       = "layout";
    constexpr const char* kDefaultWorkspaceName     = "メイン";
    constexpr const char* kParticleStudioId         = "particle_studio";
    constexpr const char* kParticleStudioName       = "パーティクルスタジオ";
    constexpr const char* kCustomWorkspaceIdPrefix  = "custom_";
    constexpr size_t kMainWorkspaceIndex            = 0;
    constexpr size_t kTrueLiteralLength             = 4;
    constexpr size_t kFalseLiteralLength            = 5;
    constexpr size_t kSingleDigitLiteralLength      = 1;

    bool ExtractJsonBool(const std::string& block, const std::string& key, bool defaultVal) {
        const std::string searchKey = "\"" + key + "\":";
        const size_t pos = block.find(searchKey);
        if (pos == std::string::npos) return defaultVal;

        size_t valStart = pos + searchKey.length();
        while (valStart < block.length() && (block[valStart] == ' ' || block[valStart] == '\t')) {
            ++valStart;
        }
        if (block.substr(valStart, kTrueLiteralLength) == "true" ||
            block.substr(valStart, kSingleDigitLiteralLength) == "1") {
            return true;
        }
        if (block.substr(valStart, kFalseLiteralLength) == "false" ||
            block.substr(valStart, kSingleDigitLiteralLength) == "0") {
            return false;
        }
        return defaultVal;
    }

    std::string ExtractJsonString(const std::string& block, const std::string& key, const std::string& defaultVal = "") {
        const std::string searchKey = "\"" + key + "\":";
        const size_t pos = block.find(searchKey);
        if (pos == std::string::npos) return defaultVal;

        const size_t quoteStart = block.find('\"', pos + searchKey.length());
        if (quoteStart == std::string::npos) return defaultVal;

        const size_t quoteEnd = block.find('\"', quoteStart + 1);
        if (quoteEnd == std::string::npos) return defaultVal;

        return block.substr(quoteStart + 1, quoteEnd - quoteStart - 1);
    }

    int ExtractJsonInt(const std::string& block, const std::string& key, int defaultVal = 0) {
        const std::string searchKey = "\"" + key + "\":";
        const size_t pos = block.find(searchKey);
        if (pos == std::string::npos) return defaultVal;

        size_t valStart = pos + searchKey.length();
        while (valStart < block.length() && (block[valStart] == ' ' || block[valStart] == '\t')) {
            ++valStart;
        }
        try {
            return std::stoi(block.substr(valStart));
        } catch (...) {
            return defaultVal;
        }
    }
}

DebugWorkspaceManager::DebugWorkspaceManager() {
    WorkspaceDefinition layoutWs;
    layoutWs.id = kDefaultWorkspaceId;
    layoutWs.name = kDefaultWorkspaceName;
    layoutWs.isParticleStudio = false;
    layoutWs.isCustom = false;
    layoutWs.windowState = MakeDefaultMainWindowState();
    workspaces_.push_back(layoutWs);

    WorkspaceDefinition studioWs;
    studioWs.id = kParticleStudioId;
    studioWs.name = kParticleStudioName;
    studioWs.isParticleStudio = true;
    studioWs.isCustom = false;
    studioWs.windowState = MakeDefaultParticleStudioWindowState();
    workspaces_.push_back(studioWs);

    for (auto& ws : workspaces_) {
        LoadWorkspaceLayoutIni(ws);
    }
    if (!workspaces_.empty() && !workspaces_[kMainWorkspaceIndex].layoutData.empty()) {
        const auto& mainLayout = workspaces_[kMainWorkspaceIndex].layoutData;
        ImGui::LoadIniSettingsFromMemory(mainLayout.c_str(), mainLayout.size());
    }
}

WorkspaceWindowState DebugWorkspaceManager::MakeDefaultMainWindowState() {
    WorkspaceWindowState state{};
    state.showSceneView      = true;
    state.showGameView       = true;
    state.showHierarchy      = true;
    state.showInspector      = true;
    state.showConsole        = true;
    state.showParticleStudio = false;
    state.showPostProcess    = false;
    state.showEffectList     = false;
    state.showPerfMonitor    = true;
    state.showContentBrowser = true;
    state.showMapStudio      = false;
    return state;
}

WorkspaceWindowState DebugWorkspaceManager::MakeDefaultParticleStudioWindowState() {
    WorkspaceWindowState state{};
    state.showConsole        = true;
    state.showParticleStudio = true;
    return state;
}

void DebugWorkspaceManager::RepairMainWorkspaceIfHidden(WorkspaceWindowState& state) {
    if (!state.showSceneView && !state.showGameView && !state.showHierarchy && !state.showInspector) {
        state.showSceneView      = true;
        state.showGameView       = true;
        state.showHierarchy      = true;
        state.showInspector      = true;
        state.showConsole        = true;
        state.showPerfMonitor    = true;
        state.showContentBrowser = true;
    }
}

void DebugWorkspaceManager::SyncCurrentWorkspaceType() {
    if (activeWorkspaceIndex_ >= workspaces_.size()) {
        currentWorkspace_ = EditorWorkspace::Layout;
        return;
    }
    const auto& ws = workspaces_[activeWorkspaceIndex_];
    if (ws.isParticleStudio) {
        currentWorkspace_ = EditorWorkspace::ParticleStudio;
    } else if (ws.isCustom) {
        currentWorkspace_ = EditorWorkspace::Custom;
    } else {
        currentWorkspace_ = EditorWorkspace::Layout;
    }
}

const std::string& DebugWorkspaceManager::GetCurrentWorkspaceId() const {
    static const std::string kFallbackId = kDefaultWorkspaceId;
    if (activeWorkspaceIndex_ < workspaces_.size()) {
        return workspaces_[activeWorkspaceIndex_].id;
    }
    return kFallbackId;
}

const WorkspaceWindowState* DebugWorkspaceManager::GetRepairedWindowState(size_t index) {
    if (index >= workspaces_.size()) return nullptr;
    if (index == kMainWorkspaceIndex) {
        RepairMainWorkspaceIfHidden(workspaces_[kMainWorkspaceIndex].windowState);
    }
    return &workspaces_[index].windowState;
}

void DebugWorkspaceManager::UpdateActiveWindowState(const WorkspaceWindowState& state) {
    if (activeWorkspaceIndex_ < workspaces_.size()) {
        workspaces_[activeWorkspaceIndex_].windowState = state;
    }
}

bool DebugWorkspaceManager::SwitchToWorkspace(size_t index, const WorkspaceWindowState& currentState) {
    if (index >= workspaces_.size()) return false;

    if (activeWorkspaceIndex_ < workspaces_.size()) {
        size_t iniSize = 0;
        const char* iniStr = ImGui::SaveIniSettingsToMemory(&iniSize);
        if (iniStr && iniSize > 0) {
            workspaces_[activeWorkspaceIndex_].layoutData = std::string(iniStr, iniSize);
            SaveWorkspaceLayoutIni(workspaces_[activeWorkspaceIndex_]);
        }
        workspaces_[activeWorkspaceIndex_].windowState = currentState;
    }

    activeWorkspaceIndex_ = index;
    SyncCurrentWorkspaceType();

    auto& targetWs = workspaces_[index];
    if (targetWs.layoutData.empty()) {
        LoadWorkspaceLayoutIni(targetWs);
    }
    if (!targetWs.layoutData.empty()) {
        ImGui::LoadIniSettingsFromMemory(targetWs.layoutData.c_str(), targetWs.layoutData.size());
    }
    return true;
}

size_t DebugWorkspaceManager::FindWorkspaceIndex(EditorWorkspace ws) const {
    for (size_t i = 0; i < workspaces_.size(); ++i) {
        if (ws == EditorWorkspace::ParticleStudio && workspaces_[i].isParticleStudio) {
            return i;
        }
        if (ws == EditorWorkspace::Layout && !workspaces_[i].isParticleStudio && !workspaces_[i].isCustom) {
            return i;
        }
    }
    return workspaces_.size();
}

bool DebugWorkspaceManager::AddCustomWorkspace(
    const std::string& name,
    const WorkspaceWindowState& currentState,
    bool isLayoutLocked
) {
    if (name.empty()) return false;
    UpdateActiveWindowState(currentState);

    WorkspaceDefinition customWs;
    customWs.id = std::string(kCustomWorkspaceIdPrefix) + std::to_string(workspaces_.size());
    customWs.name = name;
    customWs.isParticleStudio = false;
    customWs.isCustom = true;
    customWs.windowState = WorkspaceWindowState{};
    customWs.windowState.showConsole = true;

    workspaces_.push_back(customWs);
    SwitchToWorkspace(workspaces_.size() - 1, currentState);
    SaveWorkspacesConfig(workspaces_[activeWorkspaceIndex_].windowState, isLayoutLocked);
    return true;
}

bool DebugWorkspaceManager::RemoveCustomWorkspace(
    size_t index,
    const WorkspaceWindowState& currentState,
    bool isLayoutLocked
) {
    if (index == kMainWorkspaceIndex || index >= workspaces_.size()) {
        return false;
    }
    UpdateActiveWindowState(currentState);

    try {
        const std::filesystem::path iniPath =
            std::filesystem::path(kLayoutsDirectoryPath) / (workspaces_[index].id + kLayoutFileExtension);
        if (std::filesystem::exists(iniPath)) {
            std::filesystem::remove(iniPath);
        }
    } catch (...) {
    }

    workspaces_.erase(workspaces_.begin() + static_cast<std::ptrdiff_t>(index));

    size_t targetIndex = kMainWorkspaceIndex;
    if (activeWorkspaceIndex_ < workspaces_.size() && activeWorkspaceIndex_ != index) {
        targetIndex = (activeWorkspaceIndex_ > index) ? (activeWorkspaceIndex_ - 1) : activeWorkspaceIndex_;
    }

    activeWorkspaceIndex_ = targetIndex;
    SyncCurrentWorkspaceType();
    SaveWorkspacesConfig(workspaces_[activeWorkspaceIndex_].windowState, isLayoutLocked);
    return true;
}

bool DebugWorkspaceManager::ResetWorkspaceLayout(size_t index, bool isLayoutLocked) {
    if (index >= workspaces_.size()) return false;

    auto& ws = workspaces_[index];
    ws.layoutData.clear();
    try {
        const std::filesystem::path iniPath =
            std::filesystem::path(kLayoutsDirectoryPath) / (ws.id + kLayoutFileExtension);
        if (ws.isCustom && std::filesystem::exists(iniPath)) {
            std::filesystem::remove(iniPath);
        }
    } catch (...) {
    }

    if (ws.isParticleStudio) {
        ws.windowState = MakeDefaultParticleStudioWindowState();
    } else if (ws.isCustom) {
        ws.windowState = WorkspaceWindowState{};
        ws.windowState.showConsole = true;
    } else {
        ws.windowState = MakeDefaultMainWindowState();
    }

    SaveWorkspacesConfig(workspaces_[activeWorkspaceIndex_].windowState, isLayoutLocked);
    return true;
}

void DebugWorkspaceManager::SaveWorkspaceLayoutIni(const WorkspaceDefinition& ws) const {
    if (ws.layoutData.empty()) return;
    try {
        const std::filesystem::path dir(kLayoutsDirectoryPath);
        std::filesystem::create_directories(dir);
        const std::string filePath = (dir / (ws.id + kLayoutFileExtension)).string();
        std::ofstream ofs(filePath);
        if (ofs.is_open()) {
            ofs << ws.layoutData;
        }
    } catch (...) {
    }
}

void DebugWorkspaceManager::LoadWorkspaceLayoutIni(WorkspaceDefinition& ws) const {
    try {
        const std::filesystem::path dir(kLayoutsDirectoryPath);
        const std::string filePath = (dir / (ws.id + kLayoutFileExtension)).string();
        if (std::filesystem::exists(filePath)) {
            std::ifstream ifs(filePath);
            if (ifs.is_open()) {
                std::stringstream buffer;
                buffer << ifs.rdbuf();
                ws.layoutData = buffer.str();
            }
        }
    } catch (...) {
    }
}

void DebugWorkspaceManager::SaveWorkspacesConfig(const WorkspaceWindowState& currentState, bool isLayoutLocked) {
    UpdateActiveWindowState(currentState);

    if (activeWorkspaceIndex_ < workspaces_.size()) {
        size_t iniSize = 0;
        const char* iniStr = ImGui::SaveIniSettingsToMemory(&iniSize);
        if (iniStr && iniSize > 0) {
            workspaces_[activeWorkspaceIndex_].layoutData = std::string(iniStr, iniSize);
        }
    }

    for (const auto& ws : workspaces_) {
        SaveWorkspaceLayoutIni(ws);
    }

    const std::filesystem::path configPath(kWorkspacesConfigFilePath);
    if (configPath.has_parent_path()) {
        std::filesystem::create_directories(configPath.parent_path());
    }

    std::ofstream ofs(kWorkspacesConfigFilePath);
    if (!ofs.is_open()) return;

    ofs << "{\n";
    ofs << "  \"activeWorkspaceIndex\": " << activeWorkspaceIndex_ << ",\n";
    ofs << "  \"isLayoutLocked\": " << (isLayoutLocked ? "true" : "false") << ",\n";
    ofs << "  \"workspaces\": [\n";

    for (size_t i = 0; i < workspaces_.size(); ++i) {
        const auto& ws = workspaces_[i];
        const auto& s = ws.windowState;
        ofs << "    {\n";
        ofs << "      \"id\": \"" << ws.id << "\",\n";
        ofs << "      \"name\": \"" << ws.name << "\",\n";
        ofs << "      \"isParticleStudio\": " << (ws.isParticleStudio ? "true" : "false") << ",\n";
        ofs << "      \"isCustom\": " << (ws.isCustom ? "true" : "false") << ",\n";
        ofs << "      \"windowState\": {\n";
        ofs << "        \"showSceneView\": " << (s.showSceneView ? "true" : "false") << ",\n";
        ofs << "        \"showGameView\": " << (s.showGameView ? "true" : "false") << ",\n";
        ofs << "        \"showHierarchy\": " << (s.showHierarchy ? "true" : "false") << ",\n";
        ofs << "        \"showInspector\": " << (s.showInspector ? "true" : "false") << ",\n";
        ofs << "        \"showConsole\": " << (s.showConsole ? "true" : "false") << ",\n";
        ofs << "        \"showParticleStudio\": " << (s.showParticleStudio ? "true" : "false") << ",\n";
        ofs << "        \"showPostProcess\": " << (s.showPostProcess ? "true" : "false") << ",\n";
        ofs << "        \"showEffectList\": " << (s.showEffectList ? "true" : "false") << ",\n";
        ofs << "        \"showPerfMonitor\": " << (s.showPerfMonitor ? "true" : "false") << ",\n";
        ofs << "        \"showContentBrowser\": " << (s.showContentBrowser ? "true" : "false") << ",\n";
        ofs << "        \"showMapStudio\": " << (s.showMapStudio ? "true" : "false") << "\n";
        ofs << "      }\n";
        ofs << "    }" << (i + 1 < workspaces_.size() ? "," : "") << "\n";
    }

    ofs << "  ]\n";
    ofs << "}\n";
}

bool DebugWorkspaceManager::LoadWorkspacesConfig(bool& outIsLayoutLocked) {
    if (!std::filesystem::exists(kWorkspacesConfigFilePath)) {
        return false;
    }

    std::ifstream ifs(kWorkspacesConfigFilePath);
    if (!ifs.is_open()) return false;

    std::stringstream buffer;
    buffer << ifs.rdbuf();
    const std::string jsonStr = buffer.str();
    if (jsonStr.empty()) return false;

    try {
        const int loadedActiveIndex = ExtractJsonInt(jsonStr, "activeWorkspaceIndex", 0);
        outIsLayoutLocked = ExtractJsonBool(jsonStr, "isLayoutLocked", false);

        const size_t arrayStart = jsonStr.find("\"workspaces\":");
        if (arrayStart == std::string::npos) return false;
        const size_t openBracket = jsonStr.find('[', arrayStart);
        if (openBracket == std::string::npos) return false;

        std::vector<WorkspaceDefinition> loadedWorkspaces;
        size_t curPos = openBracket + 1;
        while (curPos < jsonStr.length()) {
            const size_t objStart = jsonStr.find('{', curPos);
            if (objStart == std::string::npos) break;

            int braceCount = 1;
            size_t objEnd = objStart + 1;
            while (objEnd < jsonStr.length() && braceCount > 0) {
                if (jsonStr[objEnd] == '{') {
                    ++braceCount;
                } else if (jsonStr[objEnd] == '}') {
                    --braceCount;
                }
                ++objEnd;
            }
            if (braceCount != 0) break;

            const std::string block = jsonStr.substr(objStart, objEnd - objStart);
            WorkspaceDefinition ws;
            ws.id = ExtractJsonString(block, "id", kDefaultWorkspaceId);
            ws.name = ExtractJsonString(block, "name", kDefaultWorkspaceName);
            ws.isParticleStudio = ExtractJsonBool(block, "isParticleStudio", false);
            ws.isCustom = ExtractJsonBool(block, "isCustom", false);

            const size_t wsStatePos = block.find("\"windowState\":");
            const std::string stateBlock = (wsStatePos != std::string::npos) ? block.substr(wsStatePos) : block;

            ws.windowState.showSceneView      = ExtractJsonBool(stateBlock, "showSceneView", true);
            ws.windowState.showGameView       = ExtractJsonBool(stateBlock, "showGameView", true);
            ws.windowState.showHierarchy      = ExtractJsonBool(stateBlock, "showHierarchy", true);
            ws.windowState.showInspector      = ExtractJsonBool(stateBlock, "showInspector", true);
            ws.windowState.showConsole        = ExtractJsonBool(stateBlock, "showConsole", true);
            ws.windowState.showParticleStudio = ExtractJsonBool(stateBlock, "showParticleStudio", false);
            ws.windowState.showPostProcess    = ExtractJsonBool(stateBlock, "showPostProcess", false);
            ws.windowState.showEffectList     = ExtractJsonBool(stateBlock, "showEffectList", false);
            ws.windowState.showPerfMonitor    = ExtractJsonBool(stateBlock, "showPerfMonitor", true);
            ws.windowState.showContentBrowser = ExtractJsonBool(stateBlock, "showContentBrowser", true);
            ws.windowState.showMapStudio      = ExtractJsonBool(stateBlock, "showMapStudio", false);

            loadedWorkspaces.push_back(ws);
            curPos = objEnd;
        }

        if (loadedWorkspaces.empty()) {
            return false;
        }

        RepairMainWorkspaceIfHidden(loadedWorkspaces[kMainWorkspaceIndex].windowState);
        workspaces_ = std::move(loadedWorkspaces);
        activeWorkspaceIndex_ = (std::min)(
            static_cast<size_t>((std::max)(0, loadedActiveIndex)),
            workspaces_.size() - 1);
        SyncCurrentWorkspaceType();

        for (auto& ws : workspaces_) {
            LoadWorkspaceLayoutIni(ws);
        }

        if (activeWorkspaceIndex_ < workspaces_.size() && !workspaces_[activeWorkspaceIndex_].layoutData.empty()) {
            const auto& curWs = workspaces_[activeWorkspaceIndex_];
            ImGui::LoadIniSettingsFromMemory(curWs.layoutData.c_str(), curWs.layoutData.size());
        }
        return true;
    } catch (...) {
        return false;
    }
}
#endif
