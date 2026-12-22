#ifndef SAMP_GAME_MODELVECTOR_H
#define SAMP_GAME_MODELVECTOR_H
#include "game/entity.h"

float ModelDotProduct(const CVector* a, const CVector* b);
void ModelCrossProduct(CVector* result, const CVector* a, const CVector* b);
void ModelSubtract(CVector* result, const CVector* a, const CVector* b);
void ModelAdd(CVector* result, const CVector* a, const CVector* b);
float ModelLength(const CVector* value);
void ModelNormalize(CVector* result, const CVector* value);

#endif
