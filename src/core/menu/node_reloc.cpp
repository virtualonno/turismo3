struct RelocLevel2 {
    unsigned char pad[0x144];
    int count;
    RelocLevel2 **children;
};

struct RelocLevel1 {
    unsigned char pad[0x104];
    int count;
    RelocLevel2 **children;
};

struct RelocLevel0 {
    int count;
    RelocLevel1 **children;
};

void relocateNodeLevel2(char *base, RelocLevel2 *node) {
    node->children = reinterpret_cast<RelocLevel2 **>(base + reinterpret_cast<int>(node->children));
    for (int i = 0; i < node->count; ++i) {
        unsigned long off = reinterpret_cast<unsigned long>(node->children[i]);
        node->children[i] = reinterpret_cast<RelocLevel2 *>(base + off);
        relocateNodeLevel2(base, node->children[i]);
    }
}

void relocateNodeLevel1(char *base, RelocLevel1 *node) {
    node->children = reinterpret_cast<RelocLevel2 **>(base + reinterpret_cast<int>(node->children));
    for (int i = 0; i < node->count; ++i) {
        unsigned long off = reinterpret_cast<unsigned long>(node->children[i]);
        node->children[i] = reinterpret_cast<RelocLevel2 *>(base + off);
        relocateNodeLevel2(base, node->children[i]);
    }
}

void relocateNodeLevel0(char *base, RelocLevel0 *node) {
    node->children = reinterpret_cast<RelocLevel1 **>(base + reinterpret_cast<int>(node->children));
    for (int i = 0; i < node->count; ++i) {
        unsigned long off = reinterpret_cast<unsigned long>(node->children[i]);
        node->children[i] = reinterpret_cast<RelocLevel1 *>(base + off);
        relocateNodeLevel1(base, node->children[i]);
    }
}
