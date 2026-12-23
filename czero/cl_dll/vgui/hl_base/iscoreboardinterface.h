#ifndef ISCOREBOARDINTERFACE_H
#define ISCOREBOARDINTERFACE_H
#pragma once

#include "vgui/VGUI.h"

class IScoreBoardInterface
{
public:
	virtual void Update(const char *, bool, bool) = 0;
	virtual void RebuildTeams(const char *, bool, bool) = 0;
	virtual void DeathMsg(int, int) = 0;
	virtual void Activate(bool) = 0;
	virtual void MoveToFront() = 0;
	virtual bool IsVisible() = 0;
	virtual void SetVisible(bool) = 0;
	virtual void SetParent(vgui2::VPANEL) = 0;
	virtual void SetMouseInput(bool) = 0;
};

#endif // ISCOREBOARDINTERFACE_H
