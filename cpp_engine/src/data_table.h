#pragma once
#include <vector>
#include <string>
#include <utility>
#include <cstddef>
#include "scout_core.h"
#include "point_store.h"

struct AppState; // forward

class PointDataTable {
public:
    PointDataTable();
    // Render the datatable UI and manage in-memory edits
    void render(AppState& state);

    // Initialize defaults
    void init();

private:
    std::vector<std::string> filters;
    std::string sort_column;
    int sort_order{0};

    // Paging and change tracking
    int page_size{100};
    int page_index{0};
    std::vector<std::pair<std::string,int>> change_list;

    // Internal caches for efficient rebuilds
    std::vector<size_t> index_map;
    std::vector<std::string> prev_filters;
    std::string prev_sort_col;
    std::vector<size_t> datatable_index_map;
    int prev_sort_order{-1};
    size_t prev_points_size{0};

    // UI state
    bool data_dirty{false};
    bool prev_data_dirty {true};
    std::string save_message;

    // Cached lists for combo box options
    std::vector<const char*> poi_types;
    std::vector<const char*> poi_subtypes;
    std::vector<const char*> materials;
    std::vector<const char*> servers;
    std::vector<const char*> planets;
    // No per-cell label cache when using ImGui PushID per-row
};

class PatchDateTable {
public:
    PatchDateTable();
    void render(AppState& state);
    void init();
    bool has_update();
private:
    std::vector<PatchRecord> patches;
    std::vector<std::string> date_inputs;
    bool loaded{false};
    bool data_dirty{false};
    bool data_saved{ false };
    std::string save_message;
};
