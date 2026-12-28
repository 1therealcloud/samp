#ifndef SAMP_GAME_MODELVECTOR_H
#define SAMP_GAME_MODELVECTOR_H
#include "game/entity.h"

float ModelDotProduct(const VECTOR* a, const VECTOR* b);
void ModelCrossProduct(VECTOR* result, const VECTOR* a, const VECTOR* b);
void ModelSubtract(VECTOR* result, const VECTOR* a, const VECTOR* b);
void ModelAdd(VECTOR* result, const VECTOR* a, const VECTOR* b);
float ModelLength(const VECTOR* value);
void ModelNormalize(VECTOR* result, const VECTOR* value);

#endif
