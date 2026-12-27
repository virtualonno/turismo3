#ifndef CORE_GRAPHICS_MODEL_COMMANDS_H
#define CORE_GRAPHICS_MODEL_COMMANDS_H

#include "core/graphics/model_resource.h"

namespace ModelSet {

/* Lets the owner of a model choose among the branches of its command lists. */
struct Callback {
    virtual ~Callback();
    virtual int select(int index);
    virtual int chooseLevel(float size);
};

extern Callback *renderMode;
extern int drawFlags;
extern int setupEnabled;
extern int useDetailLevels;
extern int forcedLevel;
extern float shapePosition;

float projectedRadius(const Bounds *bounds);
int detailLevel(float size);
void setShapePosition(float position);

const unsigned char *runCommand(unsigned char command, const unsigned char *data);

}

/* Operands follow their command byte without padding, low byte first. */
#define READ_SHORT(data) ({ \
        int value_; \
        __asm__ volatile("ulh %0, 0(%1)" : "=r"(value_) : "r"(data)); \
        value_; \
    })
#define NEXT_INDEX(data) ({ \
        int value_; \
        __asm__ volatile("ulhu %0, 0(%1)" : "=r"(value_) : "r"(data)); \
        (data) += 2; \
        value_; \
    })

#define READ_INT(data) ({ \
        int value_; \
        __asm__ volatile("lwl %0, 3+%1\n\tlwr %0, %1" : "=r"(value_) : "m"(*(data))); \
        value_; \
    })
#define READ_FLOAT(data) ({ \
        int bits_ = READ_INT(data); \
        float value_; \
        __asm__ volatile("mtc1 %1, %0" : "=f"(value_) : "r"(bits_)); \
        value_; \
    })

/* Follows a branch, whose offset is relative to where it is stored. */
#define JUMP(data, offset) do { (data) += (offset); } while (0)

#endif
