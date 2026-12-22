#ifndef BASEUISURFACE_FONT_H
#define BASEUISURFACE_FONT_H

typedef unsigned char uchar;
class SurfacePlat;

class BaseFontPlat;

class EngineFont
{
protected:
	char *_name;
	BaseFontPlat *_plat;
	int _id;
public:
	EngineFont(const char *, void *, int, int, int, float, int, bool, bool, bool, bool);
	virtual ~EngineFont();
private:
	virtual void Init(const char *, void *, int, int, int, float, int, bool, bool, bool, bool);
public:
	BaseFontPlat *getPlat();
	virtual void getCharRGBA(int, int, int, int, int, uchar *);
	virtual void GetCharABCwide(int, int &, int &, int &);
	virtual void GetTextSize(const char *, int &, int &);
	virtual int GetTall();
	virtual int getId();
};

static_assert( sizeof( EngineFont ) == 16, "EngineFont ABI" );

class BaseFontPlat
{
public:
	virtual ~BaseFontPlat() {}
	virtual bool equals(const char *, int, int, float, int, bool, bool, bool, bool) = 0;
	virtual void getCharRGBA(int, int, int, int, int, uchar *) = 0;
	virtual void GetCharABCwide(int, int &, int &, int &) = 0;
	virtual int GetTall() = 0;
	virtual void DrawSetTextFont(SurfacePlat *) = 0;
	virtual int getId() = 0;
};

static_assert( sizeof( BaseFontPlat ) == 4, "BaseFontPlat ABI" );

void Font_Reset( void );

#endif // BASEUISURFACE_FONT_H
