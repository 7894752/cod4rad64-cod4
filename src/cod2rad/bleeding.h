#ifndef BLEEDING_H
#define BLEEDING_H
#include "lighting.h"
#include <string.h>
void Lmap_FindBilinearBleeding( int threads );
void Lmap_InitBilinearBleeding( int count );
float Lmap_GetBleedWeight_Primary( int lightmap, int s, int t, int neighborS, int neighborT );
float Lmap_GetBleedWeight_Secondary( int lightmap, int s, int t, int neighborS, int neighborT );
#endif
