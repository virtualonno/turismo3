#ifndef CORE_MOVIE_BLOCK_PREDICTION_H
#define CORE_MOVIE_BLOCK_PREDICTION_H

#ifdef __cplusplus
extern "C" {
#endif

/* Build one macroblock's prediction from reference samples. Displacements are
   in half samples; average blends with the prediction already in dest. */
void predictLuma(unsigned char *dest, unsigned char *source, int x, int y, int dx, int dy, int average);
void predictChroma(unsigned char *dest, unsigned char *source, int x, int y, int dx, int dy, int average);

#ifdef __cplusplus
}
#endif

#endif
