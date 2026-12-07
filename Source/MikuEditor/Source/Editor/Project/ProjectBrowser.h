#pragma once
#include "Engine/Project/ProjectDescriptor.h"
#include <imgui.h>

namespace MIKU
{
    enum class ProjectBrowserPage { Recent, New };
    class EditorImages;

    class ProjectBrowser
    {
    public:
        ProjectBrowser(EditorImages& images, const std::vector<std::filesystem::path>& candidates, const std::filesystem::path& location,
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
        EditorImages& images;
        std::vector<Entry> projects;
        std::filesystem::path starterShaders, preview;
        std::string error, validation;
        std::string name, location;
        ProjectBrowserPage page;
        int selected = -1;
        bool activate = false, focusName = false;
    };
}
