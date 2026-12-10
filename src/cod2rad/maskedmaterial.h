#ifndef MASKED_MATERIAL_H
#define MASKED_MATERIAL_H

#include "../cod2map/materials.h"

struct MaskedMaterial
{
    const MaterialInfoRaw *material;
    const LoadedTechSet *techSet;
    unsigned int flags;
    int maskWidth;
    int maskHeight;
    unsigned char *alphaMask;
    unsigned char *colorMask;

    unsigned char AllowsModelCollision() const;
};

const MaskedMaterial *RegisterMaskedMaterial( const char *name, unsigned int flags );

#endif
