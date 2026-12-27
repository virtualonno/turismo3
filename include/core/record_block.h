#ifndef CORE_RECORD_BLOCK_H
#define CORE_RECORD_BLOCK_H

struct RecordBlock {
    unsigned char low[8], high[8];

    RecordBlock();
    RecordBlock(const RecordBlock &);
    RecordBlock &operator=(const RecordBlock &);
};

#endif
