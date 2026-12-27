#include "core/graphics/model_layout.h"
#include "core/graphics/model_resource.h"
#include "core/graphics/rebase.h"
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"
#include <new>

#define FIXUP_BLOCK(type, field, action) do { \
    if (field) { \
        field = (type *)((char *)field + delta); \
        action; \
    } \
} while (0)

void ModelBlockOwner::fixup() {
    int delta = (char *)this - (char *)base;
    base = this;
    FIXUP_BLOCK(ModelLayout, layout, relocateModelLayout(layout));
    FIXUP_BLOCK(ModelResource, model, model->fixup());
    FIXUP_BLOCK(WheelAsset, texture, texture->fixup());
    FIXUP_BLOCK(WheelLayout, wheel, wheel->fixup());
    if (data) data += delta;
}

#undef FIXUP_BLOCK

void *ModelBlockOwner::alignedEnd() const {
    return (void *)(((unsigned)wheel + wheel->length + 63) & ~63u);
}
