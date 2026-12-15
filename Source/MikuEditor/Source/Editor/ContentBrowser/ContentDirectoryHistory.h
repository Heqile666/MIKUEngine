#pragma once
#include <filesystem>
#include <utility>
#include <vector>

namespace MIKU
{
    class ContentDirectoryHistory
    {
    public:
        enum class Direction { Back, Forward };

        void Visit(const std::filesystem::path& current)
        {
            if (!current.empty()) { back.push_back(current); }
            forward.clear();
        }

        bool CanMove(Direction direction) const
        {
            return !(direction == Direction::Back ? back : forward).empty();
        }

        template<class IsAvailable>
        std::filesystem::path Move(Direction direction, const std::filesystem::path& current, IsAvailable isAvailable)
        {
            std::vector<std::filesystem::path>& source = direction == Direction::Back ? back : forward;
            std::vector<std::filesystem::path>& destination = direction == Direction::Back ? forward : back;
            while (!source.empty())
            {
                std::filesystem::path candidate = std::move(source.back());
                source.pop_back();
                if (candidate == current || !isAvailable(candidate)) { continue; }
                destination.push_back(current);
                return candidate;
            }
            return {};
        }

    private:
        std::vector<std::filesystem::path> back, forward;
    };
}
