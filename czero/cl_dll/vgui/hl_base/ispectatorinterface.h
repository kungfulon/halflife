#ifndef ISPECTATORINTERFACE_H
#define ISPECTATORINTERFACE_H

#include "vgui/VGUI.h"

class ISpectatorInterface
{
public:
	virtual void Activate( void ) = 0;
	virtual void ShowBottomBar( void ) = 0;
	virtual void HideGUI( void ) = 0;
	virtual void DeactivateGUI( void ) = 0;
	virtual bool IsGUIVisible( void ) = 0;
	virtual bool IsActiveGUIVisible( void ) = 0;
	virtual void EnableInsetView(int) = 0;
	virtual void SetImage(const char *) = 0;
	virtual void Update(const char *, int, int, bool, int, const char *) = 0;
	virtual void UpdateSpectatorPlayerList( void ) = 0;
	virtual void UpdateTimer( void ) = 0;
	virtual void SetVisible(bool) = 0;
	virtual bool IsVisible( void ) = 0;
	virtual void SetParent(vgui2::VPANEL) = 0;
	virtual int GetTopBarHeight( void ) = 0;
	virtual int GetBottomBarHeight( void ) = 0;
};

#endif // ISPECTATORINTERFACE_H
