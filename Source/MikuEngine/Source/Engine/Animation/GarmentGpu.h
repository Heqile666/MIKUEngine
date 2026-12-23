#pragma once
#include "GarmentData.h"
#include <memory>

namespace MIKU
{
    // Each instance owns its simulation state. It uses an independent hardware
    // compute context; the renderer only consumes positions after a full step.
    class GarmentGpu
    {
    public:
        GarmentGpu();
        ~GarmentGpu();
        GarmentGpu(GarmentGpu&&) noexcept;
        GarmentGpu& operator=(GarmentGpu&&) noexcept;
        bool Bind(const GarmentMesh& mesh, std::string& error);
        // A deferred substep advances the persistent GPU history only. The next
        // published step reads the current positions, never a frame-old copy.
        enum class Output { Publish, Defer };
        bool Step(const GarmentFrame& frame, std::vector<glm::vec3>& solved,
                  GarmentStats& stats, std::string& error, bool readFit = false,
                  Output output = Output::Publish);

    private:
        struct Data;
        std::unique_ptr<Data> data;
    };
}
