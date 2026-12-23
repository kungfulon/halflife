#ifndef CZEROVIEWPORT_H
#define CZEROVIEWPORT_H
#pragma once

#include "hl_base/vgui_TeamFortressViewport.h"
#include "iczeroviewport.h"

class CWorldMap;

class CZEROViewPort : public TeamFortressViewport, public ICzeroViewPort
{
public:
	CZEROViewPort();
	virtual ~CZEROViewPort();

	virtual void Initialize( CreateInterfaceFn *factories, int count );
	virtual void Start();
	virtual void SetParent( vgui2::VPANEL parent );
	virtual int KeyInput( int down, int keynum, const char *pszCurrentBinding );
	virtual void UpdateSpectatorPanel();
	virtual void OnLevelChange();
	virtual void ActivateClientUI();

	virtual void ShowWorldMap();
	virtual void HideWorldMap();
	virtual bool IsWorldMapVisible();
	virtual void UnlockMission( const char *mapName );
	virtual void LockMission( const char *mapName );
	virtual void CurrentMission( const char *mapName );

private:
	CWorldMap *m_pWorldMap;
};

#endif // CZEROVIEWPORT_H
