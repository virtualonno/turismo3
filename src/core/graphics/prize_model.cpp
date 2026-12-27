#define PRIZE_MATRIX_OWNER
#include "core/camera/zoom_projection.h"
#include "core/graphics/model_resource.h"
#include "core/graphics/pgl.h"
#include "core/graphics/pgl_matrix.h"
#include "core/graphics/prize_matrix.h"
#include "core/hud/prize_model_context_types.h"
#include "core/graphics/prize_model.h"
#include "core/graphics/vram.h"
#include "core/system/pdistd_heap.h"
#include "core/system/video_mode.h"
#include "gt3/compiler.h"

struct DatabaseIoContext;
extern DatabaseIoContext databaseIoContext;
extern "C" void *readDatabaseFile(const char *path, void *memory, int size, int flags, DatabaseIoContext *context);
class MiniPrize;

PrizeBase::PrizeBase() : model(0), active(0), visible(0), borrowed(0) {}

PrizeBase::~PrizeBase() {
    release();
}

void PrizeBase::attach(PrizeModel *source) {
    borrowed = 1;
    model = source;
    source->fixup();
    model->resource->prepare();
    model->reset(&context);
}

void loadPrizeData(MiniPrize *prize, const char *path, int memory, int size, int borrowed) {
    PrizeBase *base = (PrizeBase *)prize;
    base->release();
    base->borrowed = borrowed;
    if (memory) {
        readDatabaseFile(path, (void *)memory, size, 1, &databaseIoContext);
        base->model = (PrizeModel *)memory;
    } else {
        base->model = (PrizeModel *)readDatabaseFile(path, 0, 0, 1, &databaseIoContext);
    }
    base->model->fixup();
    base->model->resource->prepare();
    base->model->reset(&base->context);
}

void PrizeBase::release() {
    if (borrowed != 1) {
        pdistd::free(model);
        model = 0;
    }
}

void PrizeBase::draw() {
    if (model && visible == 1) render();
}

void PrizeBase::render() {
    model->advance(&context);
}

void PrizeBase::reset() {
    if (model) {
        model->reset(&context);
        model->resource->prepare();
    }
}

void PrizeBase::show() {
    visible = active = 1;
    reset();
}

void PrizeBase::hide() {
    active = 0;
    visible = 0;
}

void PrizeBase::drawModel(PrizeDrawCallback *callback) {
    context.applyFirst();
    if (callback) callback->beforeLighting();
    pglEnable(PGL_LIGHTING);
    configurePrizeLights(model);
    for (int i = 0; i < model->matrixCount; ++i) {
        float height = (i + 1) * -0.1f;
        pglPushMatrix();
        if (model->applyMatrix(i, height, 0)) {
            context.applySecond();
            if (callback) callback->beforeDraw();
            model->resource->draw(1);
        }
        pglPopMatrix();
    }
    pglPushMatrix();
    context.applySecond();
    if (callback) callback->beforeDraw();
    model->resource->draw(0);
    pglPopMatrix();
    pglDisable(PGL_LIGHTING);
}

float PrizeBase::fieldOfView() const {
    return 1.0471976f;
}

void PrizeBase::setProjection(float x, float y) {
    float right = raceTangent(0.5235988f);
    float left = -right;
    float ratio = 0.7f;
    float nearPlane = 0.1f;
    GraphicsMemory &display = gGraphicsMemory;
    pglAspectRatio(VIDEO_ASPECT_RATIO);
    float bottom = left * ratio;
    float top = -bottom;
    if (display.field) scaleModel(0.75f, 1.0f, 1.0f);
    setCameraFrustum(left * nearPlane + x, right * nearPlane + x,
                     bottom * nearPlane + y, top * nearPlane + y, nearPlane, 300.0f, nearPlane);
}

void PrizeBase::project(float x, float y, float z) {
    float scale = -0.1f / z;
    setProjection(scale * x, scale * y);
}

extern "C" void centerPreview(float x, float y) {
    translateModel(-x, -y, 0.0f);
}

float PrizeBase::height() const {
    return model ? model->height : 0.0f;
}

float PrizeBase::width() const {
    return model ? model->width : 0.0f;
}

int PrizeBase::count() const {
    return model ? model->count : 0;
}

void setPrizeModelFlagB(unsigned int param_0, unsigned int param_1) {
    *(unsigned char *)(unsigned char *)(param_0 + 141) = param_1;
    return;
}

void setPrizeModelFlagA(unsigned int param_0, unsigned int param_1) {
    *(unsigned char *)(unsigned char *)(param_0 + 140) = param_1;
    return;
}

ee_u64 prizeModelFlagB(unsigned int param_0) {
    return *(unsigned char *)(unsigned char *)(param_0 + 141);
}

ee_u64 prizeModelFlagA(unsigned int param_0) {
    return *(unsigned char *)(unsigned char *)(param_0 + 140);
}

void PrizeBase::applySecond() {
    context.applySecond();
}

void PrizeBase::applyFirst() {
    context.applyFirst();
}
