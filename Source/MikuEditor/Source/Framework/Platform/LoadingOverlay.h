#pragma once
#include <cstdint>
#include <memory>
#include <string>

namespace MIKU
{
    class Window;

    struct LoadingOverlayStatus
    {
        std::string phase, asset, counts;
        double elapsedSeconds = 0, phaseSeconds = 0;
        double progress = 0;
    };

    // A native child surface keeps map loading responsive while the importer exclusively owns the renderer.
    class LoadingOverlay
    {
    public:
        LoadingOverlay(Window& parent, const std::string& project, const std::string& scene);
        ~LoadingOverlay();
        void Update(const LoadingOverlayStatus& status);
    private:
        struct Impl;
        std::unique_ptr<Impl> impl;
    };
}
