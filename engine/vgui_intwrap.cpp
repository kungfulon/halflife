#include <SDL2/SDL.h>
#include "VGUI_App.h"
#include "VGUI_Panel.h"
#include "VGUI_Scheme.h"
#include "VGUI_EngineSurfaceWrap.h"
#include "quakedef.h"
#include "port.h"
#include "ivideomode.h"
#include "vgui_intwrap.h"
#include "vgui_intwrap2.h"

extern "C"
{
void ClientDLL_ActivateMouse( void );
void ClientDLL_DeactivateMouse( void );
void SetMouseEnable( qboolean fEnable );
void VGui_ViewportPaintBackground( int *extents );
}

// The hardware engine uses port.h handles in the win namespace.
namespace win
{
typedef ::HWND HWND;
typedef ::POINT POINT;
typedef ::RECT RECT;
}

win::HWND *pmainwindow;
static vgui::Panel *staticPanel;
static EngineSurfaceWrap *staticEngineSurface;

void VGuiWrap_SetRootPanelSize( void )
{
	win::POINT pnt;
	win::RECT rect;
	vgui::Panel *panel = (vgui::Panel *)VGuiWrap_GetPanel();
	if ( panel )
	{
		pnt.x = 0;
		pnt.y = 0;
		SDL_GetWindowPosition( (SDL_Window *)*pmainwindow, &pnt.x, &pnt.y );
		rect.left = 0;
		rect.top = 0;
		if ( VideoMode_IsWindowed() )
			SDL_GetWindowSize( (SDL_Window *)*pmainwindow, &rect.right, &rect.bottom );
		else
			VideoMode_GetCurrentVideoMode( &rect.right, &rect.bottom, NULL );
		rect.right += rect.left;
		rect.bottom += rect.top;
		panel->setBounds( pnt.x, pnt.y, rect.right, rect.bottom );
	}
}

class CDummyApp : public vgui::App
{
public:
	virtual void main( int argc, char **argv ) {}
	virtual void platTick() {}
};

static CDummyApp theApp;

void VGuiWrap_Startup( void )
{
	if ( staticEngineSurface )
		return;

	vgui::App::getInstance()->reset();
	staticPanel = new vgui::Panel( 0, 0, 320, 240 );
	staticPanel->setPaintBorderEnabled( false );
	staticPanel->setPaintBackgroundEnabled( false );
	staticPanel->setPaintEnabled( false );
	staticPanel->setCursor( vgui::App::getInstance()->getScheme()->getCursor( vgui::Scheme::scu_none ) );

	CreateInterfaceFn engineFactory = Sys_GetFactoryThis();
	staticEngineSurface = new EngineSurfaceWrap( staticPanel, (IEngineSurface *)engineFactory( "EngineSurface007", NULL ) );
	VGuiWrap_SetRootPanelSize();
}

void VGuiWrap_Shutdown( void )
{
	delete staticPanel;
	staticPanel = NULL;
	delete staticEngineSurface;
	staticEngineSurface = NULL;
}

int VGuiWrap_CallEngineSurfaceAppHandler( void *event, void *userData )
{
	if ( staticEngineSurface )
		staticEngineSurface->AppHandler( event, userData );
	return 0;
}

void *VGuiWrap_GetPanel( void )
{
	g_engdstAddrs.VGui_GetPanel();
	return staticPanel;
}

void VGuiWrap_ReleaseMouse( void )
{
	if ( vgui::App::getInstance() && staticEngineSurface )
	{
		if ( VGuiWrap2_UseVGUI1() )
		{
			staticEngineSurface->setCursor( vgui::App::getInstance()->getScheme()->getCursor( vgui::Scheme::scu_arrow ) );
			staticEngineSurface->lockCursor();
		}
		ClientDLL_DeactivateMouse();
		SetMouseEnable( false );
	}
}

void VGuiWrap_GetMouse( void )
{
	if ( staticEngineSurface )
	{
		if ( VGuiWrap2_UseVGUI1() )
			staticEngineSurface->unlockCursor();
		ClientDLL_ActivateMouse();
		SetMouseEnable( true );
	}
}

void VGuiWrap_SetVisible( int state )
{
	if ( staticPanel )
	{
		if ( state )
			staticPanel->setVisible( true );
		else
			staticPanel->setVisible( false );
	}
}

void VGuiWrap_Paint( int paintAll )
{
	vgui::Panel *panel = (vgui::Panel *)VGuiWrap_GetPanel();
	if ( panel )
	{
		VGuiWrap_SetRootPanelSize();
		panel->repaint();
		vgui::App::getInstance()->externalTick();
		if ( paintAll )
			panel->paintTraverse();
		else
		{
			int extents[4];
			panel->getAbsExtents( extents[0], extents[1], extents[2], extents[3] );
			VGui_ViewportPaintBackground( extents );
		}
	}
}
