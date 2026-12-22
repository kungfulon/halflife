#ifndef CEF_INCLUDE_INTERNAL_CEF_TYPES_LINUX_H
#define CEF_INCLUDE_INTERNAL_CEF_TYPES_LINUX_H

struct _GtkWidget;
typedef _GtkWidget GtkWidget;

enum cef_graphics_implementation_t
{
	DESKTOP_IN_PROCESS = 0,
	DESKTOP_IN_PROCESS_COMMAND_BUFFER = 1
};

struct _cef_window_info_t
{
	GtkWidget *m_ParentWidget;
	GtkWidget *m_Widget;
	int m_x;
	int m_y;
	int m_nWidth;
	int m_nHeight;
	bool m_bWindowRenderingDisabled;
	bool m_bPopupWindow;
};

typedef _cef_window_info_t cef_window_info_t;

#endif // CEF_INCLUDE_INTERNAL_CEF_TYPES_LINUX_H
