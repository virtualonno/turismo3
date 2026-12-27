#ifndef LOADER_SHA512_H
#define LOADER_SHA512_H

namespace SHA512 {

typedef unsigned long Word;

void initState(Word *state);

struct Context {
    Word bitCount;
    Word state[8];
    unsigned char *cursor;
    unsigned char buffer[128];

    Context() { initState(state); init(); }
    void init();
    void update(const unsigned char *data, unsigned int size);
    void finish(Word *digest);

private:
    void pad();
    void writeLength();
};

void writeDigest(unsigned char *bytes, const Word *digest);

}

#endif
