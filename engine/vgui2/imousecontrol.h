#ifndef VGUI2_IMOUSECONTROL_H
#define VGUI2_IMOUSECONTROL_H

class IMouseControl
{
public:
	virtual bool VGUI2MouseControl( void ) = 0;
	virtual void SetVGUI2MouseControl(bool) = 0;
};

#endif // VGUI2_IMOUSECONTROL_H
