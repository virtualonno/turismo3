#include <stddef.h>
#include "core/menu/menu_command.h"
#include "core/menu/object.h"
#include "core/system/heap_operations.h"
#include "core/system/video_mode.h"
#include "core/system/virtual_slot.h"

extern float menuRandom(float low, float high);
extern void *currentMenuHeapAddress();
extern "C" void removeTransitiveOperatorById(void *, int);

struct OpInsn {
    int opcode;
    int arg;
    int count;
    char pad[32];
    int nextOffset;
};

namespace gt2k_menu {

static const float FrameRate = VideoFrameRate;
static const float FrameTime = 1.0f / FrameRate;

struct Operator {
    enum { Unset = -128 };
    const MenuCommand *script;
    int id, pc, loops, frames;
    float state[4];

    void init(const MenuCommand *, int);
    void step(Transitive *);

    int advance(const MenuCommand *, Transitive *);
    int kill(const MenuCommand *, Transitive *);
    int jump(const MenuCommand *, Transitive *);
    int repeat(const MenuCommand *, Transitive *);
    int restart(const MenuCommand *, Transitive *);
    int wait(const MenuCommand *, Transitive *);
    int setBounds(const MenuCommand *, Transitive *);
    int randomizePosition(const MenuCommand *, Transitive *);
    int move(const MenuCommand *, Transitive *);
    int moveTo(const MenuCommand *, Transitive *);
    int scale(const MenuCommand *, Transitive *);
    int callScaleHook(const MenuCommand *, Transitive *);
    int resize(const MenuCommand *, Transitive *);
    int resizeTo(const MenuCommand *, Transitive *);
    int scaleTo(const MenuCommand *, Transitive *);
    int springMove(const MenuCommand *, Transitive *);
    int lerpMove(const MenuCommand *, Transitive *);
    int setColor(const MenuCommand *, Transitive *);
    int setCornerColor(const MenuCommand *, Transitive *);
    int fadeColor(const MenuCommand *, Transitive *);
    int fadeCornerColor(const MenuCommand *, Transitive *);
    int fadeTwoCornerColors(const MenuCommand *, Transitive *);
    int colorTo(const MenuCommand *, Transitive *);
    int setAlpha(const MenuCommand *, Transitive *);
    int fade(const MenuCommand *, Transitive *);
    int setUV(const MenuCommand *, Transitive *);
    int scrollUV(const MenuCommand *, Transitive *);
    int setRect(const MenuCommand *, Transitive *);
    int moveRect(const MenuCommand *, Transitive *);
    int callback(const MenuCommand *, Transitive *);
    int switchScript(const MenuCommand *, Transitive *);
    int callStartHook(const MenuCommand *, Transitive *);
    int callEndHook(const MenuCommand *, Transitive *);
    int stop(const MenuCommand *, Transitive *) __asm__("execRemoveTransitiveOperator");
};

typedef int (Operator::*CommandHandler)(const MenuCommand *, Transitive *);
extern const CommandHandler commandHandlers[];

static inline float clampValue(float x, float low, float high) {
    if (x < low)
        x = low;
    if (x > high)
        x = high;
    return x;
}

static inline void setChannel(float *color, int channel, float value) {
    color[channel] = value;
}

static inline void adjustChannel(float *color, int channel, float delta) {
    color[channel] = clampValue(color[channel] + delta, 0.0f, 1.0f);
}

static inline void fadeComponents(Transitive *item, int index, const MenuCommand *op) {
    adjustChannel(item->m_colors[index], 0, op->value[0] * FrameTime);
    adjustChannel(item->m_colors[index], 1, op->value[1] * FrameTime);
    adjustChannel(item->m_colors[index], 2, op->value[2] * FrameTime);
    adjustChannel(item->m_colors[index], 3, op->value[3] * FrameTime);
}

int Operator::advance(const MenuCommand *op, Transitive *) {
    ++pc;
    return op->yield;
}

int Operator::jump(const MenuCommand *op, Transitive *) {
    pc += op->offset;
    return op->yield;
}

int Operator::repeat(const MenuCommand *op, Transitive *) {
    if (loops == Unset)
        loops = op->count;
    if (--loops < 0) {
        loops = Unset;
        ++pc;
    } else {
        pc += op->offset;
    }
    return op->yield;
}

} // namespace gt2k_menu

extern "C" int execRemoveTransitiveOperator(const OpInsn *insn, const OpInsn *ctx, void *obj) {
    removeTransitiveOperatorById(obj, insn->arg);
    return ctx->nextOffset;
}

