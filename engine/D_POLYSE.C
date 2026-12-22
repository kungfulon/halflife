#include "quakedef.h"
#include "d_iface.h"
#include "vid.h"
#include "render.h"
#include "engine_color.h"
#include <x86intrin.h>

#define SPAN_SENTINEL (-999999)

typedef struct
{
	int quotient;
	int remainder;
} adivtab_t;

// Quotient rounded toward minus infinity and the corresponding remainder.
// The zero-divisor column denotes a zero-height edge.
#define ADIV_Q(x,y) ((x) / (y) - (((x) % (y)) != 0 && ((x) < 0) != ((y) < 0)))
#define ADIV_PAIR(x,y) { ADIV_Q(x,y), (x) - (y) * ADIV_Q(x,y) }
#define ADIV_ROW(x) \
	ADIV_PAIR(x,-15), ADIV_PAIR(x,-14), ADIV_PAIR(x,-13), ADIV_PAIR(x,-12), \
	ADIV_PAIR(x,-11), ADIV_PAIR(x,-10), ADIV_PAIR(x,-9), ADIV_PAIR(x,-8), \
	ADIV_PAIR(x,-7), ADIV_PAIR(x,-6), ADIV_PAIR(x,-5), ADIV_PAIR(x,-4), \
	ADIV_PAIR(x,-3), ADIV_PAIR(x,-2), ADIV_PAIR(x,-1), { 0, 0 }, \
	ADIV_PAIR(x,1), ADIV_PAIR(x,2), ADIV_PAIR(x,3), ADIV_PAIR(x,4), \
	ADIV_PAIR(x,5), ADIV_PAIR(x,6), ADIV_PAIR(x,7), ADIV_PAIR(x,8), \
	ADIV_PAIR(x,9), ADIV_PAIR(x,10), ADIV_PAIR(x,11), ADIV_PAIR(x,12), \
	ADIV_PAIR(x,13), ADIV_PAIR(x,14), ADIV_PAIR(x,15), ADIV_PAIR(x,16)

void D_DrawSubdiv( void );
void D_DrawNonSubdiv( void );
void D_PolysetRecursiveTriangle( int *lp1, int *lp2, int *lp3 );
void D_RasterizeAliasPolySmooth( void );
void D_PolysetSetEdgeTable( void );

int r_p0[6];
int r_p1[6];
int r_p2[6];
byte *d_pcolormap;
int d_aflatcolor;
int d_xdenom;
edgetable *pedgetable;
edgetable edgetables[12] = {
	{ 0, 1, r_p0, r_p2, NULL, 2, r_p0, r_p1, r_p2 },
	{ 0, 2, r_p1, r_p0, r_p2, 1, r_p1, r_p2, NULL },
	{ 1, 1, r_p0, r_p2, NULL, 1, r_p1, r_p2, NULL },
	{ 0, 1, r_p1, r_p0, NULL, 2, r_p1, r_p2, r_p0 },
	{ 0, 2, r_p0, r_p2, r_p1, 1, r_p0, r_p1, NULL },
	{ 0, 1, r_p2, r_p1, NULL, 1, r_p2, r_p0, NULL },
	{ 0, 1, r_p2, r_p1, NULL, 2, r_p2, r_p0, r_p1 },
	{ 0, 2, r_p2, r_p1, r_p0, 1, r_p2, r_p0, NULL },
	{ 0, 1, r_p1, r_p0, NULL, 1, r_p1, r_p2, NULL },
	{ 1, 1, r_p2, r_p1, NULL, 1, r_p0, r_p1, NULL },
	{ 1, 1, r_p1, r_p0, NULL, 1, r_p2, r_p0, NULL },
	{ 0, 1, r_p0, r_p2, NULL, 1, r_p0, r_p1, NULL },
};
int a_sstepxfrac;
int a_tstepxfrac;
int r_lstepx;
int a_ststepxwhole;
int r_sstepx;
int r_tstepx;
int r_lstepy;
int r_sstepy;
int r_tstepy;
int r_zistepx;
int r_zistepy;
int d_aspancount;
int d_countextrastep;
spanpackage_t *a_spans;
spanpackage_t *d_pedgespanpackage;
static int ystart;
byte *d_pdest;
byte *d_ptex;
short *d_pz;
int d_sfrac;
int d_tfrac;
int d_light;
int d_zi;
int d_ptexextrastep;
int d_sfracextrastep;
int d_tfracextrastep;
int d_lightextrastep;
int d_pdestextrastep;
int d_lightbasestep;
int d_pdestbasestep;
int d_ptexbasestep;
int d_sfracbasestep;
int d_tfracbasestep;
int d_ziextrastep;
int d_zibasestep;
int d_pzextrastep;
int d_pzbasestep;
static adivtab_t adivtab[1024] = {
	ADIV_ROW(-15),
	ADIV_ROW(-14),
	ADIV_ROW(-13),
	ADIV_ROW(-12),
	ADIV_ROW(-11),
	ADIV_ROW(-10),
	ADIV_ROW(-9),
	ADIV_ROW(-8),
	ADIV_ROW(-7),
	ADIV_ROW(-6),
	ADIV_ROW(-5),
	ADIV_ROW(-4),
	ADIV_ROW(-3),
	ADIV_ROW(-2),
	ADIV_ROW(-1),
	ADIV_ROW(0),
	ADIV_ROW(1),
	ADIV_ROW(2),
	ADIV_ROW(3),
	ADIV_ROW(4),
	ADIV_ROW(5),
	ADIV_ROW(6),
	ADIV_ROW(7),
	ADIV_ROW(8),
	ADIV_ROW(9),
	ADIV_ROW(10),
	ADIV_ROW(11),
	ADIV_ROW(12),
	ADIV_ROW(13),
	ADIV_ROW(14),
	ADIV_ROW(15),
	ADIV_ROW(16),
};
byte *skintable[480];
int skinwidth;
byte *skinstart;
void (*polysetdraw)(spanpackage_t *) = D_PolysetDrawSpans8;
extern word *r_palette;
extern colorVec r_icolormix;
float acolormap[1024] = { 0 };

