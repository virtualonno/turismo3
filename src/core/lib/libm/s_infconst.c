union __dmath {
    unsigned int i[2];
    double d;
};

const union __dmath __infinity[] = { { { 0x00000000, 0x7ff00000 } } };
