#include <stdio.h>
#include <stddef.h>
#include "vgui_EngineSurface.h"

#define vgui2 vgui
#include "vgui/VGuiVertex.h"
#undef vgui2

EngineSurface::EngineSurface( void )
{
	_renderPlat = NULL;
	createRenderPlat();
}
