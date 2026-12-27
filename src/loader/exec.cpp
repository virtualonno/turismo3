#include <eekernel.h>

namespace loader {

void execProgram(void *entry, int argc, char *argv[]) {
    for (int i = 0; i < 16; ++i)
        RemoveSbusIntcHandler(i);
    _ExecPS2(entry, 0, argc, argv);
}

}
