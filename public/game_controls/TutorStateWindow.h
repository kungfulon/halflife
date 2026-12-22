#ifndef TUTORSTATEWINDOW_H
#define TUTORSTATEWINDOW_H

namespace vgui2 { class MessageBox; }

class CTutorStateWindow
{
protected:
	vgui2::MessageBox *m_messageBox;

public:
	CTutorStateWindow( void );
	virtual ~CTutorStateWindow( void );
	virtual void Activate(const char *);
	virtual void Activate(const wchar_t *);
	virtual void UpdatePosition( void );
	void GetPosition(int &, int &);

protected:
	void ComputeWindowPos(int, int, int &, int &);
};

#endif // TUTORSTATEWINDOW_H