void D_PolysetDraw( void )
{
	spanpackage_t spans[1603];

	a_spans = (spanpackage_t *)(((int)spans + 31) & ~31);
	if ( r_affinetridesc.drawtype )
		D_DrawSubdiv();
	else
		D_DrawNonSubdiv();
}

void D_PolysetDrawFinalVerts( finalvert_t *fv, int numverts )
{
	int i, z;
	short *zbuf;

	for ( i = 0; i < numverts; i++, fv++ )
	{
		if ( fv->v[0] < r_refdef.vrectright && fv->v[1] < r_refdef.vrectbottom )
		{
			z = fv->v[5] >> 16;
			zbuf = &zspantable[fv->v[1]][fv->v[0]];
			if ( z >= *zbuf )
			{
				int pix;
				int32 r, g, b;
				word *pColor;
				int llight;
				unsigned short *lpdest;

				*zbuf = z;
				pix = skintable[fv->v[3] >> 16][fv->v[2] >> 16];
				lpdest = (unsigned short *)(d_viewbuffer + d_scantable[fv->v[1]] + 2 * fv->v[0]);
				pColor = &r_palette[pix * 4];
				llight = fv->v[4] & 0xffff;
				r = r_lut[llight + pColor[0]];
				g = r_lut[llight + pColor[1]];
				b = r_lut[llight + pColor[2]];
				if ( is15bit )
					*lpdest = ((r << 7) & 0x7c00) | ((g << 2) & 0x03e0) | (b >> 3);
				else
					*lpdest = ((r << 8) & 0xf800) | ((g << 3) & 0x07e0) | (b >> 3);
			}
		}
	}
}

void D_DrawSubdiv( void )
{
	mtriangle_t *ptri;
	finalvert_t *pfv, *index0, *index1, *index2;
	int i;
	int lnumtriangles;

	ptri = r_affinetridesc.ptriangles;
	pfv = r_affinetridesc.pfinalverts;
	lnumtriangles = r_affinetridesc.numtriangles;
	for ( i = 0; i < lnumtriangles; i++ )
	{
		index0 = &pfv[ptri[i].vertindex[0]];
		index1 = &pfv[ptri[i].vertindex[1]];
		index2 = &pfv[ptri[i].vertindex[2]];

		if ( (index0->v[1] - index1->v[1]) * (index0->v[0] - index2->v[0])
			- (index0->v[0] - index1->v[0]) * (index0->v[1] - index2->v[1]) >= 0 )
			continue;

		d_pcolormap = (byte *)acolormap + (index0->v[4] & 0xff00);
		if ( ptri[i].facesfront )
			D_PolysetRecursiveTriangle(index0->v, index1->v, index2->v);
		else
		{
			int s0, s1, s2;
			s0 = index0->v[2];
			s1 = index1->v[2];
			s2 = index2->v[2];

			if ( index0->flags & ALIAS_ONSEAM )
				index0->v[2] += r_affinetridesc.seamfixupX16;
			if ( index1->flags & ALIAS_ONSEAM )
				index1->v[2] += r_affinetridesc.seamfixupX16;
			if ( index2->flags & ALIAS_ONSEAM )
				index2->v[2] += r_affinetridesc.seamfixupX16;

			D_PolysetRecursiveTriangle(index0->v, index1->v, index2->v);
			index0->v[2] = s0;
			index1->v[2] = s1;
			index2->v[2] = s2;
		}
	}
}

void D_DrawNonSubdiv( void )
{
	mtriangle_t *ptri;
	finalvert_t *pfv, *index0, *index1, *index2;
	int i;
	int lnumtriangles;

	ptri = r_affinetridesc.ptriangles;
	pfv = r_affinetridesc.pfinalverts;
	lnumtriangles = r_affinetridesc.numtriangles;
	for ( i = 0; i < lnumtriangles; i++, ptri++ )
	{
		index0 = &pfv[ptri->vertindex[0]];
		index1 = &pfv[ptri->vertindex[1]];
		index2 = &pfv[ptri->vertindex[2]];

		d_xdenom = (index0->v[1] - index1->v[1]) * (index0->v[0] - index2->v[0])
			- (index0->v[0] - index1->v[0]) * (index0->v[1] - index2->v[1]);
		if ( d_xdenom >= 0 )
			continue;

		r_p0[0] = index0->v[0];
		r_p0[1] = index0->v[1];
		r_p0[2] = index0->v[2];
		r_p0[3] = index0->v[3];
		r_p0[4] = index0->v[4];
		r_p0[5] = index0->v[5];

		r_p1[0] = index1->v[0];
		r_p1[1] = index1->v[1];
		r_p1[2] = index1->v[2];
		r_p1[3] = index1->v[3];
		r_p1[4] = index1->v[4];
		r_p1[5] = index1->v[5];

		r_p2[0] = index2->v[0];
		r_p2[1] = index2->v[1];
		r_p2[2] = index2->v[2];
		r_p2[3] = index2->v[3];
		r_p2[4] = index2->v[4];
		r_p2[5] = index2->v[5];

		if ( !ptri->facesfront )
		{
			if ( index0->flags & ALIAS_ONSEAM )
				r_p0[2] += r_affinetridesc.seamfixupX16;
			if ( index1->flags & ALIAS_ONSEAM )
				r_p1[2] += r_affinetridesc.seamfixupX16;
			if ( index2->flags & ALIAS_ONSEAM )
				r_p2[2] += r_affinetridesc.seamfixupX16;
		}
		D_PolysetSetEdgeTable();
		D_RasterizeAliasPolySmooth();
	}
}

