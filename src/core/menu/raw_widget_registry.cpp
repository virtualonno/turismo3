#include "core/menu/raw_factory.h"
#include "core/menu/operator_base.h"
#include "core/menu/operator_list.h"

namespace gt2k_menu {

#define GT2K_IMPLEMENT_RAW_WIDGET(Cls, NameStr) \
    const char *Cls::s_className = NameStr; \
    RawClassDesc desc##Cls = { \
        NameStr, \
        (RawWidgetCreateFn)(Cls *(*)(const RawWindowParam *))&Cls::create \
    }; \
    RawClassRegistry reg##Cls(&desc##Cls); \
    const char *Cls::getClassName() const { \
        return s_className; \
    } \
    Cls *Cls::create(int word0, int word1, int word2, int word3, int word4, int word5, int word6, int word7) { \
        RawWindowParam param; \
        param.words[0] = word0; \
        param.words[1] = word1; \
        param.words[2] = word2; \
        param.words[3] = word3; \
        param.words[4] = word4; \
        param.words[5] = word5; \
        param.words[6] = word6; \
        param.words[7] = word7; \
        return create(&param); \
    } \
    Cls *Cls::create(const RawWindowParam *param) { \
        if (!checkParam(param)) { \
            return 0; \
        } \
        return new Cls(param); \
    } \
    bool Cls::checkParam(const RawWindowParam *) { \
        return true; \
    }

GT2K_IMPLEMENT_RAW_WIDGET(RawCheckBox, "RawCheckBox")
GT2K_IMPLEMENT_RAW_WIDGET(RawLabel, "RawLabel")
GT2K_IMPLEMENT_RAW_WIDGET(RawList, "RawList")
GT2K_IMPLEMENT_RAW_WIDGET(RawListFixed, "RawListFixed")
GT2K_IMPLEMENT_RAW_WIDGET(RawListH, "RawListH")
GT2K_IMPLEMENT_RAW_WIDGET(RawListHFixed, "RawListHFixed")
GT2K_IMPLEMENT_RAW_WIDGET(RawListHPos, "RawListHPos")
GT2K_IMPLEMENT_RAW_WIDGET(RawListHSize, "RawListHSize")
GT2K_IMPLEMENT_RAW_WIDGET(RawListItem, "RawListItem")
GT2K_IMPLEMENT_RAW_WIDGET(RawListItemFixed, "RawListItemFixed")
GT2K_IMPLEMENT_RAW_WIDGET(RawListV, "RawListV")
GT2K_IMPLEMENT_RAW_WIDGET(RawListVFixed, "RawListVFixed")
GT2K_IMPLEMENT_RAW_WIDGET(RawListVPos, "RawListVPos")
GT2K_IMPLEMENT_RAW_WIDGET(RawListVSize, "RawListVSize")
GT2K_IMPLEMENT_RAW_WIDGET(RawScrollBar, "RawScrollBar")
GT2K_IMPLEMENT_RAW_WIDGET(RawWindow, "RawWindow")

} // namespace gt2k_menu
