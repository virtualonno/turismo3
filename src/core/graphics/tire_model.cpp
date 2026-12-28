#pragma implementation "tire_model.h"
#include "gt3/compiler.h"
#include "ps2_hw.h"
#include "core/graphics/ee_math.h"
#include "core/graphics/model_resource.h"
#include "core/graphics/pgl_matrix.h"
#include "core/graphics/pgl_project.h"
#include "core/graphics/rebase.h"
#include "core/graphics/tire_model.h"
#include "core/graphics/vram.h"
#include "core/system/pdistd_print_format.h"


void WheelAsset::fixup() {
    unsigned delta = (unsigned)this - base;
    base = (unsigned)this;
    if (payload) {
        REBASE(void *, payload);
        relocateTexture(payload);
    }
}

int WheelTexture::upload() {
    return gVramPool.uploadTexTable((TexTable *)payload);
}

extern "C" void useWheelTexture(WheelAsset *asset) {
    TexTable *table = (TexTable *)asset->payload;
    useStripTexture(table->entries);
}

char *tirePath(char *dst, int number, int menu) {
    if (menu) pdistd::sprintf(dst, "menu/tire/n%d", number);
    else pdistd::sprintf(dst, "tire/n%d", number);
    return dst;
}

void WheelLayout::fixup() {
    int delta = (char *)this - (char *)base;
    base = this;
    if (resource) {
        REBASE(ModelResource *, resource);
        resource->fixup();
    }
}

int WheelLayout::axle(int wheel) const {
    return flags & 1 ? wheel / 2 : 0;
}

extern "C" void selectWheelVariant(WheelLayout *layout, int variant, int wheel) {
    if (layout->flags & 8) return;
    if (layout->flags & 2) {
        ModelResource *model = layout->resource;
        selectTextureVariant(model, wheel & 1);
        ModelSet::selectVariant((ModelSet::Model *)model, wheel & 1);
    } else {
        ModelResource *model = layout->resource;
        selectTextureVariant(model, variant);
        ModelSet::selectVariant((ModelSet::Model *)model, variant);
    }
}

int WheelLayout::variant(int fallback, int wheel) const {
    if (flags & 8) return -1;
    if (flags & 2) return wheel & 1;
    return fallback;
}

int WheelLayout::mirrored(int wheel) const {
    return (wheel & 1) && (flags & 4);
}

char *wheelPath(char *dst, const char *name, int menu) {
    if (menu) pdistd::sprintf(dst, "menu/wheel/%s", name);
    else pdistd::sprintf(dst, "wheel/%s", name);
    return dst;
}

TireModelBase::TireModelBase() {
    tire.shape = 0;
    tire.layout = 0;
    defaultVariant = 0;
    tire.wheel = 0;
    tire.set(0.235f, 0.21335f, 0.3f);
}

TireModelBase::~TireModelBase() {}

void TireDimensions::set(float w, float radius, float ratio) {
    width = w;
    outerRadius = radius;
    aspectRatio = ratio;
    treadRadius = w * ratio + radius;
    boundRadius = EeMath::sqrt(treadRadius * treadRadius + w * w * 0.25f);
    treadWidth = boundRadius * 2.0f;
    float x = -w * 0.5f;
    float *p = corners[0];
    for (int i = 12; i >= 0; i -= 12) {
        p[0] = x; p[1] = -treadRadius; p[2] = -treadRadius;
        p[3] = x; p[4] = treadRadius; p[5] = -treadRadius;
        p[6] = x; p[7] = -treadRadius; p[8] = treadRadius;
        p[9] = x; p[10] = treadRadius; p[11] = treadRadius;
        p += 12;
        x += width;
    }
}

void TireDimensions::setOuterRadius(float width, float outer, float ratio) {
    set(width, outer - width * ratio, ratio);
}

