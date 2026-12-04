#include "EditorDocumentDialog.h"
#include "EditorTheme.h"
#include <imgui.h>
#include <algorithm>
#include <cmath>

namespace MIKU
{
    bool BeginDocumentDialog(const char* id, const char* heading, const char* message)
    {
        if (!ImGui::IsPopupOpen(id)) { ImGui::OpenPopup(id); }
        const float font = ImGui::GetFontSize();
        const ImGuiViewport& viewport = *ImGui::GetMainViewport();
        const float width = std::clamp(viewport.WorkSize.x - font * 2.f, font * 5.f, font * 32.f);
        ImGui::SetNextWindowViewport(viewport.ID);
        ImGui::SetNextWindowPos(viewport.GetWorkCenter(), ImGuiCond_Appearing, {.5f, .5f});
        ImGui::SetNextWindowSize({width, 0});
        ImGui::SetNextWindowSizeConstraints({width, 0}, {width, (std::max)(font * 4.f, viewport.WorkSize.y - font * 2.f)},
            [](ImGuiSizeCallbackData* size) { size->DesiredSize.y = std::ceil(size->DesiredSize.y); });
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {std::round(font * 1.25f), std::round(font * 1.05f)});
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, font * .35f);
        const bool open = ImGui::BeginPopupModal(id, nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoSavedSettings |
                                                  ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoDocking);
        ImGui::PopStyleVar(2);
        if (!open) { return false; }
        ImGui::PushFont(GetEditorHeadingFont(), ImGui::GetStyle().FontSizeBase * 1.42f);
        ImGui::TextWrapped("%s", heading);
        ImGui::PopFont();
        ImGui::TextWrapped("%s", message);
        ImGui::Spacing();
        return true;
    }

    DocumentDialogAction DrawDocumentDialogActions(DocumentDialogButton primary, DocumentDialogButton secondary,
                                                   DocumentDialogButton cancel)
    {
        ImGui::Spacing();
        const float font = ImGui::GetFontSize();
        const float gap = ImGui::GetStyle().ItemSpacing.x;
        const float available = ImGui::GetContentRegionAvail().x;
        const float height = ImGui::GetFrameHeight() + font * .25f;
        const float secondaryWidth = std::min(available, ImGui::CalcTextSize(secondary.label, nullptr, true).x + font);
        const float cancelWidth = std::min(available, ImGui::CalcTextSize(cancel.label, nullptr, true).x + font * 1.6f);
        const float primaryWidth = std::min(available, ImGui::CalcTextSize(primary.label, nullptr, true).x + font * 1.8f);
        const float startX = ImGui::GetCursorPosX();
        ImGui::PushStyleColor(ImGuiCol_Button, {0.f, 0.f, 0.f, 0.f});
        const bool discarded = ImGui::Button(secondary.label, {secondaryWidth, height});
        ImGui::PopStyleColor();
        ImGui::SetItemTooltip("%s", secondary.hint);
        if (available >= secondaryWidth + cancelWidth + primaryWidth + 2.f * gap)
        { ImGui::SameLine(startX + available - cancelWidth - gap - primaryWidth); }
        const bool canceled = ImGui::Button(cancel.label, {cancelWidth, height});
        ImGui::SetItemTooltip("%s", cancel.hint);
        if (available >= cancelWidth + gap + primaryWidth) { ImGui::SameLine(0, gap); }
        ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_Header));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImGui::GetStyleColorVec4(ImGuiCol_HeaderHovered));
        ImGui::PushFont(GetEditorHeadingFont(), 0.f);
        const bool confirmed = ImGui::Button(primary.label, {primaryWidth, height});
        ImGui::PopFont();
        ImGui::PopStyleColor(2);
        ImGui::SetItemDefaultFocus();
        ImGui::SetItemTooltip("%s", primary.hint);
        if (canceled || ImGui::IsKeyPressed(ImGuiKey_Escape, false)) { return DocumentDialogAction::Cancel; }
        if (confirmed) { return DocumentDialogAction::Confirm; }
        return discarded ? DocumentDialogAction::Discard : DocumentDialogAction::None;
    }
}
