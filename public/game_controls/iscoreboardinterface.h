#ifndef ISCOREBOARDINTERFACE_H
#define ISCOREBOARDINTERFACE_H

#include "cl_dll/IVGuiClientDll.h"

class IScoreBoardInterface
{
public:
	virtual void Reset( void ) = 0;
	virtual void Update(const char *, bool, bool) = 0;
	virtual void RebuildTeams(const char *, bool, bool) = 0;
	virtual void DeathMsg(int, int) = 0;
	virtual void Activate(bool) = 0;
	virtual void MoveToFront( void ) = 0;
	virtual bool IsVisible( void ) = 0;
	virtual void SetVisible(bool) = 0;
	virtual void SetParent(vgui2::VPANEL) = 0;
	virtual void SetMouseInputEnabled(bool) = 0;
	virtual void SetTeamName(int, const char *) = 0;
	virtual void SetTeamDetails(int, int, int) = 0;
	virtual const char *GetTeamName(int) = 0;
	virtual VGuiLibraryTeamInfo_t GetPlayerTeamInfo(int) = 0;
};

#endif // ISCOREBOARDINTERFACE_H
