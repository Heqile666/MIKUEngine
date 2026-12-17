#include "mikupch.h"
#include "AssetSystem.h"

namespace MIKU
{
    bool AssetSystem::Init()
    {
        if (assetDatabase) { return Log::Error("AssetSystem already initialized"); }
        assetDatabase = std::make_unique<RuntimeAssetDatabase>();
        return true;
    }
    void AssetSystem::Exit() { assetDatabase.reset(); }
}