void TireDimensions::setProfile(float width, float outer, float height) {
    float sidewall = height * 0.75f;
    set(width, outer - sidewall, sidewall / width);
}

struct PackedCorner {
    long xy __attribute__((packed));
    int z __attribute__((packed));
};

#define LOAD_CORNER(corner) do { \
        long xy_, z_; \
        EE_LDL_LDR_MEM(xy_, *(corner)); \
        z_ = (corner)->z; \
        EE_PCPYLD_INPLACE(z_, xy_); \
        VU0_QMTC2_NI(z_, 1); \
    } while (0)

/* Negative w swaps each pair of opposite planes in the clip flags. */
inline int excludedPlanes(int w) {
    unsigned int flags = vu0_vnop_cfc2_clip();
    if (w < 0) flags = (flags >> 1 | 0x2a) ^ (flags << 1 | 0x15);
    return flags & 0x3f;
}

/* Tests the corners of the bounding box against the view volume, and against the
   guard band to tell whether the tire's triangles need clipping. */
int TireModelBase::testBounds() {
    int outside = 0x3f;
    int crossing = 0;
    pgluLoadClipMatrix();
    vu0_vnop();
    for (int i = 0; i < 8; ++i) {
        int clip[4] __attribute__((aligned(16)));
        int guard[4] __attribute__((aligned(16)));
        LOAD_CORNER(reinterpret_cast<const PackedCorner *>(tire.corners[i]));
        VU0_TRANSFORM_CLIP_GUARD_VCLIPW();
        VU0_SQC2_WAIT3(1, clip);
        outside &= excludedPlanes(clip[3]);
        VU0_VCLIPW_XYZW(2);
        VU0_SQC2_WAIT3(2, guard);
        crossing |= excludedPlanes(guard[3]);
    }
    if (outside) return 0;
    if (!crossing) tire.enabled = 0;
    else tire.enabled = 1;
    return 1;
}

extern const float wheelOrigin[4] __attribute__((aligned(16))) = { 0.0f, 0.0f, 0.0f, 1.0f };

int TireModelBase::update() {
    if (!testBounds()) return 0;
    float eye[4];
    pglPushMatrix();
    pglInvertRigidMatrix();
    projectParticle(eye, wheelOrigin);
    pglPopMatrix();
    tire.hasModel = -(tire.width * 0.5f) - eye[0] > 0.0f;
    return 1;
}

void TireModelBase::show() {
    tire.enabled = 1;
    tire.hasModel = 1;
}

extern "C" void drawWheelInstance(TireModelBase *instance) {
    selectWheelVariant(instance->tire.layout, instance->defaultVariant, instance->tire.wheel);
    WheelLayout *layout = instance->tire.layout;
    int axle = layout->axle(instance->tire.wheel);
    layout->resource->draw(axle);
}

ee_u64 tireModelHasReflectionFlag(unsigned int model) {
    return (ee_u64)(unsigned int)(reinterpret_cast<const TireModelBase *>(model)->tire.shape->flags >> 1) & 1;
}

int TireModelBase::modelOffset() const {
    return tire.layout->axle(tire.wheel) * 3;
}

int TireModelBase::variant() const {
    return tire.layout->variant(defaultVariant, tire.wheel);
}

void setCoreWordSlot35(unsigned int model, unsigned int variant) {
    reinterpret_cast<TireModelBase *>(model)->defaultVariant = variant;
}

void setTireModelHandle(unsigned int model, unsigned int wheel) {
    reinterpret_cast<TireModelBase *>(model)->tire.wheel = wheel;
}

void setCoreWordField136(unsigned int model, unsigned int layout) {
    reinterpret_cast<TireModelBase *>(model)->tire.layout = reinterpret_cast<WheelLayout *>(layout);
}

void setTireModelResource(unsigned int model, unsigned int shape) {
    reinterpret_cast<TireModelBase *>(model)->tire.shape = reinterpret_cast<TireShape *>(shape);
}
