#pragma once

#include "Rendering/RenderGraph/RenderGraphCommon.h"

namespace MIKU
{
    enum class RenderGraphNodeType
    {
        Pass,
        Resource,
    };

    class RenderGraphNode
    {
    public:
        RenderGraphNode(const std::string& name, RenderGraphNodeType type)
            : name(name), type(type) {}
        virtual ~RenderGraphNode() = default;
        bool IsCulled() const { return !live; }
        const char* GetName() const
        {
            return name.c_str();
        }
        const std::vector<RenderGraphNode*>& GetInputs() const
        {
            return inputs;
        }
        const std::vector<RenderGraphNode*>& GetOutputs() const
        {
            return outputs;
        }
    protected:
        friend class RenderGraph;
        friend class RenderGraphBuilder;
        const std::string name;
        RenderGraphNodeType type;
        bool live = true;
        std::vector<RenderGraphNode*> inputs;
        std::vector<RenderGraphNode*> outputs;
    };

}
