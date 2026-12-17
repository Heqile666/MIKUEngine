#pragma once
#include "Foundation/Subsystem.h"
#include "Engine/AssetManagement/RuntimeAssetDatabase.h"

namespace MIKU
{
    class AssetSystem final : public Subsystem
    {
    public:
        bool Init() override;
        void Exit() override;
        RuntimeAssetDatabase* GetAssetDatabase() const { return assetDatabase.get(); }
    private:
        std::unique_ptr<RuntimeAssetDatabase> assetDatabase;
    };
}