namespace gt2k_menu {

int Operator::restart(const MenuCommand *op, Transitive *) {
    pc = 0;
    return op->yield;
}

int Operator::wait(const MenuCommand *op, Transitive *) {
    if (frames == Unset)
        frames = int(op->value[0] * FrameRate);
    if (--frames < 0) {
        frames = Unset;
        ++pc;
    }
    return op->yield;
}

int Operator::kill(const MenuCommand *op, Transitive *item) {
    item->markDead();
    return op->yield;
}

int Operator::setBounds(const MenuCommand *op, Transitive *item) {
    item->m_posX.setPosition(op->value[0]);
    item->m_posY.setPosition(op->value[1]);
    item->m_scaleX = op->value[2];
    item->m_scaleY = op->value[3];
    ++pc;
    return op->yield;
}

int Operator::randomizePosition(const MenuCommand *op, Transitive *item) {
    item->m_posX.setPosition(menuRandom(op->value[0], op->value[1]));
    item->m_posY.setPosition(menuRandom(op->value[2], op->value[3]));
    ++pc;
    return op->yield;
}

int Operator::move(const MenuCommand *op, Transitive *item) {
    if (frames == Unset)
        frames = int(op->value[2] * FrameRate);
    if (--frames < 0) {
        frames = Unset;
        ++pc;
    } else {
        item->m_posX.translate(op->value[0] * FrameTime);
        item->m_posY.translate(op->value[1] * FrameTime);
    }
    return op->yield;
}

int Operator::moveTo(const MenuCommand *op, Transitive *item) {
    if (frames == Unset) {
        float dx = op->value[0] - item->m_posX.getPosition();
        float dy = op->value[1] - item->m_posY.getPosition();
        if (dx == 0.0f && dy == 0.0f) {
            ++pc;
            return op->yield;
        }
        if (op->value[2] == 0.0f) {
            item->m_posX.setPosition(op->value[0]);
            item->m_posY.setPosition(op->value[1]);
            ++pc;
            return op->yield;
        }
        state[0] = dx / float(int(op->value[2] * FrameRate));
        state[1] = dy / float(int(op->value[2] * FrameRate));
        frames = int(op->value[2] * FrameRate);
    }
    if (--frames < 0) {
        item->m_posX.setPosition(op->value[0]);
        item->m_posY.setPosition(op->value[1]);
        frames = Unset;
        ++pc;
    } else {
        item->m_posX.translate(state[0]);
        item->m_posY.translate(state[1]);
    }
    return op->yield;
}

int Operator::scale(const MenuCommand *op, Transitive *item) {
    item->m_scaleX *= op->value[0];
    item->m_scaleY *= op->value[1];
    ++pc;
    return op->yield;
}

int Operator::callScaleHook(const MenuCommand *op, Transitive *item) {
    item->onScaleHook();
    ++pc;
    return op->yield;
}

int Operator::resize(const MenuCommand *op, Transitive *item) {
    if (frames == Unset)
        frames = int(op->value[2] * FrameRate);
    if (--frames < 0) {
        frames = Unset;
        ++pc;
    } else {
        item->m_scaleX += op->value[0] * FrameTime;
        item->m_scaleY += op->value[1] * FrameTime;
    }
    return op->yield;
}

int Operator::resizeTo(const MenuCommand *op, Transitive *item) {
    if (frames == Unset) {
        float sx = item->m_scaleX;
        float sy = item->m_scaleY;
        float dx = op->value[0] - sx;
        float dy = op->value[1] - sy;
        if (dx == 0.0f && dy == 0.0f) {
            ++pc;
            return op->yield;
        }
        state[0] = dx * FrameTime;
        state[1] = dy * FrameTime;
        frames = int(op->value[2] * FrameRate);
    }
    if (--frames < 0) {
        item->m_scaleX = op->value[0];
        item->m_scaleY = op->value[1];
        frames = Unset;
        ++pc;
    } else {
        item->m_scaleX += state[0];
        item->m_scaleY += state[1];
    }
    return op->yield;
}

int Operator::scaleTo(const MenuCommand *op, Transitive *item) {
    if (frames == Unset) {
        float dx = item->m_scaleX * op->value[0] - item->m_scaleX;
        float dy = item->m_scaleY * op->value[1] - item->m_scaleY;
        if (dx == 0.0f && dy == 0.0f) {
            ++pc;
            return op->yield;
        }
        if (op->value[2] == 0.0f) {
            ++pc;
            return op->yield;
        }
        state[0] = dx / float(int(op->value[2] * FrameRate));
        state[1] = dy / float(int(op->value[2] * FrameRate));
        frames = int(op->value[2] * FrameRate);
    }
    if (--frames < 0) {
        frames = Unset;
        ++pc;
    } else {
        item->m_scaleX += state[0];
        item->m_scaleY += state[1];
    }
    return op->yield;
}

int Operator::springMove(const MenuCommand *op, Transitive *item) {
    if (frames == Unset) {
        state[0] = op->value[0];
        state[1] = op->value[1];
        state[2] = op->value[2];
        state[3] = op->value[3];
        frames = int(op->value[4] * FrameRate);
    }
    if (--frames < 0) {
        frames = Unset;
        ++pc;
    } else {
        item->m_posX.force += (state[0] - item->m_posX.getPosition()) * state[2];
        item->m_posX.step(state[3]);
        item->m_posY.force += (state[1] - item->m_posY.getPosition()) * state[2];
        item->m_posY.step(state[3]);
    }
    return op->yield;
}

int Operator::lerpMove(const MenuCommand *op, Transitive *item) {
    if (frames == Unset) {
        state[0] = op->value[0];
        state[1] = op->value[1];
        state[2] = op->value[2];
        frames = int(op->value[3] * FrameRate);
    }
    if (--frames < 0) {
        frames = Unset;
        ++pc;
    } else {
        item->m_posX.lerp(state[0], state[2]);
        item->m_posY.lerp(state[1], state[2]);
    }
    return op->yield;
}

int Operator::setColor(const MenuCommand *op, Transitive *item) {
    for (int i = 0; i < 4; ++i) {
        float *color = item->m_colors[i];
        color[0] = op->value[0];
        color[1] = op->value[1];
        color[2] = op->value[2];
        color[3] = op->value[3];
    }
    ++pc;
    return op->yield;
}

int Operator::setCornerColor(const MenuCommand *op, Transitive *item) {
    unsigned int idx = op->offset;
    setChannel(item->m_colors[idx], 0, op->value[0]);
    setChannel(item->m_colors[idx], 1, op->value[1]);
    setChannel(item->m_colors[idx], 2, op->value[2]);
    setChannel(item->m_colors[idx], 3, op->value[3]);
    ++pc;
    return op->yield;
}

int Operator::fadeColor(const MenuCommand *op, Transitive *item) {
    if (frames == Unset)
        frames = int(op->value[4] * FrameRate);
    if (--frames < 0) {
        frames = Unset;
        ++pc;
    } else {
        for (int i = 0; i < 4; ++i)
            fadeComponents(item, i, op);
    }
    return op->yield;
}

int Operator::fadeCornerColor(const MenuCommand *op, Transitive *item) {
    if (frames == Unset)
        frames = int(op->value[4] * FrameRate);
    if (--frames < 0) {
        frames = Unset;
        ++pc;
    } else {
        fadeComponents(item, op->offset, op);
    }
    return op->yield;
}

int Operator::fadeTwoCornerColors(const MenuCommand *op, Transitive *item) {
    if (frames == Unset)
        frames = int(op->value[4] * FrameRate);
    if (--frames < 0) {
        frames = Unset;
        ++pc;
    } else {
        fadeComponents(item, op->offset, op);
        fadeComponents(item, op->count, op);
    }
    return op->yield;
}

int Operator::colorTo(const MenuCommand *op, Transitive *item) {
    if (frames == Unset) {
        frames = int(op->value[4] * FrameRate);
        if (op->value[4] != 0.0f) {
            const float *color = item->m_colors[0];
            float startRed = color[0];
            state[0] = (op->value[0] - startRed) / op->value[4] * FrameRate;
            float startGreen = color[1];
            state[1] = (op->value[1] - startGreen) / op->value[4] * FrameRate;
            float startBlue = color[2];
            state[2] = (op->value[2] - startBlue) / op->value[4] * FrameRate;
            float startAlpha = color[3];
            state[3] = (op->value[3] - startAlpha) / op->value[4] * FrameRate;
        }
    }
    if (--frames < 0) {
        for (int i = 0; i < 4; ++i) {
            float *color = item->m_colors[i];
            color[0] = op->value[0];
            color[1] = op->value[1];
            color[2] = op->value[2];
            color[3] = op->value[3];
        }
        frames = Unset;
        ++pc;
    } else {
        float *color = item->m_colors[0];
        float deltaRed = state[0];
        color[0] = clampValue(color[0] + deltaRed, 0.0f, 1.0f);
        float deltaGreen = state[1];
        color[1] = clampValue(color[1] + deltaGreen, 0.0f, 1.0f);
        float deltaBlue = state[2];
        color[2] = clampValue(color[2] + deltaBlue, 0.0f, 1.0f);
        float deltaAlpha = state[3];
        color[3] = clampValue(color[3] + deltaAlpha, 0.0f, 1.0f);
        for (int i = 1; i < 4; ++i) {
            const float *source = item->m_colors[0];
            float *dest = item->m_colors[i];
            dest[0] = source[0];
            dest[1] = source[1];
            dest[2] = source[2];
            dest[3] = source[3];
        }
    }
    return op->yield;
}

int Operator::setAlpha(const MenuCommand *op, Transitive *item) {
    item->m_alpha = op->value[0];
    ++pc;
    return op->yield;
}

int Operator::fade(const MenuCommand *op, Transitive *item) {
    if (frames == Unset)
        frames = int(op->value[1] * FrameRate);
    if (--frames < 0) {
        frames = Unset;
        ++pc;
    } else {
        item->m_alpha = clampValue(item->m_alpha + op->value[0] * FrameTime, 0.0f, 1.0f);
    }
    return op->yield;
}

int Operator::setUV(const MenuCommand *op, Transitive *item) {
    item->m_uv[0] = op->value[0];
    item->m_uv[1] = op->value[1];
    ++pc;
    return op->yield;
}

int Operator::scrollUV(const MenuCommand *op, Transitive *item) {
    if (frames == Unset)
        frames = int(op->value[2] * FrameRate);
    if (--frames < 0) {
        frames = Unset;
        ++pc;
    } else {
        item->m_uv[0] = clampValue(item->m_uv[0] + op->value[0] * FrameTime, 0.0f, 1.0f);
        // Retail writes both clamped components to the first coordinate.
        item->m_uv[0] = clampValue(item->m_uv[1] + op->value[1] * FrameTime, 0.0f, 1.0f);
    }
    return op->yield;
}

int Operator::setRect(const MenuCommand *op, Transitive *item) {
    item->m_charLimit = op->value[0];
    item->m_rect[0] = op->value[1];
    item->m_rect[1] = op->value[2];
    item->m_rect[2] = op->value[3];
    ++pc;
    return op->yield;
}

int Operator::moveRect(const MenuCommand *op, Transitive *item) {
    if (frames == Unset)
        frames = int(op->value[4] * FrameRate);
    if (--frames < 0) {
        frames = Unset;
        ++pc;
    } else {
        // Unlike the other property steps retail applies the same delta four times.
        for (int i = 0; i < 4; ++i) {
            item->m_charLimit += op->value[0] * FrameTime;
            item->m_rect[0] += op->value[1] * FrameTime;
            item->m_rect[1] += op->value[2] * FrameTime;
            item->m_rect[2] += op->value[3] * FrameTime;
        }
    }
    return op->yield;
}

int Operator::callback(const MenuCommand *op, Transitive *item) {
    op->callback(item);
    ++pc;
    return op->yield;
}

int Operator::switchScript(const MenuCommand *op, Transitive *) {
    script = op->script;
    pc = 0;
    return op->yield;
}

int Operator::callStartHook(const MenuCommand *op, Transitive *item) {
    item->onStartHook();
    ++pc;
    return op->yield;
}

int Operator::callEndHook(const MenuCommand *op, Transitive *item) {
    item->onEndHook();
    ++pc;
    return op->yield;
}

void Operator::step(Transitive *item) {
    if (!script)
        return;
    int status;
    do {
        const MenuCommand *op = &script[pc];
        status = (this->*commandHandlers[op->opcode])(op, item);
    } while (status != 1);
}

void Operator::init(const MenuCommand *commands, int operatorId) {
    script = commands;
    id = operatorId;
    pc = 0;
    loops = Unset;
    frames = Unset;
    state[0] = 0.0f;
    state[1] = 0.0f;
    state[2] = 0.0f;
    state[3] = 0.0f;
}

} // namespace gt2k_menu

