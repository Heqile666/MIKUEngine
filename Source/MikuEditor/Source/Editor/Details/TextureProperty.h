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

    // Shader parameters already provide an ID scope. Model channels supply their row name here.
    TexturePropertyEdit DrawTextureProperty(const char* channelName, const TextureReference& reference,
                                            const InspectorAssets& assets, bool hasOverride, const char* clearLabel);
}
