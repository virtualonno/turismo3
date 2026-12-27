#include "core/graphics/ee_math.h"
#include "core/graphics/menu_tire.h"
#include "core/graphics/model_resource.h"
#include "core/graphics/pgl_matrix.h"
#include "core/graphics/pgl_state.h"

MenuTireModel::MenuTireModel() {
    wheelModel = 0;
}

MenuTireModel::~MenuTireModel() {}

TStripChunk *MenuTireState::build(TStripChunk *buffer, int segments) {
    base.packet.setupPacket(0.001f, &base.tire, segments, 1, 1, 1);
    return base.packet.TirePacket::buildPacket(buffer);
}

extern const float menuWheelOrigin[4] = {0.0f, 0.0f, 0.0f, 1.0f};

int MenuTireModel::update() {
    if (!testBounds()) return 0;
    float eye[4];
    pglPushMatrix();
    pglInvertRigidMatrix();
    projectParticle(eye, menuWheelOrigin);
    pglPopMatrix();
    float face = -(tire.width * 0.5f);
    eye[0] -= face;
    float distance2 = eye[0] * eye[0] + eye[1] * eye[1] + eye[2] * eye[2];
    tire.hasModel = EeMath::rsqrt(eye[0], distance2) < 0.05f;
    return 1;
}

static inline int tirePacketBuilt(const TirePacket *p) {
    return p->built;
}

void MenuTireState::drawWheel(float toe, float camber, float, int drawTire, int drawProfile) {
    pglPushMatrix();
    int right = base.tire.wheel & 1;
    gt2k_menu::setCameraParamFloat(toe + (right ? 180.0f : 0.0f));
    pglRotateZ(camber);
    if (!static_cast<MenuTireModel *>(&base)->update()) {
        pglPopMatrix();
        return;
    }
    if (!base.tire.enabled) pglDisable(PGL_CLIP);
    pglDisable(PGL_ALPHA_TEST);
    pglDisable(PGL_DESTINATION_ALPHA_TEST);
    pglEnable(PGL_DEPTH_TEST);
    pglTexEnv(PGL_MODULATE);
    pglDepthMask(1);
    setHudWriteMask(~0u);
    pglPushMatrix();
    pglEnable(14);
    pglEnable(PGL_NORMAL_SCALE);
    translateModel(-base.tire.width * 0.5f, 0.0f, 0.0f);
    int mode = pglGetDrawMode();
    int reverse = mode == 1 ? 2 : 1;
    int mirrored = base.tire.layout->mirrored(base.tire.wheel);
    pglSetScale(base.tire.outerRadius, base.tire.outerRadius, base.tire.outerRadius);
    if (mirrored) {
        scaleModel(1.0f, 1.0f, -1.0f);
        pglSetDrawMode(reverse);
    }
    if (drawTire && tirePacketBuilt(&base.packet)) {
        pglTexParameter(PGL_TEXTURE_ALPHA, 0);
        base.packet.drawPacket();
        pglTexParameter(PGL_TEXTURE_ALPHA, 1);
    }
    if (base.tire.hasModel && base.wheelModel) {
        int flip = mirrored != 0;
        if (right ? (flip ^= 1) : flip) {
            scaleModel(1.0f, 1.0f, -1.0f);
            pglSetDrawMode(reverse);
        }
        if (base.tire.wheel / 2) base.wheelModel->draw(3);
        else base.wheelModel->draw(2);
    }
    pglSetDrawMode(mode);
    pglDisable(PGL_NORMAL_SCALE);
    pglDisable(14);
    pglPopMatrix();
    pglEnable(PGL_CLIP);
    pglDepthMask(1);
    setHudWriteMask(~0u);
    pglPopMatrix();
    if (!base.tire.shape || ((base.tire.shape->flags >> 1) & 1)) return;
    if (drawTire && drawProfile && tirePacketBuilt(&base.packet)) {
        pglPushMatrix();
        gt2k_menu::setCameraParamFloat(right ? 180.0f : 0.0f);
        pglRotateZ(camber);
        setHudWriteMask(0xffffff);
        base.packet.drawTreadOverlay();
        setHudWriteMask(~0u);
        pglPopMatrix();
    }
}

void setMenuTireModelSlot(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 196) = param_1;
}