void D_PolysetRecursiveTriangle( int *lp1, int *lp2, int *lp3 )
{
	int *temp;
	int d;
	int new[6];
	int z;
	short *zbuf;

	d = lp2[0] - lp1[0];
	if ( d < -1 || d > 1 )
		goto split;
	d = lp2[1] - lp1[1];
	if ( d < -1 || d > 1 )
		goto split;

	d = lp3[0] - lp2[0];
	if ( d < -1 || d > 1 )
		goto split2;
	d = lp3[1] - lp2[1];
	if ( d < -1 || d > 1 )
	{
split2:
		temp = lp1;
		lp1 = lp2;
		lp2 = lp3;
		lp3 = temp;
		goto split;
	}

	d = lp1[0] - lp3[0];
	if ( d < -1 || d > 1 )
		goto split3;
	d = lp1[1] - lp3[1];
	if ( d >= -1 && d <= 1 )
		return;

split3:
	temp = lp1;
	lp1 = lp3;
	lp3 = lp2;
	lp2 = temp;

split:
	new[0] = (lp1[0] + lp2[0]) >> 1;
	new[1] = (lp1[1] + lp2[1]) >> 1;
	new[2] = (lp1[2] + lp2[2]) >> 1;
	new[3] = (lp1[3] + lp2[3]) >> 1;
	new[5] = (lp1[5] + lp2[5]) >> 1;

	if ( lp2[1] > lp1[1] )
		goto subdivide;
	if ( lp2[1] == lp1[1] && lp2[0] < lp1[0] )
		goto subdivide;

	z = new[5] >> 16;
	zbuf = &zspantable[new[1]][new[0]];
	if ( z >= *zbuf )
	{
		int pix;
		*zbuf = z;
		pix = d_pcolormap[skintable[new[3] >> 16][new[2] >> 16]];
		// The recursive path uses a byte X offset even for a word store.
		*(word *)(d_viewbuffer + d_scantable[new[1]] + new[0]) = hlRGB(r_palette, pix);
	}

subdivide:
	D_PolysetRecursiveTriangle(lp3, lp1, new);
	D_PolysetRecursiveTriangle(lp3, new, lp2);
}

void D_PolysetUpdateTables( void )
{
	int i;
	byte *s;

	if ( r_affinetridesc.skinwidth != skinwidth || r_affinetridesc.pskin != skinstart )
	{
		skinwidth = r_affinetridesc.skinwidth;
		skinstart = r_affinetridesc.pskin;
		s = skinstart;
		for ( i = 0; i < 480; i++, s += skinwidth )
			skintable[i] = s;
	}
}

void D_PolysetScanLeftEdge( int height )
{
	do
	{
		d_pedgespanpackage->pdest = d_pdest;
		d_pedgespanpackage->pz = d_pz;
		d_pedgespanpackage->count = d_aspancount;
		d_pedgespanpackage->ptex = d_ptex;
		d_pedgespanpackage->sfrac = d_sfrac;
		d_pedgespanpackage->tfrac = d_tfrac;
		d_pedgespanpackage->light = d_light;
		d_pedgespanpackage->zi = d_zi;
		d_pedgespanpackage++;

		errorterm += erroradjustup;
		if ( errorterm >= 0 )
		{
			d_pdest += d_pdestextrastep;
			d_pz += d_pzextrastep;
			d_aspancount += d_countextrastep;
			d_ptex += d_ptexextrastep;
			d_sfrac += d_sfracextrastep;
			d_ptex += d_sfrac >> 16;
			d_sfrac &= 0xffff;
			d_tfrac += d_tfracextrastep;
			if ( d_tfrac & 0x10000 )
			{
				d_ptex += r_affinetridesc.skinwidth;
				d_tfrac &= 0xffff;
			}
			d_light += d_lightextrastep;
			d_zi += d_ziextrastep;
			errorterm -= erroradjustdown;
		}
		else
		{
			d_pdest += d_pdestbasestep;
			d_pz += d_pzbasestep;
			d_aspancount += ubasestep;
			d_ptex += d_ptexbasestep;
			d_sfrac += d_sfracbasestep;
			d_ptex += d_sfrac >> 16;
			d_sfrac &= 0xffff;
			d_tfrac += d_tfracbasestep;
			if ( d_tfrac & 0x10000 )
			{
				d_ptex += r_affinetridesc.skinwidth;
				d_tfrac &= 0xffff;
			}
			d_light += d_lightbasestep;
			d_zi += d_zibasestep;
		}
	} while ( --height );
}

