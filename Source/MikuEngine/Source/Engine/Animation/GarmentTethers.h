#pragma once
#include "GarmentData.h"
#include <limits>
#include <queue>

namespace MIKU
{
    struct GarmentTether
    {
        std::uint32_t pin = UINT32_MAX;
        float length = std::numeric_limits<float>::max();
        float chord = 0.f;
    };

    // Built once after topology and paint validation. The shortest surface path
    // selects the pin without reaching across a slit or a separate garment.
    inline std::vector<GarmentTether> GarmentTethers(const GarmentMesh& mesh, const std::vector<float>& mobility)
    {
        using Index = std::uint32_t;
        using Distance = std::pair<float,Index>;
        std::vector<std::vector<Distance>> graph(mesh.rest.size());
        for (const auto t : mesh.triangles)
        {
            for (int j=0; j<3; ++j)
            {
                const Index a=t[j], b=t[(j+1)%3];
                const float s=glm::distance(mesh.rest[a],mesh.rest[b]);
                graph[a].emplace_back(s,b);
                graph[b].emplace_back(s,a);
            }
        }
        std::priority_queue<Distance,std::vector<Distance>,std::greater<Distance>> todo;
        std::vector<GarmentTether> links(mesh.rest.size());
        for (Index i=0; i<links.size(); ++i)
        {
            if (mobility[i]>0.f) { continue; }
            links[i]={i,0.f,0.f};
            todo.emplace(0.f,i);
        }
        while (!todo.empty())
        {
            const auto [d,a]=todo.top();
            todo.pop();
            if (d>links[a].length) { continue; }
            for (const auto [s,b] : graph[a])
            {
                if (d+s>=links[b].length) { continue; }
                links[b]={links[a].pin,d+s,0.f};
                todo.emplace(d+s,b);
            }
        }
        for (Index i=0; i<links.size(); ++i)
        {
            auto& link=links[i];
            if (link.pin==UINT32_MAX) { link={i,0.f,0.f}; }
            else { link.chord=glm::distance(mesh.rest[i],mesh.rest[link.pin]); }
        }
        return links;
    }
}
