#ifndef GT3_CORE_MENU_MENU_COMMAND_H
#define GT3_CORE_MENU_MENU_COMMAND_H

namespace gt2k_menu {

class Transitive;

// One step of a menu animation script. An Operator runs the steps in order;
// a step that yields holds the script until the next frame.
struct MenuCommand {
    enum Opcode {
        Advance,
        Jump,
        Repeat,
        Stop, // detaches the operator; Kill also ends the item
        Restart,
        Wait,
        Kill,
        SetBounds,
        RandomizePosition,
        Move,
        MoveTo,
        Scale,
        CallScaleHook,
        Resize,
        ResizeTo,
        ScaleTo,
        SpringMove,
        LerpMove,
        SetColor,
        SetCornerColor,
        FadeColor,
        FadeCornerColor,
        FadeTwoCornerColors,
        ColorTo,
        SetAlpha,
        Fade,
        SetUV,
        ScrollUV,
        SetRect,
        MoveRect,
        Callback,
        SwitchScript,
        CallStartHook,
        CallEndHook,
    };

    int opcode;
    union {
        int offset;
        void (*callback)(Transitive *);
        const MenuCommand *script;
    };
    int count;
    int flags;
    float value[7];
    int yield;
};

} // namespace gt2k_menu

#endif
