#pragma once

namespace MIKU
{
    struct WorkspacePanels
    {
        static constexpr const char* BrowserTitle = "Content Browser";
        static constexpr const char* DrawerTitle = "Content Drawer";

        void RegisterLayoutSettings();
        void ShowContent();
        void CloseContent();
        void ShowOutputLog();
        void ToggleDrawer();
        void SetContentDocked(bool docked);

        bool contentDocked = false;
        bool drawerOpen = false;
        bool drawerAsTab = false;
        bool focusContent = false;
        bool outputLogOpen = false;
    };
}
