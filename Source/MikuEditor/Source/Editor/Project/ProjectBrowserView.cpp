#include "ProjectBrowser.h"
#include "Framework/Platform/SceneFileDialog.h"
#include "Editor/Content/CpuThumbnail.h"
#include "ProjectCreation.h"
#include "Framework/UI/EditorIcons.h"
#include "Framework/UI/EditorImages.h"
#include "Framework/UI/EditorTheme.h"
#include "Engine/AssetManagement/AssetFileExtensions.h"
#include <imgui.h>
#include <imgui/misc/cpp/imgui_stdlib.h>
#include <algorithm>

namespace MIKU
{
    namespace fs = std::filesystem;
    using EditorIcons::Icon;

    namespace
    {
        constexpr ImU32 Accent = IM_COL32(111, 185, 247, 255);
        constexpr ImU32 Muted = IM_COL32(162, 172, 184, 255);
        constexpr ImU32 Card = IM_COL32(44, 48, 55, 255);
        constexpr ImU32 Rule = IM_COL32(64, 69, 76, 255);

        void Heading(const char* text, float size)
        {
            ImGui::PushFont(GetEditorHeadingFont(), size);
            ImGui::TextUnformatted(text);
            ImGui::PopFont();
        }

        bool TextField(const char* id, std::string& value, ImGuiInputTextFlags flags = 0)
        {
            const bool changed = ImGui::InputText(id, &value, flags);
            if (ImGui::IsItemHovered() || ImGui::IsItemActive())
            {
                ImGui::GetWindowDrawList()->AddRect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax(),
                    ImGui::IsItemActive() ? Accent : Muted, ImGui::GetStyle().FrameRounding);
            }
            return changed;
        }

        void DrawFilePath(const fs::path& path)
        {
            const float width = ImGui::GetContentRegionAvail().x;
            std::string line;
            for (const fs::path& part : path)
            {
                if (part == path.root_directory()) { continue; }
                const std::string name = part.u8string();
                if (!line.empty() && ImGui::CalcTextSize((line + name).c_str()).x > width)
                { ImGui::TextUnformatted(line.c_str()); line.clear(); }
                line += name;
                if (part != path.filename()) { line += fs::path::preferred_separator; }
            }
            ImGui::TextWrapped("%s",line.c_str());
        }

        void GridPreview(ImDrawList& draw, ImVec2 a, ImVec2 b, Icon icon)
        {
            draw.AddRectFilledMultiColor(a, b, IM_COL32(42, 64, 82, 255), IM_COL32(36, 56, 73, 255),
                                         IM_COL32(29, 39, 51, 255), IM_COL32(36, 48, 62, 255));
            const float height = b.y - a.y, width = b.x - a.x;
            const ImVec2 focus{a.x + .48f * width, a.y + .2f * height};
            draw.PushClipRect(a, b, true);
            for (int i = -5; i <= 5; ++i)
            {
                const float offset = width * .24f * i;
                draw.AddLine({focus.x + offset * .1f, a.y + height * .55f}, {focus.x + offset, b.y}, IM_COL32(135, 169, 197, 36));
            }
            for (const float t : {.56f,.62f,.72f,.86f}) { draw.AddLine({a.x,a.y+height*t}, {b.x,a.y+height*t}, IM_COL32(135,169,197,36)); }
            EditorIcons::Draw(draw, icon, {a.x + width*.5f, a.y + height*.46f}, height*.36f, IM_COL32(178, 209, 231, 255));
            draw.PopClipRect();
        }

