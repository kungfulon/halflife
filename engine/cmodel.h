#ifndef HL_ENGINE_CMODEL_H
#define HL_ENGINE_CMODEL_H

#include "model.h"

#ifdef __cplusplus
extern "C" {
#endif

void Mod_Init( void );
byte *Mod_DecompressVis( byte *in, model_t *model );
void CM_CalcPAS( model_t *pModel );
void CM_FreePAS( void );
qboolean CM_HeadnodeVisible( mnode_t *node, byte *visbits, int *first_visible_leafnum );
byte *CM_LeafPVS( int leafnum );
byte *CM_LeafPAS( int leafnum );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_CMODEL_H
