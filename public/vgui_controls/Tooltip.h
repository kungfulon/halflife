#ifndef VGUI_TOOLTIP_H
#define VGUI_TOOLTIP_H
#ifdef _WIN32
#pragma once
#endif

#include "UtlVector.h"

namespace vgui2
{
	class Panel;
	class IScheme;

	class Tooltip
	{
	public:
		Tooltip( Panel *parent, const char *text );
		~Tooltip();
		void SetText( const char *text );
		const char *GetText();
		void ShowTooltip( Panel *panel );
		void HideTooltip();
		void SizeTextWindow();
		void ResetDelay();
		void PerformLayout();
		void InvalidateLayout();
		void SetTooltipFormatToSingleLine();
		void SetTooltipFormatToMultiLine();
		void SetTooltipDelay( int tooltipDelay );
		int GetTooltipDelay();

	private:
		virtual void ApplySchemeSettings( IScheme *scheme );
		CUtlVector<char> m_Text;
		int _delay;
		int _tooltipDelay;
		bool _makeVisible;
		bool _displayOnOneLine;
		bool m_bInvalidLayout;
	};
}

#endif // VGUI_TOOLTIP_H
