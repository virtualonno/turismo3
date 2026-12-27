#ifndef GT3_CORE_MENU_SLIDER_SPEC_H
#define GT3_CORE_MENU_SLIDER_SPEC_H

namespace gt2k_menu {

enum SliderMode { SliderCommit, SliderPreview };

typedef int (*SliderCallback)(void *, int, int);

// A slider steps over [first, end); [activeFirst, activeEnd) is the part it lets the player reach.
struct SliderSpec {
    int first, end, initial, step;
    SliderCallback callback;
    SliderMode mode;
    int activeFirst, activeEnd;

    template<class Callback>
    SliderSpec(int rangeFirst, int rangeEnd, int value, int increment, Callback changed,
               SliderMode when = SliderCommit, int reachFirst = 0, int reachEnd = 0)
        : first(rangeFirst), end(rangeEnd), initial(value), step(increment),
          callback(reinterpret_cast<SliderCallback>(changed)), mode(when),
          activeFirst(reachFirst), activeEnd(reachEnd) {}

    SliderSpec(const SliderSpec &spec)
        : first(spec.first), end(spec.end), initial(spec.initial), step(spec.step),
          callback(spec.callback), mode(spec.mode),
          activeFirst(spec.activeFirst), activeEnd(spec.activeEnd) {}
};

} // namespace gt2k_menu

#endif
