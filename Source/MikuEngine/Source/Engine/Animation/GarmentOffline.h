#pragma once
#include "GarmentData.h"
#include <memory>

namespace MIKU
{
    // Deterministic, fixed-step high fidelity simulation. Bind copies the material
    // domain; Step accepts skinned poses, never authored cloth animation.
    class GarmentOffline
    {
    public:
        GarmentOffline();
        ~GarmentOffline();
        GarmentOffline(GarmentOffline&&) noexcept;
        GarmentOffline& operator=(GarmentOffline&&) noexcept;
        bool Bind(const GarmentMesh& mesh, std::string& error);
        bool Step(const GarmentFrame& frame, std::vector<glm::vec3>& solved,
                  GarmentStats& stats, std::string& error);
    private:
        struct Data;
        std::unique_ptr<Data> data;
    };
}