void *allocateMenuMemory(size_t size) {
    return pdistdAllocatorAllocate(currentMenuHeapAddress(), size, 16);
}

void *allocateMenuArray(size_t size) {
    return allocateMenuMemory(size);
}

void releaseMenuMemory(void *memory) {
    pdistdAllocatorFree(currentMenuHeapAddress(), memory);
}

void releaseMenuArray(void *memory) {
    releaseMenuMemory(memory);
}

namespace gt2k_menu {

const CommandHandler commandHandlers[] __asm__("_9gt2k_menu$commandHandlers")
    __attribute__((section(".data"), aligned(8))) = {
    &Operator::advance,
    &Operator::jump,
    &Operator::repeat,
    &Operator::stop,
    &Operator::restart,
    &Operator::wait,
    &Operator::kill,
    &Operator::setBounds,
    &Operator::randomizePosition,
    &Operator::move,
    &Operator::moveTo,
    &Operator::scale,
    &Operator::callScaleHook,
    &Operator::resize,
    &Operator::resizeTo,
    &Operator::scaleTo,
    &Operator::springMove,
    &Operator::lerpMove,
    &Operator::setColor,
    &Operator::setCornerColor,
    &Operator::fadeColor,
    &Operator::fadeCornerColor,
    &Operator::fadeTwoCornerColors,
    &Operator::colorTo,
    &Operator::setAlpha,
    &Operator::fade,
    &Operator::setUV,
    &Operator::scrollUV,
    &Operator::setRect,
    &Operator::moveRect,
    &Operator::callback,
    &Operator::switchScript,
    &Operator::callStartHook,
    &Operator::callEndHook,
};

} // namespace gt2k_menu
