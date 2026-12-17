#pragma once
#include "Rendering/Renderer/View/ViewPostProcess.h"
#include "Rendering/Shader/ShaderParameters.h"
#include <type_traits>

namespace MIKU
{
    // Fields authored on one volume. Unset overrides inherit lower-priority values.
    struct PostProcessSettings : PostProcessValues
    {
        std::string postProcessShader;
        ShaderParameterValues postProcessParameters;

        // A present map key also overrides when its value equals the engine default.
        // Direct C++ assignments of non-default values implicitly opt in.
        std::uint32_t explicitOverrides = 0;
        template<class Visitor>
        static void VisitFields(Visitor visit)
        {
            visit("toneMapping", &PostProcessSettings::toneMapping, 1u << 0);
            visit("antiAliasing", &PostProcessSettings::antiAliasing, 1u << 1);
            visit("temporalAA", &PostProcessSettings::temporalAA, 1u << 2);
            visit("exposure", &PostProcessSettings::exposure, 1u << 3);
            visit("bloomIntensity", &PostProcessSettings::bloomIntensity, 1u << 4);
            visit("bloomThreshold", &PostProcessSettings::bloomThreshold, 1u << 5);
            visit("bloomKnee", &PostProcessSettings::bloomKnee, 1u << 6);
            visit("bloomScatter", &PostProcessSettings::bloomScatter, 1u << 7);
            visit("bloomMipCount", &PostProcessSettings::bloomMipCount, 1u << 8);
            visit("farDepthOfField", &PostProcessSettings::farDepthOfField, 1u << 9);
            visit("outlineWidth", &PostProcessSettings::outlineWidth, 1u << 10);
            visit("outlineColor", &PostProcessSettings::outlineColor, 1u << 11);
            visit("outlineNormalThreshold", &PostProcessSettings::outlineNormalThreshold, 1u << 12);
            visit("outlineDepthThreshold", &PostProcessSettings::outlineDepthThreshold, 1u << 13);
            visit("postProcessShader", &PostProcessSettings::postProcessShader, 1u << 14);
        }

        std::uint32_t OverrideMask() const
        {
            static const PostProcessSettings defaults;
            auto mask = explicitOverrides;
            VisitFields([&](const char*, auto field, auto bit) {
                if (!(this->*field == defaults.*field)) { mask |= bit; }
            });
            return mask;
        }

        template<class Member>
        static std::uint32_t FieldBit(Member member)
        {
            std::uint32_t found = 0;
            VisitFields([&](const char*, auto field, auto bit) {
                if constexpr (std::is_same_v<decltype(member), decltype(field)>)
                { if (member == field) { found = bit; } }
            });
            return found;
        }

        bool UsesHdr() const { return PostProcessValues::UsesHdr() || !postProcessShader.empty(); }

        bool operator==(const PostProcessSettings& other) const
        {
            return OverrideMask() == other.OverrideMask() && toneMapping == other.toneMapping && antiAliasing == other.antiAliasing &&
                   temporalAA == other.temporalAA && exposure == other.exposure &&
                   bloomIntensity == other.bloomIntensity && bloomThreshold == other.bloomThreshold &&
                   bloomKnee == other.bloomKnee && bloomScatter == other.bloomScatter &&
                   bloomMipCount == other.bloomMipCount && farDepthOfField == other.farDepthOfField &&
                   outlineWidth == other.outlineWidth && outlineColor == other.outlineColor &&
                   outlineNormalThreshold == other.outlineNormalThreshold &&
                   outlineDepthThreshold == other.outlineDepthThreshold && postProcessShader == other.postProcessShader &&
                   postProcessParameters == other.postProcessParameters;
        }
    };
}
