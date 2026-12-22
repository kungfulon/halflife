#ifndef ICSTRIKEVIEWPORT_H
#define ICSTRIKEVIEWPORT_H

class ICSViewPort
{
public:
	virtual int GetForceCamera( void ) = 0;
	virtual void UpdateBuyPresets( void ) = 0;
	virtual void UpdateScheme( void ) = 0;
	virtual bool IsProgressBarVisible( void ) = 0;
	virtual void StartProgressBar(const char *, int, int, bool) = 0;
	virtual void UpdateProgressBar(const char *, int) = 0;
	virtual void StopProgressBar( void ) = 0;
};

extern ICSViewPort *gCSViewPortInterface;

#endif // ICSTRIKEVIEWPORT_H
