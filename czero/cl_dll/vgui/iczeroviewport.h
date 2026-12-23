#ifndef ICZEROVIEWPORT_H
#define ICZEROVIEWPORT_H
#pragma once

class ICzeroViewPort
{
public:
	virtual void ShowWorldMap() = 0;
	virtual void HideWorldMap() = 0;
	virtual bool IsWorldMapVisible() = 0;
	virtual void UnlockMission(const char *) = 0;
	virtual void LockMission(const char *) = 0;
	virtual void CurrentMission(const char *) = 0;
};

extern ICzeroViewPort *gCzeroViewPortInterface;

#endif // ICZEROVIEWPORT_H
