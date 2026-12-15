#pragma once
#include <map>
#include <memory>
#include "Foundation/Log/Log.h"
#include <typeindex>
#include <type_traits>
#include <vector>

namespace MIKU
{
    class Subsystem
    {
    public:
        virtual ~Subsystem() = default;
        virtual bool Init() { return true; }
        virtual void Exit() {}
    };

    class SubsystemRegistry
    {
    public:
        ~SubsystemRegistry() { Shutdown(); }
        template<class T> T* RegisterSubsystem()
        {
            static_assert(std::is_base_of_v<Subsystem, T>, "T must derive from Subsystem");
            const std::type_index index(typeid(T));
            if (subsystemMap.count(index))
            {
                MIKU_CORE_ERROR("Subsystem {} is already registered", index.name());
                return nullptr;
            }
            std::unique_ptr<T> object = std::make_unique<T>();
            T* result = object.get();
            order.push_back(std::move(object));
            subsystemMap.emplace(index, result);
            return result;
        }
        template<class T> T* GetSubsystem() const
        {
            const std::map<std::type_index, Subsystem*>::const_iterator found = subsystemMap.find(std::type_index(typeid(T)));
            return found == subsystemMap.end() ? nullptr : static_cast<T*>(found->second);
        }
        void Shutdown()
        {
            subsystemMap.clear();
            while (!order.empty()) { order.back()->Exit(); order.pop_back(); }
        }
    private:
        std::map<std::type_index, Subsystem*> subsystemMap;
        std::vector<std::unique_ptr<Subsystem>> order;
    };
}
