#include "AssetsPanel.hpp"
#include "WaveEditor.hpp"
#include "imgui.h"
#include <iostream>
#include <algorithm>
#include <ctime>
#include <iomanip>
#include <sstream>

namespace fs = std::filesystem;

AssetsPanel::AssetsPanel()
    : wave_editor_ref_(nullptr)
    , root_path_("sounds")
    , current_directory_("sounds")
    , tree_panel_width_(250.0f)
    , current_view_mode_(AssetViewMode::LIST)
    , grid_item_size_(80.0f)
{
    memset(search_filter_, 0, sizeof(search_filter_));
}

AssetsPanel::~AssetsPanel() {
}

void AssetsPanel::Init() {
    if (!fs::exists(root_path_)) {
        try {
            fs::create_directories(root_path_);
        } catch (const std::exception& e) {
            std::cerr << "Could not create directory: " << e.what() << std::endl;
        }
    }
    RefreshDirectory();
}

void AssetsPanel::Update() {
}

void AssetsPanel::Render() {
    if (!show_panel_) return;

    // Use a child window to contain the panel within the WaveEditor tab
    ImGui::BeginChild("AssetsBrowserContainer", ImVec2(0, 0), true);

    DrawToolbar();

    float available_height = ImGui::GetContentRegionAvail().y - (show_status_bar_ ? 25.0f : 0.0f);

    if (ImGui::BeginTable("AssetsSplitTable", 2, ImGuiTableFlags_Resizable | ImGuiTableFlags_BordersInnerV)) {
        ImGui::TableSetupColumn("TreeColumn", ImGuiTableColumnFlags_WidthFixed, tree_panel_width_);
        ImGui::TableSetupColumn("ContentColumn", ImGuiTableColumnFlags_WidthStretch);

        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);

        if (ImGui::BeginChild("DirectoryTreeChild", ImVec2(0, available_height))) {
            DrawDirectoryTree();
        }
        ImGui::EndChild();

        ImGui::TableSetColumnIndex(1);
        if (ImGui::BeginChild("MainContentChild", ImVec2(0, available_height))) {
            DrawMainContentArea();
        }
        ImGui::EndChild();

        ImGui::EndTable();
    }

    if (show_status_bar_) {
        DrawStatusBar();
    }

    ImGui::EndChild();
}

void AssetsPanel::Shutdown() {
}

void AssetsPanel::SetRootDirectory(const std::string& path) {
    root_path_ = path;
    current_directory_ = path;
    RefreshDirectory();
}

void AssetsPanel::RefreshDirectory() {
    file_cache_.clear();
    root_directory_ = std::make_shared<DirectoryNode>(fs::path(root_path_).filename().string(), root_path_);
    root_directory_->is_root = true;
    ScanDirectoryRecursive(root_directory_);
}

void AssetsPanel::DrawToolbar() {
    if (ImGui::Button("Refresh")) RefreshDirectory();
    ImGui::SameLine();

    if (ImGui::Button("Up")) NavigateUp();
    ImGui::SameLine();

    ImGui::Text("Location: %s", current_directory_.c_str());

    ImGui::SameLine(ImGui::GetContentRegionAvail().x - 320);
    ImGui::SetNextItemWidth(150);
    ImGui::InputText("Search", search_filter_, sizeof(search_filter_));

    ImGui::SameLine();
    if (ImGui::Button("List")) current_view_mode_ = AssetViewMode::LIST;
    ImGui::SameLine();
    if (ImGui::Button("Grid")) current_view_mode_ = AssetViewMode::GRID;
}

void AssetsPanel::DrawDirectoryTree() {
    if (root_directory_) {
        DrawDirectoryNode(root_directory_);
    }
}

void AssetsPanel::DrawDirectoryNode(const std::shared_ptr<DirectoryNode>& node) {
    ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_OpenOnDoubleClick | ImGuiTreeNodeFlags_SpanAvailWidth;
    if (node->subdirectories.empty()) flags |= ImGuiTreeNodeFlags_Leaf;
    if (current_directory_ == node->full_path) flags |= ImGuiTreeNodeFlags_Selected;
    if (node->is_root) flags |= ImGuiTreeNodeFlags_DefaultOpen;

    bool node_open = ImGui::TreeNodeEx(node->name.c_str(), flags);

    if (ImGui::IsItemClicked()) {
        current_directory_ = node->full_path;
        selected_file_path_ = "";
    }

    if (node_open) {
        for (auto& sub : node->subdirectories) {
            DrawDirectoryNode(sub);
        }
        ImGui::TreePop();
    }
}

