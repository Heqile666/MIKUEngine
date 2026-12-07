#pragma once
#include <memory>

namespace MIKU
{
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
        void Exit();

    private:
        struct Impl;
        std::unique_ptr<Impl> impl;
    };
}
