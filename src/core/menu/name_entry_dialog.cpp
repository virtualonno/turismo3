#include "core/menu/records_navigation.h"
#include "core/system/audio_rpc.h"
#include "core/system/control.h"

extern "C" int setPageMode(int mode);

namespace gt2k_menu {
void setMaxTextBoxLen(int length);
void setTextBoxOutput(char *text);
void setTextBoxInput(const char *text);

class ButtonList;
class Object;
extern "C" void selectIndexAndRefresh__Q29gt2k_menu10ButtonListi(ButtonList *list, int index);
} // namespace gt2k_menu

int openNameEntryDialog(void *page, const char *name, const char *src, char *out, int length, int callback, int arg) {
    using namespace gt2k_menu;
    RecordsNavigation *nav = static_cast<RecordsNavigation *>(page);
    char text[64];
    setMaxTextBoxLen(length);
    setTextBoxOutput(out);
    strcpy(text, src);
    setTextBoxInput(text);
    nav->open(name, 0);
    nav->enter(0);
    while (!nav->isDone()) {
        ButtonList *list = reinterpret_cast<ButtonList *>(nav->pages[nav->currentIndex()]);
        if (list && (nav->input->pressed() & 16)) {
            selectIndexAndRefresh__Q29gt2k_menu10ButtonListi(list, 6);
            continue;
        }
        if (callback && reinterpret_cast<int (*)(int)>(callback)(arg))
            nav->backRequested = 1;
        nav->update();
        setPageMode(1);
    }
    nav->finish();
    setPageMode(2);
    return nav->getResult();
}
