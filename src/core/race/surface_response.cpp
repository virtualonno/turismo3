float surfaceResponseTable[5][16] = {
    { 3.0f, 2.5f, 0.5f, 0.2f, 0.8f, 0.3f, 1.4f, 0.6f,
      0.0f, 0.9f, 0.9f, 0.6f, 1.0f, 0.8f, 1.4f, 1.0f },
    { 0.3f, 1.3f, 0.0f, 0.0f, 0.0f, 0.3f, 0.2f, 0.0f,
      0.3f, 0.3f, 0.6f, 0.3f, 1.0f, 0.6f, 1.0f, 1.0f },
    { 1.0f, 3.0f, 0.0f, 0.0f, 0.3f, 0.5f, 1.0f, 0.0f,
      1.4f, 0.6f, 0.9f, 0.6f, 1.2f, 0.6f, 1.0f, 1.0f },
    { 0.3f, 1.3f, 0.0f, 0.0f, 0.0f, 0.0f, 0.2f, 0.0f,
      0.3f, 0.3f, 0.6f, 0.3f, 0.6f, 0.6f, 1.0f, 1.0f },
    { 0.5f, 3.3f, 0.0f, 0.0f, 0.2f, 0.5f, 0.2f, 0.0f,
      0.8f, 0.9f, 1.0f, 0.5f, 1.0f, 0.3f, 1.0f, 1.0f },
};

extern "C" float surfaceResponse(int row, int column) {
    return surfaceResponseTable[row][column];
}

__asm__(".globl surfaceResponse__Fii\nsurfaceResponse__Fii = surfaceResponse\n");