void D_PolysetSetUpForLineScan( fixed8_t startvertu, fixed8_t startvertv, fixed8_t endvertu, fixed8_t endvertv )
{
	double dm, dn;
	int tm, tn;
	adivtab_t *ptemp;

	errorterm = -1;
	tm = endvertu - startvertu;
	tn = endvertv - startvertv;

	if ( tm >= -15 && tm <= 16 && tn >= -15 && tn <= 16 )
	{
		ptemp = (adivtab_t *)&adivtab[((tm + 15) << 5) + (tn + 15)];
		ubasestep = ptemp->quotient;
		erroradjustup = ptemp->remainder;
		erroradjustdown = tn;
	}
	else
	{
		dm = tm;
		dn = tn;
		FloorDivMod(dm, dn, &ubasestep, &erroradjustup);
		erroradjustdown = tn;
	}
}

void D_PolysetCalcGradients( int skinwidth )
{
	float xstepdenominv, ystepdenominv, t0, t1;
	float p01_minus_p21, p11_minus_p21, p00_minus_p20, p10_minus_p20;

	p00_minus_p20 = r_p0[0] - r_p2[0];
	p01_minus_p21 = r_p0[1] - r_p2[1];
	p10_minus_p20 = r_p1[0] - r_p2[0];
	p11_minus_p21 = r_p1[1] - r_p2[1];

	xstepdenominv = 1.0f / d_xdenom;
	ystepdenominv = -xstepdenominv;

	t0 = r_p0[4] - r_p2[4];
	t1 = r_p1[4] - r_p2[4];
	r_lstepx = (int)ceil((t1 * p01_minus_p21 - t0 * p11_minus_p21) * xstepdenominv);
	r_lstepy = (int)ceil((t1 * p00_minus_p20 - t0 * p10_minus_p20) * ystepdenominv);

	t0 = r_p0[2] - r_p2[2];
	t1 = r_p1[2] - r_p2[2];
	r_sstepx = (int)((t1 * p01_minus_p21 - t0 * p11_minus_p21) * xstepdenominv);
	r_sstepy = (int)((t1 * p00_minus_p20 - t0 * p10_minus_p20) * ystepdenominv);

	t0 = r_p0[3] - r_p2[3];
	t1 = r_p1[3] - r_p2[3];
	r_tstepx = (int)((t1 * p01_minus_p21 - t0 * p11_minus_p21) * xstepdenominv);
	r_tstepy = (int)((t1 * p00_minus_p20 - t0 * p10_minus_p20) * ystepdenominv);

	t0 = r_p0[5] - r_p2[5];
	t1 = r_p1[5] - r_p2[5];
	r_zistepx = (int)((t1 * p01_minus_p21 - t0 * p11_minus_p21) * xstepdenominv);
	r_zistepy = (int)((t1 * p00_minus_p20 - t0 * p10_minus_p20) * ystepdenominv);

	a_sstepxfrac = r_sstepx & 0xffff;
	a_tstepxfrac = r_tstepx & 0xffff;
	a_ststepxwhole = (r_sstepx >> 16) + (r_tstepx >> 16) * skinwidth;
}

void D_PolysetDrawHole( spanpackage_t *pspanpackage )
{
	unsigned int llight;
	int lcount;
	unsigned short *lpdest;
	byte *lptex;
	unsigned int lsfrac, ltfrac;
	int lzi;
	short *lpz;

	do
	{
		lcount = d_aspancount - pspanpackage->count;
		errorterm += erroradjustup;
		if ( errorterm >= 0 )
		{
			d_aspancount += d_countextrastep;
			errorterm -= erroradjustdown;
		}
		else
			d_aspancount += ubasestep;

		if ( lcount )
		{
			lpdest = pspanpackage->pdest;
			lptex = pspanpackage->ptex;
			lpz = pspanpackage->pz;
			lsfrac = pspanpackage->sfrac;
			ltfrac = pspanpackage->tfrac;
			llight = pspanpackage->light;
			lzi = pspanpackage->zi;

			do
			{
				if ( (lzi >> 16) >= *lpz )
				{
					unsigned int r, g, b, pix;
					word *pColor;

					pix = *lptex;
					if ( pix != 255 )
					{
						pColor = &r_palette[pix * 4];
						r = *pColor++;
						g = *pColor++;
						b = *pColor++;

						r = r_lut[r_icolormix.r + r];
						g = r_lut[r_icolormix.g + g];
						b = r_lut[r_icolormix.b + b];
						r = r_lut[(llight & 0xff00) + r];
						g = r_lut[(llight & 0xff00) + g];
						b = r_lut[(llight & 0xff00) + b];

						if ( is15bit )
							*lpdest = ((short)(r << 7) & 0x7c00) | ((short)(g << 2) & 0x03e0) | (b >> 3);
						else
							*lpdest = ((short)(r << 8) & 0xf800) | ((short)(g << 3) & 0x07e0) | (b >> 3);
					}
					*lpz = lzi >> 16;
				}
				lpdest++;
				lzi += r_zistepx;
				lpz++;
				llight += r_lstepx;

				lsfrac += a_sstepxfrac;
				lptex += lsfrac >> 16;
				lsfrac &= 0xffff;
				ltfrac += a_tstepxfrac;
				if ( ltfrac & 0xffff0000 )
				{
					lptex += r_affinetridesc.skinwidth;
					ltfrac &= 0xffff;
				}
				lptex += a_ststepxwhole;
			} while ( --lcount );
		}
		pspanpackage++;
	} while ( pspanpackage->count != SPAN_SENTINEL );
}

