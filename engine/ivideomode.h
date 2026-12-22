#ifndef IVIDEOMODE_H
#define IVIDEOMODE_H

#include "modes.h"

#ifdef __cplusplus
class IVideoMode
{
public:
	virtual const char *GetName( void ) = 0;
	virtual bool Init(void *) = 0;
	virtual void PlayStartupSequence( void ) = 0;
	virtual void Shutdown( void ) = 0;
	virtual bool AddMode(int, int, int) = 0;
	virtual struct vmode_s *GetCurrentMode( void ) = 0;
	virtual struct vmode_s *GetMode( int ) = 0;
	virtual int GetModeCount( void ) = 0;
	virtual bool IsWindowedMode( void ) const = 0;
	virtual bool GetInitialized( void ) const = 0;
	virtual void SetInitialized(bool) = 0;
	virtual void UpdateWindowPosition( void ) = 0;
	virtual void FlipScreen( void ) = 0;
	virtual void RestoreVideo( void ) = 0;
	virtual void ReleaseVideo( void ) = 0;
};

extern IVideoMode *videomode;
void SetupSDLVideoModes( void );
void VideoMode_Create( void );
void VideoMode_GetVideoModes( struct vmode_s **liststart, int *count );
void VideoMode_GetCurrentRenderer( char *name, int namelen, int *windowed, int *hdmodels, int *addons_folder );

extern "C" {
#endif

extern int bNeedsFullScreenModeSwitch;
qboolean R_UseLegacyRender( void );
void VideoMode_SwitchMode( int hardware, int windowed );
void VideoMode_SetVideoMode( int width, int height, int bpp );
void VideoMode_GetCurrentVideoMode( int *wide, int *tall, int *bpp );
int VideoMode_IsWindowed( void );
void VideoMode_RestoreVideo( void );

#ifdef __cplusplus
}
#endif

#endif // IVIDEOMODE_H
