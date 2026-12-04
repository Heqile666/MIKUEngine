#pragma once
#include "Engine/Project/ProjectDescriptor.h"
#include <imgui.h>

namespace MIKU
{
    bool GetNewProjectPath(const std::filesystem::path& location, const std::filesystem::path& name,
                           std::filesystem::path& descriptor, std::string& error);
    // Create a new directory beside the chosen name: Location/Name/Name.project.
    std::optional<ProjectDescriptor> CreateBlankProject(const std::filesystem::path& chosenFile,
        const std::filesystem::path& starterShaders, std::string* error = nullptr);

    enum class ProjectBrowserPage { Recent, New };
    class ImGuiRenderer;

    class ProjectBrowser
    {
    public:
        ProjectBrowser(ImGuiRenderer& renderer, const std::vector<std::filesystem::path>& candidates, const std::filesystem::path& location,
                       const std::filesystem::path& starterShaders, ProjectBrowserPage page);
        ~ProjectBrowser();
        // Returns true when the browser should close. Cancellation leaves the result empty.
        bool Draw(void* owner, std::optional<ProjectDescriptor>& result);
    private:
        void DrawNavigation();
        void DrawProjects();
        void DrawTemplate(void* owner);
        void Validate();
        struct Entry { ProjectDescriptor project; ImTextureRef thumbnail{}; float aspect = 1.f; };
        ImGuiRenderer& renderer;
        std::vector<Entry> projects;
        std::filesystem::path starterShaders, preview;
        std::string error, validation;
        std::string name, location;
        ProjectBrowserPage page;
        int selected = -1;
        bool activate = false, focusName = false;
    };
}
