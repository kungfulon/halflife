#include <VGUI_String.h>
#include <string.h>

using namespace vgui;

// The original string uses shallow copies and never releases shared storage.
String::String()
{
	_text = "";
}

String::String( const char *text )
{
	int len = getCount( text );
	_text = new char[len + 1];
	memcpy( _text, text, len );
	_text[len] = 0;
}

String::String( const String &src )
{
	_text = src._text;
}

String::~String() {}

int String::getCount( const char *text )
{
	int ctr = 0;
	while ( true )
	{
		if ( text[ctr] == 0 )
			break;
		ctr++;
	}
	return ctr;
}

int String::getCount()
{
	return getCount( _text );
}

String String::operator+( String text )
{
	int len0 = getCount();
	int len1 = text.getCount();
	String *newString = new String;
	newString->_text = new char[len0 + len1 + 1];
	memcpy( newString->_text, _text, len0 );
	memcpy( newString->_text + len0, text._text, len1 );
	newString->_text[len0 + len1] = 0;
	return *newString;
}

String String::operator+( const char *text )
{
	int len0 = getCount();
	int len1 = getCount( text );
	String *newString = new String;
	newString->_text = new char[len0 + len1 + 1];
	memcpy( newString->_text, _text, len0 );
	memcpy( newString->_text + len0, text, len1 );
	newString->_text[len0 + len1] = 0;
	return *newString;
}

bool String::operator==( String text )
{
	char *text2 = text._text;
	int ctr = 0;
	while ( true )
	{
		if ( _text[ctr] != text2[ctr] )
			return false;
		if ( _text[ctr] == 0 )
			return true;
		ctr++;
	}
}

bool String::operator==( const char *text )
{
	int ctr = 0;
	while ( true )
	{
		if ( _text[ctr] != text[ctr] )
			return false;
		if ( _text[ctr] == 0 )
			return true;
		ctr++;
	}
}

char String::operator[]( int index )
{
	return _text[index];
}

const char *String::getChars()
{
	return _text;
}

void String::test() {}
