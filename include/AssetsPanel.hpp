#pragma once

#include <vector>
#include <string>
#include <memory>
#include <map>
#include <filesystem>
#include "imgui.h"

// Forward declarations
struct Track;
struct Step;
class Sequencer;
class WaveEditor;
class Project;

// Asset view modes
enum class AssetViewMode {
    LIST,
    GRID,
    DETAIL_LIST
};

// Asset file structure
struct AssetFile {
    std::string name;
    std::string full_path;
    std::string relative_path;
    std::filesystem::file_time_type last_modified;
    uintmax_t file_size;
    bool is_directory;
    bool is_audio_file;

    // Audio metadata (cached when loaded)
    float duration = 0.0f;
    int sample_rate = 0;
    int channels = 0;
    std::vector<float> waveform_preview; // Small preview for visualization

    AssetFile() : file_size(0), is_directory(false), is_audio_file(false) {}
};

// Directory tree node
struct DirectoryNode {
    std::string name;
    std::string full_path;
    std::vector<std::shared_ptr<DirectoryNode>> subdirectories;
    std::vector<std::shared_ptr<AssetFile>> files;
    bool expanded = false;
    bool is_root = false;

    DirectoryNode(const std::string& n, const std::string& path)
        : name(n), full_path(path), expanded(false), is_root(false) {}
};

class AssetsPanel {
public:
    AssetsPanel();
    ~AssetsPanel();

    void Init();
    void Render();
    void Update();
    void Shutdown();

    // Directory management
    void SetRootDirectory(const std::string& path);
    void RefreshDirectory();
    void ScanDirectory(const std::string& path);
    void AddWatchDirectory(const std::string& path);

    // File operations
    void ImportFile(const std::string& source_path, const std::string& dest_path = "");
    void DeleteFile(const std::string& file_path);
    void RenameFile(const std::string& old_path, const std::string& new_name);
    void CreateFolder(const std::string& parent_path, const std::string& folder_name);

    // Audio file operations
    void PlayAudioFile(const std::string& file_path);
    void LoadIntoWaveEditor(const std::string& file_path);
    void AssignToStep(const std::string& file_path, int track_index, int step_index);

    // Selection and navigation
    std::string GetSelectedFile() const { return selected_file_path_; }
    std::vector<std::string> GetSelectedFiles() const { return selected_files_; }
    void SelectFile(const std::string& file_path);
    void NavigateToDirectory(const std::string& dir_path);

    // View modes
    void SetViewMode(AssetViewMode mode) { current_view_mode_ = mode; }
    AssetViewMode GetViewMode() const { return current_view_mode_; }

    // Integration
    void SetSequencerReference(Sequencer* sequencer) { sequencer_ref_ = sequencer; }
    void SetWaveEditorReference(WaveEditor* wave_editor) { wave_editor_ref_ = wave_editor; }
    void SetProjectReference(Project* project) { project_ = project; }

    // File filtering
    void SetFileFilter(const std::string& filter) { file_filter_ = filter; }
    void SetShowOnlyAudioFiles(bool audio_only) { show_only_audio_files_ = audio_only; }

    // UI state
    bool IsVisible() const { return show_panel_; }
    void SetVisible(bool visible) { show_panel_ = visible; }

private:
    // Core components
    Sequencer* sequencer_ref_;
    WaveEditor* wave_editor_ref_;
    Project* project_ = nullptr;

    // Directory structure
    std::shared_ptr<DirectoryNode> root_directory_;
    std::string root_path_;
    std::string current_directory_;

    // File cache
    std::map<std::string, std::shared_ptr<AssetFile>> file_cache_;

    // UI state
    bool show_panel_ = true;
    bool show_directory_tree_ = true;
    bool show_toolbar_ = true;
    bool show_status_bar_ = true;
    float tree_panel_width_ = 250.0f;

    // View settings
    AssetViewMode current_view_mode_ = AssetViewMode::LIST;
    float grid_item_size_ = 80.0f;
    bool show_file_extensions_ = true;
    bool show_hidden_files_ = false;

