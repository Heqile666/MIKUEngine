#pragma once
#include <memory>

namespace MIKU
{
    class World;

    class MikuEditor
    {
    public:
        MikuEditor();
        ~MikuEditor();
        MikuEditor(const MikuEditor&) = delete;
        MikuEditor& operator=(const MikuEditor&) = delete;

        bool Init(int argc, char** argv);
        int Run();
        bool Tick(bool capture);
        // Borrow the active world while a project is open.
        const World* GetWorld() const;
        // Unclipped projected bounds in the editor's screen coordinates.
        bool GetSelectionScreenBounds(float& left, float& top, float& right, float& bottom) const;
        void Exit();

    private:
        struct Impl;
        std::unique_ptr<Impl> impl;
    };
}