void AssetsPanel::DrawMainContentArea() {
    switch (current_view_mode_) {
        case AssetViewMode::GRID: DrawGridView(); break;
        case AssetViewMode::DETAIL_LIST: DrawDetailListView(); break;
        case AssetViewMode::LIST:
        default: DrawListView(); break;
    }
}

void AssetsPanel::DrawListView() {
    auto node = FindDirectoryNode(current_directory_);
    if (!node) return;

    if (ImGui::BeginTable("FilesListTable", 1, ImGuiTableFlags_NoSavedSettings)) {
        for (auto& file : node->files) {
            if (!PassesFilter(file)) continue;

            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);

            bool is_selected = (selected_file_path_ == file->full_path);
            std::string label = (file->is_audio_file ? "[WAV] " : "[FILE] ") + file->name;

            if (ImGui::Selectable(label.c_str(), is_selected, ImGuiSelectableFlags_AllowDoubleClick)) {
                selected_file_path_ = file->full_path;
                if (ImGui::IsMouseDoubleClicked(0)) {
                    LoadIntoWaveEditor(file->full_path);
                }
            }

            if (ImGui::BeginPopupContextItem()) {
                if (ImGui::MenuItem("Load into Editor")) {
                    LoadIntoWaveEditor(file->full_path);
                }
                ImGui::EndPopup();
            }

            if (ImGui::BeginDragDropSource()) {
                const char* payload_type = file->is_audio_file ? "ASSET_WAV" : "ASSET_PROJ";
                ImGui::SetDragDropPayload(payload_type, file->full_path.c_str(), file->full_path.size() + 1);
                ImGui::Text("Loading %s", file->name.c_str());
                ImGui::EndDragDropSource();
            }
        }
        ImGui::EndTable();
    }
}

void AssetsPanel::DrawGridView() {
    auto node = FindDirectoryNode(current_directory_);
    if (!node) return;

    float window_visible_x2 = ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x;
    ImGuiStyle& style = ImGui::GetStyle();

    for (int i = 0; i < (int)node->files.size(); i++) {
        auto& file = node->files[i];
        if (!PassesFilter(file)) continue;

        ImGui::PushID(i);
        ImGui::BeginGroup();

        bool is_selected = (selected_file_path_ == file->full_path);

        // Simple square tile
        ImVec2 size(grid_item_size_, grid_item_size_);
        if (ImGui::Selectable("##tile", is_selected, 0, size)) {
            selected_file_path_ = file->full_path;
            if (ImGui::IsMouseDoubleClicked(0)) {
                LoadIntoWaveEditor(file->full_path);
            }
        }

        if (ImGui::BeginPopupContextItem()) {
            if (ImGui::MenuItem("Load into Editor")) {
                LoadIntoWaveEditor(file->full_path);
            }
            ImGui::EndPopup();
        }

        if (ImGui::BeginDragDropSource()) {
            const char* payload_type = file->is_audio_file ? "ASSET_WAV" : "ASSET_PROJ";
            ImGui::SetDragDropPayload(payload_type, file->full_path.c_str(), file->full_path.size() + 1);
            ImGui::Text("Loading %s", file->name.c_str());
            ImGui::EndDragDropSource();
        }

        // Draw icon overlay
        ImVec2 p_min = ImGui::GetItemRectMin();
        ImVec2 p_max = ImGui::GetItemRectMax();
        ImDrawList* draw_list = ImGui::GetWindowDrawList();
        draw_list->AddRectFilled(p_min, p_max, is_selected ? IM_COL32(100, 150, 255, 100) : IM_COL32(50, 50, 55, 200));

        const char* icon = file->is_audio_file ? "WAV" : "BIN";
        ImVec2 txt_sz = ImGui::CalcTextSize(icon);
        draw_list->AddText(ImVec2(p_min.x + (size.x - txt_sz.x) / 2, p_min.y + (size.y - txt_sz.y) / 2), IM_COL32(200, 200, 205, 255), icon);

        ImGui::SetNextItemWidth(grid_item_size_);
        ImGui::TextWrapped("%s", file->name.c_str());

        ImGui::EndGroup();

        float last_button_x2 = ImGui::GetItemRectMax().x;
        float next_button_x2 = last_button_x2 + style.ItemSpacing.x + grid_item_size_;
        if (i + 1 < (int)node->files.size() && next_button_x2 < window_visible_x2)
            ImGui::SameLine();

        ImGui::PopID();
    }
}