void D_PolysetDrawSpans8( spanpackage_t *pspanpackage )
{
	unsigned int llight;
	int lcount;
	unsigned short *lpdest;
	byte *lptex;
	unsigned int lsfrac, ltfrac;
	int lzi;
	short *lpz;

	do
	{
		lcount = d_aspancount - pspanpackage->count;
		errorterm += erroradjustup;
		if ( errorterm >= 0 )
		{
			d_aspancount += d_countextrastep;
			errorterm -= erroradjustdown;
		}
		else
			d_aspancount += ubasestep;

		if ( lcount )
		{
			lpdest = pspanpackage->pdest;
			lptex = pspanpackage->ptex;
			lpz = pspanpackage->pz;
			lsfrac = pspanpackage->sfrac;
			ltfrac = pspanpackage->tfrac;
			llight = pspanpackage->light;
			lzi = pspanpackage->zi;

			do
			{
				if ( (lzi >> 16) >= *lpz )
				{
					unsigned int r, g, b, pix;
					word *pColor;

					pix = *lptex;
					pColor = &r_palette[pix * 4];
					r = *pColor++;
					g = *pColor++;
					b = *pColor++;

					r = r_lut[r_icolormix.r + r];
					g = r_lut[r_icolormix.g + g];
					b = r_lut[r_icolormix.b + b];
					r = r_lut[(llight & 0xff00) + r];
					g = r_lut[(llight & 0xff00) + g];
					b = r_lut[(llight & 0xff00) + b];

					if ( is15bit )
						*lpdest = ((short)(r << 7) & 0x7c00) | ((short)(g << 2) & 0x03e0) | (b >> 3);
					else
						*lpdest = ((short)(r << 8) & 0xf800) | ((short)(g << 3) & 0x07e0) | (b >> 3);
					*lpz = lzi >> 16;
				}
				lpdest++;
				lzi += r_zistepx;
				lpz++;
				llight += r_lstepx;

				lsfrac += a_sstepxfrac;
				lptex += lsfrac >> 16;
				lsfrac &= 0xffff;
				ltfrac += a_tstepxfrac;
				if ( ltfrac & 0xffff0000 )
				{
					lptex += r_affinetridesc.skinwidth;
					ltfrac &= 0xffff;
				}
				lptex += a_ststepxwhole;
			} while ( --lcount );
		}
		pspanpackage++;
	} while ( pspanpackage->count != SPAN_SENTINEL );
}

void D_PolysetDrawSpansTrans( spanpackage_t *pspanpackage )
{
	int lcount;
	short *lpdest;
	byte *lptex;
	unsigned int lsfrac, ltfrac;
	int llight;
	int lzi;
	short *lpz;

	do
	{
		lcount = d_aspancount - pspanpackage->count;
		errorterm += erroradjustup;
		if ( errorterm >= 0 )
		{
			d_aspancount += d_countextrastep;
			errorterm -= erroradjustdown;
		}
		else
			d_aspancount += ubasestep;

		if ( lcount )
		{
			lpdest = pspanpackage->pdest;
			lptex = pspanpackage->ptex;
			lpz = pspanpackage->pz;
			lsfrac = pspanpackage->sfrac;
			ltfrac = pspanpackage->tfrac;
			llight = pspanpackage->light;
			lzi = pspanpackage->zi;

			do
			{
				if ( (lzi >> 16) >= *lpz )
				{
					int32 r, g, b, pix;
					word *pColor, newcolor, oldcolor;

					pix = *lptex;
					pColor = &r_palette[pix * 4];
					r = *pColor++;
					g = *pColor++;
					b = *pColor++;
					oldcolor = *lpdest;

					r = r_lut[r_icolormix.r + r];
					g = r_lut[r_icolormix.g + g];
					b = r_lut[r_icolormix.b + b];
					r = r_lut[(llight & 0xff00) + r];
					g = r_lut[(llight & 0xff00) + g];
					b = r_lut[(llight & 0xff00) + b];
					if ( is15bit )
					{
						newcolor = ((short)(r << 7) & 0x7c00) | ((short)(g << 2) & 0x03e0) | (b >> 3);
						r = BLEND_CHANNEL( oldcolor, newcolor, 0x7c00, r_blend );
						g = BLEND_CHANNEL( oldcolor, newcolor, 0x03e0, r_blend );
						b = BLEND_CHANNEL( oldcolor, newcolor, 0x001f, r_blend );

						*lpdest = (r & 0x7c00) | (g & 0x03e0) | (b & 0x001f);
					}
					else
					{
						newcolor = ((short)(r << 8) & 0xf800) | ((short)(g << 3) & 0x07e0) | (b >> 3);
						r = BLEND_CHANNEL( oldcolor, newcolor, 0xf800, r_blend );
						g = BLEND_CHANNEL( oldcolor, newcolor, 0x07e0, r_blend );
						b = BLEND_CHANNEL( oldcolor, newcolor, 0x001f, r_blend );

						*lpdest = (r & 0xf800) | (g & 0x07e0) | (b & 0x001f);
					}
				}
				lpdest++;
				lzi += r_zistepx;
				lpz++;
				llight += r_lstepx;

				lsfrac += a_sstepxfrac;
				lptex += lsfrac >> 16;
				lsfrac &= 0xffff;
				ltfrac += a_tstepxfrac;
				if ( ltfrac & 0xffff0000 )
				{
					lptex += r_affinetridesc.skinwidth;
					ltfrac &= 0xffff;
				}
				lptex += a_ststepxwhole;
			} while ( --lcount );
		}
		pspanpackage++;
	} while ( pspanpackage->count != SPAN_SENTINEL );
}

