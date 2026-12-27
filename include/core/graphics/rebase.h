#ifndef CORE_GRAPHICS_REBASE_H
#define CORE_GRAPHICS_REBASE_H

/* A loaded file keeps absolute pointers and the address they were made for. Each
   macro moves one pointer by the delta in scope between that address and the real
   one. The last two leave a null pointer alone; the last is for byte pointers. */
#define REBASE(type, ptr) do { (ptr) = (type)((char *)(ptr) + delta); } while (0)
#define REBASE_OPTIONAL(type, ptr) do { if (ptr) (ptr) = (type)((char *)(ptr) + delta); } while (0)
#define REBASE_BYTES(ptr) do { if (ptr) (ptr) += delta; } while (0)

#endif
