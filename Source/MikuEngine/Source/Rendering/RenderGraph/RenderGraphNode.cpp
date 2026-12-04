#include "mikupch.h"
#include "RenderGraphNode.h"

namespace MIKU
{
    void RenderGraphDAG::RegisterNode(RenderGraphNode* node)
    {
        nodes.push_back(node);
    }

    void RenderGraphDAG::Clear()
    {
        nodes.clear();
    }
}