void D_PolysetDrawSpansTransAdd( spanpackage_t *pspanpackage )
{
	int lcount;
	byte *lpdest;
	byte *lptex;
	unsigned int lsfrac, ltfrac;
	unsigned int llight;
	int lzi;
	short *lpz;

	do
	{
		lcount = d_aspancount - pspanpackage->count;
		errorterm += erroradjustup;
		if ( errorterm >= 0 )
		{
			d_aspancount += d_countextrastep;
			errorterm -= erroradjustdown;
		}
		else
			d_aspancount += ubasestep;

		if ( lcount )
		{
			lpdest = pspanpackage->pdest;
			lptex = pspanpackage->ptex;
			lpz = pspanpackage->pz;
			lsfrac = pspanpackage->sfrac;
			ltfrac = pspanpackage->tfrac;
			llight = pspanpackage->light;
			lzi = pspanpackage->zi;

			if ( is15bit )
			{
				do
				{
					if ( (lzi >> 16) >= *lpz )
					{
						int32 r, g, b, pix;
						word *pColor;
						unsigned int newcolor;
						unsigned int oldcolor = *(short *)lpdest;
						unsigned int deltacolor, carrybits, blendbits, mask;

						const unsigned int highbits = 0x40100200;
						const unsigned int lowbits = 0x80200400;
						const unsigned int redblue = 0x7c1f;
						const unsigned int green = 0x03e0;

						pix = *lptex;
						pColor = &r_palette[pix * 4];
						r = *pColor++;
						g = *pColor++;
						b = *pColor++;

						r = r_lut[r_icolormix.r + r];
						g = r_lut[r_icolormix.g + g];
						b = r_lut[r_icolormix.b + b];
						r = r_lut[(llight & 0xff00) + r];
						g = r_lut[(llight & 0xff00) + g];
						b = r_lut[(llight & 0xff00) + b];

						newcolor = (((uint32)r << 23) + ((uint32)b << 13) + ((uint32)g << 2)) & ((redblue << 16) | green);
						oldcolor = ((oldcolor & redblue) << 16) | (oldcolor & green);

						carrybits = 0;
						blendbits = r_blend & ~15;

						if ( blendbits >= 240 )
						{
							oldcolor += newcolor;
							carrybits = oldcolor & lowbits;
						}
						else
						{
							deltacolor = newcolor >> 1;
							mask = 256;
							do
							{
								mask >>= 1;
								deltacolor &= ~highbits;
								oldcolor &= ~lowbits;
								if ( blendbits & mask )
								{
									blendbits ^= mask;
									oldcolor += deltacolor;
									carrybits |= oldcolor & lowbits;
								}
								deltacolor >>= 1;
							}
							while ( blendbits );
						}

						if ( carrybits )
						{
							oldcolor |= lowbits - (carrybits >> 5);
						}
						*(short *)lpdest = ((oldcolor >> 16) & redblue) | (oldcolor & green);
					}
					lpdest += 2;
					lzi += r_zistepx;
					lpz++;
					llight += r_lstepx;

					lsfrac += a_sstepxfrac;
					lptex += lsfrac >> 16;
					lsfrac &= 0xffff;
					ltfrac += a_tstepxfrac;
					if ( ltfrac & 0xffff0000 )
					{
						lptex += r_affinetridesc.skinwidth;
						ltfrac &= 0xffff;
					}
					lptex += a_ststepxwhole;
				} while ( --lcount );
			}
			else
			{
				do
				{
					if ( (lzi >> 16) >= *lpz )
					{
						int32 r, g, b, pix;
						word *pColor;
						unsigned int newcolor;
						unsigned int oldcolor = *(short *)lpdest, prevcolor;
						unsigned int deltacolor, carrybits, blendbits, mask;

						const unsigned int highbits = 0x80100400;
						const unsigned int lowbits = 0x00200800;
						const unsigned int redblue = 0xf81f;
						const unsigned int green = 0x07e0;

						pix = *lptex;
						pColor = &r_palette[pix * 4];
						r = *pColor++;
						g = *pColor++;
						b = *pColor++;

						r = r_lut[r_icolormix.r + r];
						g = r_lut[r_icolormix.g + g];
						b = r_lut[r_icolormix.b + b];
						r = r_lut[(llight & 0xff00) + r];
						g = r_lut[(llight & 0xff00) + g];
						b = r_lut[(llight & 0xff00) + b];

						newcolor = (((uint32)r << 24) + ((uint32)b << 13) + ((uint32)g << 3)) & ((redblue << 16) | green);
						oldcolor = ((oldcolor & redblue) << 16) | (oldcolor & green);

						carrybits = 0;
						blendbits = r_blend & ~15;

						if ( blendbits >= 240 )
						{
							prevcolor = oldcolor;
							oldcolor += newcolor;
							carrybits = oldcolor & lowbits;
							if ( oldcolor < prevcolor )
								carrybits |= 1;
						}
						else
						{
							deltacolor = newcolor >> 1;
							mask = 256;
							do
							{
								mask >>= 1;
								deltacolor &= ~highbits;
								oldcolor &= ~lowbits;
								if ( blendbits & mask )
								{
									blendbits ^= mask;
									prevcolor = oldcolor;
									oldcolor += deltacolor;
									carrybits |= oldcolor & lowbits;
									if ( oldcolor < prevcolor )
										carrybits |= 1;
								}
								deltacolor >>= 1;
							}
							while ( blendbits );
						}

						if ( carrybits )
						{
							carrybits = __rord( carrybits, 1 );
							oldcolor |= ((carrybits | (lowbits >> 1)) - (carrybits >> 5)) << 1;
						}
						*(short *)lpdest = ((oldcolor >> 16) & redblue) | (oldcolor & green);
					}
					lpdest += 2;
					lzi += r_zistepx;
					lpz++;
					llight += r_lstepx;

					lsfrac += a_sstepxfrac;
					lptex += lsfrac >> 16;
					lsfrac &= 0xffff;
					ltfrac += a_tstepxfrac;
					if ( ltfrac & 0xffff0000 )
					{
						lptex += r_affinetridesc.skinwidth;
						ltfrac &= 0xffff;
					}
					lptex += a_ststepxwhole;
				} while ( --lcount );
			}
		}
		pspanpackage++;
	} while ( pspanpackage->count != SPAN_SENTINEL );
}

