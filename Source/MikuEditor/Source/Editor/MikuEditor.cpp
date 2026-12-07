#include "MikuEditorModule.h"
#include "Private/MikuEditorPrivate.h"
#include "Foundation/Log/Log.h"

namespace MIKU
{
    MikuEditor::MikuEditor() : impl(std::make_unique<Impl>()) {}
    MikuEditor::~MikuEditor() = default;

    bool MikuEditor::Init(int argc, char** argv)
    {
        return impl->Init(argc, argv);
    }

    int MikuEditor::Run()
    {
        return impl->Run();
    }

    bool MikuEditor::Tick(bool capture)
    {
        return impl->Tick(capture);
    }

    void MikuEditor::Exit()
    {
        impl->Exit();
    }
}

int MikuEditorMain(int argc, char** argv)
{
    MIKU::Log::Init();
    MIKU::MikuEditor editor;
    if (!editor.Init(argc, argv)) { return 1; }
    return editor.Run();
}
