#include "quakedef.h"
#include "d_iface.h"
#include "vid.h"
#include "particledef.h"

#define PARTICLE_Z_CLIP 8



void D_EndParticles( void )
{
}

void D_StartParticles( void )
{
}

void D_DrawParticle( particle_t *pparticle )
{
	vec3_t local, transformed;
	float zi;
	byte *pdest;
	short *pz, color;
	int i, izi, pix, count, u, v;

	VectorSubtract( pparticle->org, r_origin, local );
	transformed[0] = DotProduct( local, r_pright );
	transformed[1] = DotProduct( local, r_pup );
	transformed[2] = DotProduct( local, r_ppn );

	if ( transformed[2] < PARTICLE_Z_CLIP )
		return;

	zi = 1.0 / transformed[2];
	u = (int)(xcenter + zi * transformed[0] + 0.5);
	v = (int)(ycenter - zi * transformed[1] + 0.5);

	if ( pparticle->type == pt_vox_slowgrav || pparticle->type == pt_vox_grav )
	{
		if ( v > d_vrectbottom_vox || u > d_vrectright_vox ||
			 v < d_vrecty || u < d_vrectx )
			return;
	}
	else
	{
		if ( v > d_vrectbottom_particle || u > d_vrectright_particle ||
			 v < d_vrecty || u < d_vrectx )
			return;
	}

	color = pparticle->packedColor;
	pz = zspantable[v] + u;
	pdest = d_viewbuffer + d_scantable[v] + u * 2;
	izi = (int)(zi * 0x8000);

	pix = izi >> d_pix_shift;

	if ( pparticle->type == pt_vox_slowgrav || pparticle->type == pt_vox_grav )
	{
		if ( pix < d_vox_min )
			pix = d_vox_min;
		else if ( pix > d_vox_max )
			pix = d_vox_max;
	}
	else
	{
		if ( pix < d_pix_min )
			pix = d_pix_min;
		else if ( pix > d_pix_max )
			pix = d_pix_max;
	}

	switch ( pix )
	{
	case 1:
		count = pix << d_y_aspect_shift;
		for ( ; count; count--, pz += d_zwidth, pdest += screenwidth )
		{
			if ( pz[0] <= izi )
			{
				pz[0] = izi;
				((short *)pdest)[0] = color;
			}
		}
		break;

	case 2:
		count = pix << d_y_aspect_shift;
		for ( ; count; count--, pz += d_zwidth, pdest += screenwidth )
		{
			if ( pz[0] <= izi )
			{
				pz[0] = izi;
				((short *)pdest)[0] = color;
			}
			if ( pz[1] <= izi )
			{
				pz[1] = izi;
				((short *)pdest)[1] = color;
			}
		}
		break;

	case 3:
		count = pix << d_y_aspect_shift;
		for ( ; count; count--, pz += d_zwidth, pdest += screenwidth )
		{
			if ( pz[0] <= izi )
			{
				pz[0] = izi;
				((short *)pdest)[0] = color;
			}
			if ( pz[1] <= izi )
			{
				pz[1] = izi;
				((short *)pdest)[1] = color;
			}
			if ( pz[2] <= izi )
			{
				pz[2] = izi;
				((short *)pdest)[2] = color;
			}
		}
		break;

	case 4:
		count = pix << d_y_aspect_shift;
		for ( ; count; count--, pz += d_zwidth, pdest += screenwidth )
		{
			if ( pz[0] <= izi )
			{
				pz[0] = izi;
				((short *)pdest)[0] = color;
			}
			if ( pz[1] <= izi )
			{
				pz[1] = izi;
				((short *)pdest)[1] = color;
			}
			if ( pz[2] <= izi )
			{
				pz[2] = izi;
				((short *)pdest)[2] = color;
			}
			if ( pz[3] <= izi )
			{
				pz[3] = izi;
				((short *)pdest)[3] = color;
			}
		}
		break;

	default:
		count = pix << d_y_aspect_shift;
		for ( ; count; count--, pz += d_zwidth, pdest += screenwidth )
		{
			for ( i = 0; i < pix; i++ )
			{
				if ( pz[i] <= izi )
				{
					pz[i] = izi;
					((short *)pdest)[i] = color;
				}
			}
		}
		break;
	}
}
