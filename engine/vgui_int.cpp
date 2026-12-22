#include "quakedef.h"
#include "common.h"
#include "vgui_EngineSurface.h"
#include "vgui_int.h"
#include "vgui_intwrap.h"
#include "vgui_intwrap2.h"

void VGui_Startup( void )
{
	VGuiWrap_Startup();
	VGuiWrap2_Startup();
}

void VGui_Shutdown( void )
{
	VGuiWrap_Shutdown();
	VGuiWrap2_Shutdown();
	EngineSurface::freeEngineSurface();
}

void VGui_CallEngineSurfaceAppHandler( void *event, void *userData )
{
	if ( !VGuiWrap2_CallEngineSurfaceAppHandler( event, userData ) )
		VGuiWrap_CallEngineSurfaceAppHandler( event, userData );
}

void *VGui_GetPanel( void )
{
	return VGuiWrap_GetPanel();
}

void VGui_ReleaseMouse( void )
{
	VGuiWrap_ReleaseMouse();
	VGuiWrap2_ReleaseMouse();
}

void VGui_GetMouse( void )
{
	VGuiWrap_GetMouse();
	VGuiWrap2_GetMouse();
}

void VGui_SetVisible( int state )
{
	VGuiWrap_SetVisible( state );
	VGuiWrap2_SetVisible( state );
}

void VGui_Paint( void )
{
	if ( VGuiWrap2_UseVGUI1() )
		VGuiWrap_Paint( !VGuiWrap2_IsGameUIVisible() );
	else
		VGuiWrap_Paint( 0 );
	VGuiWrap2_Paint();
}

int VGui_GameUIKeyPressed( void )
{
	return VGuiWrap2_GameUIKeyPressed();
}

int VGui_Key_Event( int down, int keynum, const char *pszCurrentBinding )
{
	return VGuiWrap2_Key_Event( down, keynum, pszCurrentBinding ) != 0;
}

int VGui_LoadBMP( FileHandle_t file, unsigned char *buffer, int bufsize, int *width, int *height )
{
	int success = 0;
	BITMAPFILEHEADER bmfHeader;
	DWORD dwBitsSize, dwFileSize;
	LPBITMAPINFO lpbmi;

	dwFileSize = FS_Size( file );
	FS_Read( &bmfHeader, sizeof( bmfHeader ), 1, file );
	if ( bmfHeader.bfType == 0x4D42 )
	{
		dwBitsSize = dwFileSize - sizeof( bmfHeader );
		char *pDIB = (char *)malloc( dwBitsSize );
		{
			int i, j;

			FS_Read( pDIB, dwBitsSize, 1, file );
			lpbmi = (LPBITMAPINFO)pDIB;
			*width = lpbmi->bmiHeader.biWidth;
			*height = lpbmi->bmiHeader.biHeight;
			int readWidth = *width;
			if ( readWidth % 4 )
				readWidth += ( *width + 4 ) % 4;

			unsigned char *rgba = (unsigned char *)pDIB + (bmfHeader.bfOffBits - sizeof( bmfHeader ));
			for ( i = 0; i < *height; ++i )
			{
				for ( j = 0; j < *width; ++j )
				{
					int y = *height - i - 1;
					int offs = y * readWidth + j;
					int offsdest = ( i * *width + j ) * 4;
					unsigned char *src = &rgba[offs];
					char *dst = (char *)&buffer[offsdest];
					dst[0] = lpbmi->bmiColors[*src].rgbRed;
					dst[1] = lpbmi->bmiColors[*src].rgbGreen;
					dst[2] = lpbmi->bmiColors[*src].rgbBlue;
					dst[3] = 255;
				}
			}
			success = 1;
		}
		free( pDIB );
	}
	FS_Close( file );
	return success;
}
