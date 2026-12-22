#ifndef BASECAREERMENU_H
#define BASECAREERMENU_H

#include "vgui_controls/Frame.h"

class CCSCareerBaseMenu : public vgui2::Frame
{
protected:
	int m_offsetX;
	int m_offsetY;

public:
	CCSCareerBaseMenu(vgui2::Panel *, const char *, bool);
	virtual ~CCSCareerBaseMenu( void );
	virtual void Activate( void );
	virtual void ActivateBuildMode( void );
	void GetOffset( int &x, int &y ) { x = m_offsetX; y = m_offsetY; }
	void UpdateScheme( void );
};

#endif // BASECAREERMENU_H
