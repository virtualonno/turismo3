struct StringPairEntry {
    int key;
    const char *text;
};

struct StringPairTable {
    int count;
    StringPairEntry *entries;

    StringPairTable *fixup();
};

StringPairTable *StringPairTable::fixup() {
    entries = (StringPairEntry *)((char *)this + (int)entries);
    for (int i = 0; i < count; i++) {
        long off = (int)entries[i].text;
        entries[i].text = (const char *)this + off;
    }
    return this;
}
