#pragma once

namespace MIKU
{
    enum class DocumentDialogAction { None, Confirm, Discard, Cancel };
    struct DocumentDialogButton { const char* label; const char* hint; };
    // The caller supplies the body and ends the popup after processing the chosen action.
    bool BeginDocumentDialog(const char* id, const char* heading, const char* message);
    DocumentDialogAction DrawDocumentDialogActions(DocumentDialogButton primary, DocumentDialogButton secondary,
                                                   DocumentDialogButton cancel);
}
