#ifndef VGUI_VGUIVERTEX_H
#define VGUI_VGUIVERTEX_H

namespace vgui2
{
class VGuiVertex
{
public:
	VGuiVertex() {}
	VGuiVertex( int x, int y, float u, float v ) { SetVertex( x, y, u, v ); }
	void SetVertex( int x, int y );
	void SetVertex( int x, int y, float u, float v )
	{
		this->x = x;
		this->y = y;
		this->u = u;
		this->v = v;
	}

	int GetX() { return x; }
	int GetY() { return y; }
	float GetU() { return u; }
	float GetV() { return v; }
	void GetVertex( int &x1, int &y1, float &u1, float &v1 ) const
	{
		x1 = x;
		y1 = y;
		u1 = u;
		v1 = v;
	}
	bool operator==( VGuiVertex & ) const;

private:
	int x, y;
	float u, v;
};
}

#endif // VGUI_VGUIVERTEX_H