        bool DrawCard(const char* id, const std::string& title, const char* subtitle, ImVec2 size, bool selected,
                      Icon icon, ImTextureRef thumbnail = {}, float aspect = 1.f)
        {
            const float f = ImGui::GetFontSize();
            const ImVec2 start = ImGui::GetCursorScreenPos(), end{start.x + size.x, start.y + size.y};
            const ImVec2 previewEnd{end.x - 1, end.y - 3.5f * f};
            const bool clicked = ImGui::InvisibleButton(id, size, ImGuiButtonFlags_EnableNav);
            const bool hovered = ImGui::IsItemHovered();
            ImDrawList& draw = *ImGui::GetWindowDrawList();
            draw.AddRectFilled(start,end,hovered ? IM_COL32(55, 61, 70, 255) : Card,4.f);
            const ImVec2 a{start.x+1,start.y+1};
            if (thumbnail.GetTexID() != ImTextureID_Invalid)
            {
                const float destAspect = (previewEnd.x-a.x)/(previewEnd.y-a.y);
                const float u = std::min(1.f,destAspect/aspect), v = std::min(1.f,aspect/destAspect);
                draw.AddImage(thumbnail, a, previewEnd, {(.5f-.5f*u),(.5f-.5f*v)}, {(.5f+.5f*u),(.5f+.5f*v)});
            }
            else { GridPreview(draw, a, previewEnd, icon); }
            draw.PushClipRect({start.x+f*.7f,previewEnd.y},{end.x-f*.65f,end.y},true);
            draw.AddText({start.x+f*.75f,previewEnd.y+.44f*f},ImGui::GetColorU32(ImGuiCol_Text),title.c_str());
            draw.AddText({start.x+f*.75f,previewEnd.y+1.75f*f},Muted,subtitle);
            draw.PopClipRect();
            draw.AddRect(start,end,selected || ImGui::IsItemFocused() ? Accent : Rule,4.f,0,selected ? 2.f : 1.f);
            return clicked;
        }
    }

    ProjectBrowser::ProjectBrowser(EditorImages& images, const std::vector<fs::path>& candidates, const fs::path& initialDirectory,
                                   const fs::path& templates, ProjectBrowserPage first)
        : images(images), starterShaders(templates), name("NewProject"), location(initialDirectory.u8string()),
          page(first), focusName(first == ProjectBrowserPage::New)
    {
        for (const fs::path& candidate : candidates)
        {
            const fs::path file = AssetFileExtensions::PreferredForDisplay(candidate);
            if (std::any_of(projects.begin(), projects.end(), [&](const Entry& entry) { return entry.project.descriptorPath == file; })) { continue; }
            std::error_code ec;
            if (!fs::is_regular_file(file,ec)) { continue; }
            std::optional<ProjectDescriptor> descriptor = ProjectDescriptor::Load(file);
            if (!descriptor) { continue; }
            Entry entry{std::move(*descriptor)};
            const fs::path cover = entry.project.rootDirectory / "Preview.png";
            if (fs::is_regular_file(cover, ec))
            {
                const CpuThumbnail image = CpuThumbnail::Load(cover, 480);
                if (!image.rgba.empty() && image.height > 0)
                {
                    entry.thumbnail = images.CreateImage(image.rgba.data(), image.width, image.height);
                    entry.aspect = static_cast<float>(image.width)/image.height;
                }
            }
            projects.push_back(std::move(entry));
        }
        if (!projects.empty()) { selected = 0; }
        Validate();
    }

    ProjectBrowser::~ProjectBrowser()
    {
        for (const Entry& entry : projects)
        {
            if (entry.thumbnail.GetTexID() != ImTextureID_Invalid) { images.ReleaseImage(entry.thumbnail); }
        }
    }

    void ProjectBrowser::Validate()
    {
        GetNewProjectPath(fs::u8path(location), fs::u8path(name), preview, validation);
        error.clear();
    }

    void ProjectBrowser::DrawNavigation()
    {
        const float f = ImGui::GetFontSize();
        ImGui::SetCursorPos({f,f*1.45f});
        const ImVec2 p = ImGui::GetCursorScreenPos();
        EditorIcons::Draw(*ImGui::GetWindowDrawList(), Icon::Layers, {p.x + f*.75f, p.y + f*.7f}, f*1.55f, Accent);
        ImGui::SetCursorPosX(3.1f*f);
        Heading("MikuEditor", 0.f);
        ImGui::Dummy({0,f*1.8f});
        for (const ProjectBrowserPage item : {ProjectBrowserPage::Recent, ProjectBrowserPage::New})
        {
            const bool recent = item == ProjectBrowserPage::Recent;
            ImGui::SetCursorPosX(f*.55f);
            const ImVec2 a = ImGui::GetCursorScreenPos();
            const ImVec2 size{ImGui::GetContentRegionAvail().x - f*.45f, f*2.85f};
            const char* label = recent ? "Recent Projects" : "New Project";
            if (ImGui::InvisibleButton(label,size,ImGuiButtonFlags_EnableNav))
            { page = item; error.clear(); focusName = !recent; }
            ImDrawList& draw = *ImGui::GetWindowDrawList();
            const ImVec2 b{a.x+size.x,a.y+size.y};
            if (page == item || ImGui::IsItemHovered())
            { draw.AddRectFilled(a,b,page == item ? IM_COL32(41, 65, 87, 255) : Card,4.f); }
            if (page == item) { draw.AddRectFilled({a.x,a.y+f*.55f},{a.x+3,b.y-f*.55f},Accent,1.5f); }
            if (ImGui::IsItemFocused()) { draw.AddRect(a,b,Accent,4.f); }
            EditorIcons::Draw(draw,recent ? Icon::Folder : Icon::Add,{a.x+f*1.2f,a.y+size.y*.5f},f*1.1f,page == item ? Accent : Muted);
            draw.AddText({a.x+f*2.35f,a.y+(size.y-f)*.5f},ImGui::GetColorU32(ImGuiCol_Text),label);
        }
    }

    void ProjectBrowser::DrawProjects()
    {
        if (projects.empty()) { ImGui::TextDisabled("No recent projects"); return; }
        const float f=ImGui::GetFontSize(), available=ImGui::GetContentRegionAvail().x;
        const int columns=std::max(1,static_cast<int>((available+f)/(f*13.4f+f)));
        const float width=std::min(f*17.5f,(available-(columns-1)*f)/columns);
        for (std::size_t i=0;i<projects.size();++i)
        {
            if (i%columns) { ImGui::SameLine(0,f); }
            const Entry& entry=projects[i];
            const std::string filename=entry.project.descriptorPath.filename().u8string();
            ImGui::PushID(static_cast<int>(i));
            if (DrawCard("##project",entry.project.name,filename.c_str(),{width,width*.59f+f*3.5f},selected==static_cast<int>(i),Icon::Folder,entry.thumbnail,entry.aspect))
            { selected=static_cast<int>(i); error.clear(); }
            if ((ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) ||
                (ImGui::IsItemFocused() && ImGui::IsKeyPressed(ImGuiKey_Enter)))
            { selected=static_cast<int>(i); activate=true; }
            ImGui::SetItemTooltip("%s",entry.project.descriptorPath.u8string().c_str());
            ImGui::PopID();
        }
    }

    void ProjectBrowser::DrawTemplate(void* owner)
    {
        const float f=ImGui::GetFontSize();
        const float available=ImGui::GetContentRegionAvail().x;
        const float cardWidth=std::min(available, f*12.5f);
        const bool wide=available > f*34.f;
        ImGui::BeginGroup();
        ImGui::TextDisabled("TEMPLATE");
        ImGui::Dummy({0,f*.15f});
        DrawCard("Blank template","Blank","Empty scene",{cardWidth,cardWidth*.62f+f*3.5f},true,Icon::Cube);
        ImGui::EndGroup();
        if (wide) { ImGui::SameLine(0,f*1.8f); } else { ImGui::Dummy({0,f*.35f}); }
        ImGui::BeginGroup();
        ImGui::TextDisabled("PROJECT SETTINGS");
        ImGui::Dummy({0,f*.3f});
        ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize,1.f);
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,{f*.55f,f*.35f});
        ImGui::PushStyleColor(ImGuiCol_FrameBg,IM_COL32(41,46,53,255));
        ImGui::PushStyleColor(ImGuiCol_Border,IM_COL32(79,90,101,255));
        ImGui::TextUnformatted("Project name");
        ImGui::SetNextItemWidth(-1);
        if (focusName) { ImGui::SetKeyboardFocusHere(); focusName=false; }
        if (TextField("##ProjectName",name,ImGuiInputTextFlags_AutoSelectAll)) { Validate(); }
        ImGui::Dummy({0,f*.35f});
        ImGui::TextUnformatted("Location");
        const float browseWidth = ImGui::CalcTextSize("Browse...").x + f;
        ImGui::SetNextItemWidth(std::max(f*2,ImGui::GetContentRegionAvail().x - browseWidth - ImGui::GetStyle().ItemSpacing.x));
        if (TextField("##ProjectLocation",location)) { Validate(); }
        ImGui::SameLine();
        if (ImGui::Button("Browse...",{browseWidth,0}))
        {
            const fs::path folder=ChooseProjectLocation(owner,fs::u8path(location));
            if (!folder.empty()) { location=folder.u8string(); Validate(); }
        }
        ImGui::PopStyleColor(2);
        ImGui::PopStyleVar(2);
        ImGui::Dummy({0,f*.6f});
        ImGui::TextDisabled("Project file");
        if (!preview.empty()) { DrawFilePath(preview); }
        ImGui::EndGroup();
    }

    bool ProjectBrowser::Draw(void* owner, std::optional<ProjectDescriptor>& result)
    {
        const float f=ImGui::GetFontSize();
        const ImVec2 space=ImGui::GetContentRegionAvail();
        // Keep the actions fixed while the cards or form scroll at smaller window sizes.
        const float sidebar=std::min(f*12.2f,space.x*.28f);
        ImGui::PushStyleColor(ImGuiCol_ChildBg,IM_COL32(32,35,40,255));
        ImGui::BeginChild("Project navigation",{sidebar,space.y},0,ImGuiWindowFlags_NoScrollbar);
        DrawNavigation();
        ImGui::EndChild();
        ImGui::PopStyleColor();
        ImGui::SameLine(0,0);
        ImGui::PushStyleColor(ImGuiCol_ChildBg,IM_COL32(25,27,31,255));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,{f*1.8f,f*1.35f});
        ImGui::BeginChild("Project content",{0,space.y},ImGuiChildFlags_AlwaysUseWindowPadding);
        ImGui::PopStyleVar();
        const bool recent=page==ProjectBrowserPage::Recent;
        Heading(recent ? "Recent Projects" : "New Project", 26.f);
        ImGui::Dummy({0,f*.45f});
        ImGui::Separator();
        ImGui::Dummy({0,f*.8f});
        const float footer=f*4.8f;
        ImGui::BeginChild("Project choices",{0,std::max(f*2,ImGui::GetContentRegionAvail().y-footer)});
        if (recent) { DrawProjects(); } else { DrawTemplate(owner); }
        ImGui::EndChild();
        const std::string& issue=error.empty() && !recent ? validation : error;
        ImGui::Separator();
        if (!issue.empty()) { ImGui::TextColored({1.f,.68f,.4f,1.f},"%s",issue.c_str()); }
        else if (recent && selected >= 0)
        {
            const std::string file=projects[selected].project.descriptorPath.u8string();
            ImGui::TextDisabled("%s",file.c_str());
            ImGui::SetItemTooltip("%s",file.c_str());
        }
        else { ImGui::Dummy({0,f}); }
        if (recent && ImGui::Button("Browse...",{f*6, f*2.25f}))
        {
            const fs::path file=ChooseProjectFile(owner,fs::u8path(location));
            if (!file.empty()) { result=ProjectDescriptor::Load(file,&error); }
        }
        if (recent) { ImGui::SameLine(); }
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max(0.f,ImGui::GetContentRegionAvail().x-f*12.1f-ImGui::GetStyle().ItemSpacing.x));
        const bool cancel = ImGui::Button("Cancel",{f*4.5f,f*2.25f});
        ImGui::SameLine();
        ImGui::BeginDisabled(recent ? selected < 0 : !validation.empty());
        ImGui::PushStyleColor(ImGuiCol_Button,IM_COL32(38,103,160,255));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered,IM_COL32(50,125,191,255));
        const bool clicked=ImGui::Button(recent ? "Open project" : "Create project",{f*7.6f,f*2.25f});
        ImGui::SetItemTooltip("Ctrl+Enter");
        ImGui::PopStyleColor(2);
        ImGui::EndDisabled();
        if (clicked || activate || (ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_Enter)))
        {
            activate=false;
            if (recent && selected>=0) { result=ProjectDescriptor::Load(projects[selected].project.descriptorPath,&error); }
            else if (!recent && validation.empty())
            { result=CreateBlankProject(preview.parent_path().parent_path()/preview.filename(),starterShaders,&error); }
        }
        ImGui::EndChild();
        ImGui::PopStyleColor();
        return cancel || result.has_value() || (ImGui::IsKeyPressed(ImGuiKey_Escape) && !ImGui::GetIO().WantTextInput);
    }
}
