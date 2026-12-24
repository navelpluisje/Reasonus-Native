#pragma once

#include <vector>
#include "../csurf_ui_assets.hpp"
#include "../csurf_ui_page_content.hpp"
#include "../../shared/csurf_reasonus_settings.hpp"

class CSurf_UI_FP8_FunctionKeysPage : public CSurf_UI_PageContent {
    std::vector<std::string> functions;
    std::vector<std::string> footswitch;
    std::vector<std::string> transport;
    int selected_tab = 0;

public:
    static inline bool querying_actions;
    static inline int selected_function;
    static inline int selected_action;
    static inline FunctionTypes selected_type;

    CSurf_UI_FP8_FunctionKeysPage(ImGui_Context *m_ctx, CSurf_UI_Assets *assets);

    ~CSurf_UI_FP8_FunctionKeysPage() override = default;

    void Reset() override;

    void Save() override;

    void Render() override;

    static void ActionListTimer();

    static void PromptForFunctionAction(int index, FunctionTypes type);

    static void HandleResetButtonClick(int index, FunctionTypes type);

    static void RenderFunction(
        ImGui_Context *m_ctx,
        int index,
        CSurf_UI_FP8_FunctionKeysPage &page,
        CSurf_UI_Assets *assets,
        FunctionTypes type = FUNCTION_DEFAULT
    );

    void RenderFunctionTab(
        std::string tab_label,
        FunctionTypes type,
        int tab_index,
        int start_index,
        int count,
        CSurf_UI_Assets *assets
    );

    void RenderFP8FunctionGroup();
};
