#include "VGUI_Border.h"
#include "VPanel.h"
#include "vgui_internal.h"
#include "vgui/KeyValues.h"
#include "vgui/IScheme.h"
#include "vgui/ISurface.h"
#include <stdio.h>
#include <string.h>

using namespace vgui2;

Border::Border()
{
	_inset[0] = _inset[1] = _inset[2] = _inset[3] = 0;
	_name = NULL;
	memset( _sides, 0, sizeof( _sides ) );
}

Border::~Border()
{
	delete [] _name;

	for ( int i = 0; i < 4; i++ )
	{
		delete [] _sides[i].lines;
	}
}

void Border::SetInset( int left, int top, int right, int bottom )
{
	_inset[0] = left;
	_inset[1] = top;
	_inset[2] = right;
	_inset[3] = bottom;
}

void Border::GetInset( int &left, int &top, int &right, int &bottom )
{
	left = _inset[0];
	top = _inset[1];
	right = _inset[2];
	bottom = _inset[3];
}

void Border::Paint( int x, int y, int wide, int tall )
{
	Paint( x, y, wide, tall, -1, 0, 0 );
}

void Border::Paint( int x, int y, int wide, int tall, int breakSide, int breakStart, int breakEnd )
{
	int i;
	for ( i = 0; i < _sides[SIDE_LEFT].count; i++ )
	{
		line_t *line = &_sides[SIDE_LEFT].lines[i];
		g_pSurface->DrawSetColor( line->col[0], line->col[1], line->col[2], line->col[3] );

		if ( breakSide == SIDE_LEFT )
		{
			if ( breakStart > 0 )
			{
				g_pSurface->DrawFilledRect( x + i, y + line->startOffset, x + i + 1, y + breakStart );
			}

			if ( breakEnd < tall - line->endOffset )
			{
				g_pSurface->DrawFilledRect( x + i, y + breakEnd + 1, x + i + 1, tall - line->endOffset );
			}
		}
		else
		{
			g_pSurface->DrawFilledRect( x + i, y + line->startOffset, x + i + 1, tall - line->endOffset );
		}
	}

	for ( i = 0; i < _sides[SIDE_TOP].count; i++ )
	{
		line_t *line = &_sides[SIDE_TOP].lines[i];
		g_pSurface->DrawSetColor( line->col[0], line->col[1], line->col[2], line->col[3] );

		if ( breakSide == SIDE_TOP )
		{
			if ( breakStart > 0 )
			{
				g_pSurface->DrawFilledRect( x + line->startOffset, y + i, x + breakStart, y + i + 1 );
			}

			if ( breakEnd < wide - line->endOffset )
			{
				g_pSurface->DrawFilledRect( x + breakEnd + 1, y + i, wide - line->endOffset, y + i + 1 );
			}
		}
		else
		{
			g_pSurface->DrawFilledRect( x + line->startOffset, y + i, wide - line->endOffset, y + i + 1 );
		}
	}

	for ( i = 0; i < _sides[SIDE_RIGHT].count; i++ )
	{
		line_t *line = &_sides[SIDE_RIGHT].lines[i];
		g_pSurface->DrawSetColor( line->col[0], line->col[1], line->col[2], line->col[3] );
		g_pSurface->DrawFilledRect( wide - i - 1, y + line->startOffset, wide - i, tall - line->endOffset );
	}

	for ( i = 0; i < _sides[SIDE_BOTTOM].count; i++ )
	{
		line_t *line = &_sides[SIDE_BOTTOM].lines[i];
		g_pSurface->DrawSetColor( line->col[0], line->col[1], line->col[2], line->col[3] );
		g_pSurface->DrawFilledRect( x + line->startOffset, tall - i - 1, wide - line->endOffset, tall - i );
	}
}

void Border::Paint( VPANEL panel )
{
	int wide, tall;
	((VPanel *)panel)->GetSize( wide, tall );
	Paint( 0, 0, wide, tall, -1, 0, 0 );
}

void Border::ApplySchemeSettings( IScheme *pScheme, KeyValues *inResourceData )
{
	const char *insetString = inResourceData->GetString( "inset", "0 0 0 0" );

	int left, top, right, bottom;
	GetInset( left, top, right, bottom );
	sscanf( insetString, "%d %d %d %d", &left, &top, &right, &bottom );
	SetInset( left, top, right, bottom );

	ParseSideSettings( SIDE_LEFT, inResourceData->FindKey( "Left" ), pScheme );
	ParseSideSettings( SIDE_TOP, inResourceData->FindKey( "Top" ), pScheme );
	ParseSideSettings( SIDE_RIGHT, inResourceData->FindKey( "Right" ), pScheme );
	ParseSideSettings( SIDE_BOTTOM, inResourceData->FindKey( "Bottom" ), pScheme );
}

void Border::ParseSideSettings( int side_index, KeyValues *inResourceData, IScheme *pScheme )
{
	if ( !inResourceData )
		return;

	int count = 0;
	KeyValues *kv;
	for ( kv = inResourceData->GetFirstSubKey(); kv; kv = kv->GetNextKey() )
	{
		count++;
	}

	_sides[side_index].count = count;
	_sides[side_index].lines = new line_t[count];

	int index = 0;
	for ( kv = inResourceData->GetFirstSubKey(); kv; kv = kv->GetNextKey() )
	{
		line_t *line = &_sides[side_index].lines[index];

		const char *col = kv->GetString( "color", NULL );
		line->col = pScheme->GetColor( col, Color() );

		col = kv->GetString( "offset", NULL );
		int Start = 0, end = 0;
		if ( col )
			sscanf( col, "%d %d", &Start, &end );

		line->startOffset = Start;
		line->endOffset = end;
		index++;
	}
}

const char *Border::GetName()
{
	if ( _name )
		return _name;

	return "";
}

void Border::SetName( const char *name )
{
	if ( _name )
		delete [] _name;

	_name = new char[strlen( name ) + 1];
	strcpy( _name, name );
}