void D_PolysetFillSpans8( spanpackage_t *pspanpackage )
{
	int color;

	color = d_aflatcolor++;
	for ( ;; )
	{
		int lcount;
		byte *lpdest;

		lcount = pspanpackage->count;
		if ( lcount == -1 )
			break;
		if ( lcount )
		{
			lpdest = pspanpackage->pdest;
			do
			{
				*lpdest++ = color;
			} while ( --lcount );
		}
		pspanpackage++;
	}
}

void D_RasterizeAliasPolySmooth( void )
{
	int initialleftheight, initialrightheight;
	int *plefttop, *prighttop, *pleftbottom, *prightbottom;
	int working_lstepx, originalcount;

	plefttop = pedgetable->pleftedgevert0;
	prighttop = pedgetable->prightedgevert0;
	pleftbottom = pedgetable->pleftedgevert1;
	prightbottom = pedgetable->prightedgevert1;

	initialleftheight = pleftbottom[1] - plefttop[1];
	initialrightheight = prightbottom[1] - prighttop[1];

	D_PolysetCalcGradients(r_affinetridesc.skinwidth);
	d_pedgespanpackage = a_spans;
	ystart = plefttop[1];
	d_aspancount = plefttop[0] - prighttop[0];

	d_ptex = (byte *)r_affinetridesc.pskin + (plefttop[2] >> 16) +
		(plefttop[3] >> 16) * r_affinetridesc.skinwidth;
	d_sfrac = plefttop[2] & 0xffff;
	d_tfrac = plefttop[3] & 0xffff;
	d_light = plefttop[4];
	d_zi = plefttop[5];
	d_pdest = d_viewbuffer + plefttop[1] * screenwidth + plefttop[0] * 2;
	d_pz = zspantable[plefttop[1]] + plefttop[0];

	if ( initialleftheight == 1 )
	{
		d_pedgespanpackage->pdest = d_pdest;
		d_pedgespanpackage->pz = d_pz;
		d_pedgespanpackage->count = d_aspancount;
		d_pedgespanpackage->ptex = d_ptex;
		d_pedgespanpackage->sfrac = d_sfrac;
		d_pedgespanpackage->tfrac = d_tfrac;
		d_pedgespanpackage->light = d_light;
		d_pedgespanpackage->zi = d_zi;
		d_pedgespanpackage++;
	}
	else
	{
		D_PolysetSetUpForLineScan(plefttop[0], plefttop[1], pleftbottom[0], pleftbottom[1]);

		d_pzbasestep = d_zwidth + ubasestep;
		d_pzextrastep = d_pzbasestep + 1;
		d_pdestbasestep = screenwidth + ubasestep * 2;
		d_pdestextrastep = d_pdestbasestep + 2;

		if ( ubasestep < 0 )
			working_lstepx = r_lstepx ? r_lstepx - 1 : 0;
		else
			working_lstepx = r_lstepx;

		// Inferred repeated check. Only a nonzero leftward step has the bias.
		if ( working_lstepx != r_lstepx )
			working_lstepx = r_lstepx - 1;

		d_countextrastep = ubasestep + 1;
		d_ptexbasestep = ((r_sstepy + r_sstepx * ubasestep) >> 16) +
			((r_tstepy + r_tstepx * ubasestep) >> 16) * r_affinetridesc.skinwidth;
		d_sfracbasestep = (r_sstepy + r_sstepx * ubasestep) & 0xffff;
		d_tfracbasestep = (r_tstepy + r_tstepx * ubasestep) & 0xffff;
		d_lightbasestep = r_lstepy + working_lstepx * ubasestep;
		d_zibasestep = r_zistepy + r_zistepx * ubasestep;

		d_ptexextrastep = ((r_sstepy + r_sstepx * d_countextrastep) >> 16) +
			((r_tstepy + r_tstepx * d_countextrastep) >> 16) * r_affinetridesc.skinwidth;
		d_sfracextrastep = (r_sstepy + r_sstepx * d_countextrastep) & 0xffff;
		d_tfracextrastep = (r_tstepy + r_tstepx * d_countextrastep) & 0xffff;
		d_lightextrastep = d_lightbasestep + working_lstepx;
		d_ziextrastep = d_zibasestep + r_zistepx;

		D_PolysetScanLeftEdge(initialleftheight);
	}

	if ( pedgetable->numleftedges == 2 )
	{
		int height;

		plefttop = pleftbottom;
		pleftbottom = pedgetable->pleftedgevert2;
		height = pleftbottom[1] - plefttop[1];
		ystart = plefttop[1];
		d_aspancount = plefttop[0] - prighttop[0];

		d_ptex = (byte *)r_affinetridesc.pskin + (plefttop[2] >> 16) +
			(plefttop[3] >> 16) * r_affinetridesc.skinwidth;
		d_sfrac = 0;
		d_tfrac = 0;
		d_light = plefttop[4];
		d_zi = plefttop[5];
		d_pdest = d_viewbuffer + plefttop[1] * screenwidth + plefttop[0] * 2;
		d_pz = zspantable[plefttop[1]] + plefttop[0];

		if ( height == 1 )
		{
			d_pedgespanpackage->pdest = d_pdest;
			d_pedgespanpackage->pz = d_pz;
			d_pedgespanpackage->count = d_aspancount;
			d_pedgespanpackage->ptex = d_ptex;
			d_pedgespanpackage->sfrac = d_sfrac;
			d_pedgespanpackage->tfrac = d_tfrac;
			d_pedgespanpackage->light = d_light;
			d_pedgespanpackage->zi = d_zi;
		}
		else
		{
			D_PolysetSetUpForLineScan(plefttop[0], plefttop[1], pleftbottom[0], pleftbottom[1]);

			d_pdestbasestep = screenwidth + ubasestep * 2;
			d_pdestextrastep = d_pdestbasestep + 2;
			d_pzbasestep = d_zwidth + ubasestep;
			d_pzextrastep = d_pzbasestep + 1;

			if ( ubasestep < 0 )
				working_lstepx = r_lstepx ? r_lstepx - 1 : 0;
			else
				working_lstepx = r_lstepx;

			// Inferred repeated check. Only a nonzero leftward step has the bias.
			if ( working_lstepx != r_lstepx )
				working_lstepx = r_lstepx - 1;

			d_countextrastep = ubasestep + 1;
			d_ptexbasestep = ((r_sstepy + r_sstepx * ubasestep) >> 16) +
				((r_tstepy + r_tstepx * ubasestep) >> 16) * r_affinetridesc.skinwidth;
			d_sfracbasestep = (r_sstepy + r_sstepx * ubasestep) & 0xffff;
			d_tfracbasestep = (r_tstepy + r_tstepx * ubasestep) & 0xffff;
			d_lightbasestep = r_lstepy + working_lstepx * ubasestep;
			d_zibasestep = r_zistepy + r_zistepx * ubasestep;

			d_ptexextrastep = ((r_sstepy + r_sstepx * d_countextrastep) >> 16) +
				((r_tstepy + r_tstepx * d_countextrastep) >> 16) * r_affinetridesc.skinwidth;
			d_sfracextrastep = (r_sstepy + r_sstepx * d_countextrastep) & 0xffff;
			d_tfracextrastep = (r_tstepy + r_tstepx * d_countextrastep) & 0xffff;
			d_lightextrastep = d_lightbasestep + working_lstepx;
			d_ziextrastep = d_zibasestep + r_zistepx;

			D_PolysetScanLeftEdge(height);
		}
	}

	d_pedgespanpackage = a_spans;
	D_PolysetSetUpForLineScan(prighttop[0], prighttop[1], prightbottom[0], prightbottom[1]);
	d_aspancount = 0;
	d_countextrastep = ubasestep + 1;
	originalcount = a_spans[initialrightheight].count;
	a_spans[initialrightheight].count = SPAN_SENTINEL;
	polysetdraw(a_spans);

	if ( pedgetable->numrightedges == 2 )
	{
		int height;
		spanpackage_t *pstart;

		pstart = &a_spans[initialrightheight];
		pstart->count = originalcount;
		d_aspancount = prightbottom[0] - prighttop[0];
		prighttop = prightbottom;
		prightbottom = pedgetable->prightedgevert2;
		height = prightbottom[1] - prighttop[1];

		D_PolysetSetUpForLineScan(prighttop[0], prighttop[1], prightbottom[0], prightbottom[1]);
		d_countextrastep = ubasestep + 1;
		a_spans[initialrightheight + height].count = SPAN_SENTINEL;
		polysetdraw(pstart);
	}
}

void D_PolysetSetEdgeTable( void )
{
	int edgetableindex;

	edgetableindex = 0;
	if ( r_p0[1] >= r_p1[1] )
	{
		if ( r_p0[1] == r_p1[1] )
		{
			if ( r_p0[1] < r_p2[1] )
				pedgetable = &edgetables[2];
			else
				pedgetable = &edgetables[5];
			return;
		}
		edgetableindex = 1;
	}

	if ( r_p0[1] == r_p2[1] )
	{
		if ( edgetableindex )
			pedgetable = &edgetables[8];
		else
			pedgetable = &edgetables[9];
		return;
	}
	if ( r_p1[1] == r_p2[1] )
	{
		if ( edgetableindex )
			pedgetable = &edgetables[10];
		else
			pedgetable = &edgetables[11];
		return;
	}
	if ( r_p0[1] > r_p2[1] )
		edgetableindex += 2;
	if ( r_p1[1] > r_p2[1] )
		edgetableindex += 4;
	pedgetable = &edgetables[edgetableindex];
}
