// What this build answers where a development build could choose.
namespace gt2k_menu {

int isAlwaysTrue() {
    return 1;
}

} // namespace gt2k_menu

int menuNoopZero() {
    return 0;
}

namespace gt2k_menu {

int isAlwaysFalse() {
    return 0;
}

} // namespace gt2k_menu

int defaultWidescreen() {
    return 0;
}

// The game comes on a DVD.
int discMediaType() {
    return 2;
}

extern "C" void raceStartupNoop() {
}