    // Selection
    std::string selected_file_path_;
    std::vector<std::string> selected_files_;
    bool multi_select_enabled_ = true;

    // Filtering and search
    char search_filter_[256] = "";
    std::string file_filter_;
    bool show_only_audio_files_ = false;

    // Sorting
    enum class SortMode { NAME, SIZE, DATE, TYPE };
    SortMode sort_mode_ = SortMode::NAME;
    bool sort_ascending_ = true;

    // Drag and drop
    bool is_dragging_ = false;
    std::string dragged_file_;

    // Context menu
    bool show_context_menu_ = false;
    std::string context_menu_target_;

    // File operations
    bool show_rename_dialog_ = false;
    bool show_create_folder_dialog_ = false;
    bool show_import_dialog_ = false;
    char rename_buffer_[256] = "";
    char folder_name_buffer_[256] = "";
    char import_path_buffer_[512] = "";

    // Audio preview
    std::string current_preview_file_;
    bool is_previewing_ = false;

    // UI drawing methods
    void DrawToolbar();
    void DrawDirectoryTree();
    void DrawMainContentArea();
    void DrawStatusBar();
    void DrawContextMenu();
    void DrawDialogs();

    // Content view methods
    void DrawListView();
    void DrawGridView();
    void DrawDetailListView();

    // Directory tree methods
    void DrawDirectoryNode(const std::shared_ptr<DirectoryNode>& node);
    void ExpandDirectoryNode(const std::shared_ptr<DirectoryNode>& node);
    void CollapseDirectoryNode(const std::shared_ptr<DirectoryNode>& node);

    // File operations
    bool IsAudioFile(const std::string& file_path) const;
    bool IsImageFile(const std::string& file_path) const;
    std::string GetFileExtension(const std::string& file_path) const;
    std::string GetFileIcon(const std::shared_ptr<AssetFile>& file) const;

    // File scanning
    void ScanDirectoryRecursive(const std::shared_ptr<DirectoryNode>& node);
    std::shared_ptr<AssetFile> CreateAssetFile(const std::filesystem::path& path);
    void LoadAudioMetadata(std::shared_ptr<AssetFile>& file);

    // Sorting and filtering
    void SortFiles(std::vector<std::shared_ptr<AssetFile>>& files);
    bool PassesFilter(const std::shared_ptr<AssetFile>& file) const;

    // Selection handling
    void HandleFileSelection(const std::shared_ptr<AssetFile>& file, bool ctrl_held, bool shift_held);
    void ClearSelection();
    bool IsFileSelected(const std::string& file_path) const;

    // Drag and drop
    void HandleFileDragSource(const std::shared_ptr<AssetFile>& file);
    void HandleStepDropTarget(int track_index, int step_index);
    void HandleDirectoryDropTarget(const std::string& target_dir);

    // Context menu actions
    void ShowFileContextMenu(const std::shared_ptr<AssetFile>& file);
    void ShowDirectoryContextMenu(const std::string& dir_path);
    void ExecuteContextMenuAction(const std::string& action);

    // File utility methods
    std::string FormatFileSize(uintmax_t bytes) const;
    std::string FormatFileTime(const std::filesystem::file_time_type& time) const;
    std::string GetRelativePath(const std::string& full_path) const;

    // Navigation
    void NavigateUp();
    void NavigateToParent();
    void RefreshCurrentDirectory();

    // Directory tree helper methods
    std::shared_ptr<DirectoryNode> FindDirectoryNode(const std::string& path);
    std::shared_ptr<DirectoryNode> FindDirectoryNodeRecursive(const std::shared_ptr<DirectoryNode>& node, const std::string& path);

    // Thumbnail generation (for future use)
    void GenerateThumbnail(std::shared_ptr<AssetFile>& file);

    // File watching (for auto-refresh)
    void StartFileWatcher();
    void StopFileWatcher();
    void OnFileSystemChange(const std::string& path);
};