void AssetsPanel::DrawDetailListView() {
    DrawListView(); // Fallback for now
}

void AssetsPanel::DrawStatusBar() {
    ImGui::Separator();
    auto node = FindDirectoryNode(current_directory_);
    int count = node ? (int)node->files.size() : 0;
    ImGui::Text("Items: %d | Root: %s", count, root_path_.c_str());
}

void AssetsPanel::NavigateUp() {
    fs::path p(current_directory_);
    if (p.has_parent_path() && p != root_path_) {
        current_directory_ = p.parent_path().string();
        selected_file_path_ = "";
    }
}

void AssetsPanel::LoadIntoWaveEditor(const std::string& file_path) {
    if (wave_editor_ref_) {
        std::string ext = fs::path(file_path).extension().string();
        std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

        if (ext == ".upnproj") {
            wave_editor_ref_->LoadProject(file_path);
        } else {
            wave_editor_ref_->LoadFromWAV(file_path);
        }
    }
}

void AssetsPanel::ScanDirectoryRecursive(const std::shared_ptr<DirectoryNode>& node) {
    try {
        if (!fs::exists(node->full_path)) return;

        for (const auto& entry : fs::directory_iterator(node->full_path)) {
            if (entry.is_directory()) {
                auto sub = std::make_shared<DirectoryNode>(entry.path().filename().string(), entry.path().string());
                node->subdirectories.push_back(sub);
                ScanDirectoryRecursive(sub);
            } else if (entry.is_regular_file()) {
                auto file = CreateAssetFile(entry.path());
                node->files.push_back(file);
                file_cache_[file->full_path] = file;
            }
        }
    } catch (...) {}
}

std::shared_ptr<AssetFile> AssetsPanel::CreateAssetFile(const fs::path& path) {
    auto file = std::make_shared<AssetFile>();
    file->name = path.filename().string();
    file->full_path = path.string();
    try {
        file->file_size = fs::file_size(path);
    } catch (...) { file->file_size = 0; }
    file->is_directory = false;
    file->is_audio_file = IsAudioFile(file->full_path);
    return file;
}

bool AssetsPanel::IsAudioFile(const std::string& file_path) const {
    std::string ext = fs::path(file_path).extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    return (ext == ".wav" || ext == ".aif" || ext == ".aiff" || ext == ".mp3" || ext == ".upnproj");
}

bool AssetsPanel::PassesFilter(const std::shared_ptr<AssetFile>& file) const {
    if (strlen(search_filter_) == 0) return true;
    std::string name = file->name;
    std::string search = search_filter_;
    std::transform(name.begin(), name.end(), name.begin(), ::tolower);
    std::transform(search.begin(), search.end(), search.begin(), ::tolower);
    return name.find(search) != std::string::npos;
}

std::shared_ptr<DirectoryNode> AssetsPanel::FindDirectoryNode(const std::string& path) {
    return FindDirectoryNodeRecursive(root_directory_, path);
}

std::shared_ptr<DirectoryNode> AssetsPanel::FindDirectoryNodeRecursive(const std::shared_ptr<DirectoryNode>& node, const std::string& path) {
    if (!node) return nullptr;
    if (node->full_path == path) return node;
    for (auto& sub : node->subdirectories) {
        auto found = FindDirectoryNodeRecursive(sub, path);
        if (found) return found;
    }
    return nullptr;
}

std::string AssetsPanel::FormatFileSize(uintmax_t bytes) const {
    const char* units[] = {"B", "KB", "MB", "GB"};
    int i = 0;
    double size = (double)bytes;
    while (size > 1024 && i < 3) {
        size /= 1024;
        i++;
    }
    std::stringstream ss;
    ss << std::fixed << std::setprecision(1) << size << " " << units[i];
    return ss.str();
}

// Stubs for requested methods in header but not used yet
void AssetsPanel::NavigateToDirectory(const std::string& dir_path) { current_directory_ = dir_path; }
void AssetsPanel::SelectFile(const std::string& file_path) { selected_file_path_ = file_path; }
void AssetsPanel::ClearSelection() { selected_file_path_ = ""; }
bool AssetsPanel::IsFileSelected(const std::string& file_path) const { return selected_file_path_ == file_path; }
void AssetsPanel::DrawContextMenu() {}
void AssetsPanel::DrawDialogs() {}
