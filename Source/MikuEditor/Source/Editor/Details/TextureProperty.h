#pragma once
#include "DetailsTypes.h"

namespace MIKU::Inspector
{
    enum class TextureEditAction { None, Assign, Clear, Reset, ChooseFile };

    struct TexturePropertyEdit
    {
        TextureEditAction action = TextureEditAction::None;
        std::string texture;
    };

    TexturePropertyEdit DrawTextureProperty(const TextureReference& reference, const InspectorAssets& assets, bool hasOverride);
}
