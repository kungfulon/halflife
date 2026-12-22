#ifndef TUTORTEXTWINDOW_H
#define TUTORTEXTWINDOW_H

class CTutorMessageBox;

class CTutorTextWindow
{
protected:
	CTutorMessageBox *m_messageBox;
	int m_spectatorPosition;
	int m_hardwareMode;

public:
	CTutorTextWindow(int);
	virtual ~CTutorTextWindow( void );
	virtual void Activate(const wchar_t *, int, int);
	virtual void AnimateOffscreen( void );
	void GetPosition(int &, int &);

protected:
	int ComputeWindowHeight(int);
};

#endif // TUTORTEXTWINDOW_H
