#include "quakedef.h"
#include "pmovedbg.h"

void CL_Particle( vec_t *origin, int color, float life, int zpos, int zvel );

static int PM_boxpnt[6][4] =
{
	{ 0, 4, 6, 2 },
	{ 0, 1, 5, 4 },
	{ 0, 2, 3, 1 },
	{ 7, 5, 1, 3 },
	{ 7, 3, 2, 6 },
	{ 7, 6, 4, 5 },
};

void PM_ParticleLine( vec_t *start, vec_t *end, int pcolor, float life, float vert )
{
	float linestep = 2.0f;
	float curdist;
	float len;
	vec3_t curpos;
	vec3_t diff;
	int i;

	VectorSubtract(end, start, diff);

	len = VectorNormalize(diff);

	curdist = 0;
	while (curdist <= len)
	{
		for (i = 0; i < 3; i++)
			curpos[i] = start[i] + curdist * diff[i];

		CL_Particle( curpos, pcolor, life, 0, vert);
		curdist += linestep;
	}
}

void PM_DrawRectangle( vec_t *tl, vec_t *bl, vec_t *tr, vec_t *br, int pcolor, float life )
{
	PM_ParticleLine(tl, bl, pcolor, life, 0);
	PM_ParticleLine(bl, br, pcolor, life, 0);
	PM_ParticleLine(br, tr, pcolor, life, 0);
	PM_ParticleLine(tr, tl, pcolor, life, 0);
}

void PM_DrawBBox( vec_t *mins, vec_t *maxs, vec_t *origin, int pcolor, float life )
{
	int j;

	vec3_t tmp;
	vec3_t p[8];
	float gap = 0.0f;

	for (j = 0; j < 8; j++)
	{
		tmp[0] = (j & 1) ? mins[0] - gap : maxs[0] + gap;
		tmp[1] = (j & 2) ? mins[1] - gap : maxs[1] + gap ;
		tmp[2] = (j & 4) ? mins[2] - gap : maxs[2] + gap ;

		VectorAdd(tmp, origin, tmp);
		VectorCopy(tmp, p[j]);
	}

	for (j = 0; j < 6; j++)
	{
		PM_DrawRectangle(
			p[PM_boxpnt[j][1]],
			p[PM_boxpnt[j][0]],
			p[PM_boxpnt[j][2]],
			p[PM_boxpnt[j][3]],
			pcolor, life);
	}
}
