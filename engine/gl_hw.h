#ifndef GL_HW_H
#define GL_HW_H

#include "const.h"

enum
{
	GL_HW_UNKNOWN,
	GL_HW_3Dfx,
	GL_HW_RIVA128,
	GL_HW_PCX2,
	GL_HW_PVRSG,
	GL_HW_RENDITIONV2200,
	GL_HW_3DLABS,
	GL_HW_ATIRAGE,
	GL_HW_i740,
	GL_HW_G200,
	GL_HW_RIVATNT,
	GL_HW_GEFORCE
};

extern int gGLHardwareType;
extern int gD3DMode;
extern int bDoScaledFBO;
extern qboolean g_bSupportsNPOTTextures;

#endif // GL_HW_H
