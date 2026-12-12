#include "editor/Editor.h"

int main() {
    sosage::Editor editor;
    if (!editor.Init()) {
        return 1;
    }
    editor.Run();
    editor.Shutdown();
    return 0;
}
