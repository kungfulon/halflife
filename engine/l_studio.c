#include "quakedef.h"

#if defined(HW_ENGINE) && !defined(SW_ENGINE)
#include "GLQUAKE.H"
#endif

#define STUDIO_VERSION 10

int giTextureSize = 0;

void Mod_LoadStudioModel( model_t *mod, void *buffer )
{
	int i;
	byte *pin, *pout;
#if !defined(HW_ENGINE) || defined(SW_ENGINE)
	byte *pindata, *poutdata;
#endif
	studiohdr_t *phdr;
	mstudiotexture_t *ptexture;
	int total, version;

	pin = buffer;
	phdr = (studiohdr_t *)pin;
	version = LittleLong( phdr->version );
	if ( version != STUDIO_VERSION )
	{
		Q_memset( phdr, 0, sizeof( *phdr ) );
		Q_strcpy( phdr->name, "bogus" );
		phdr->length = sizeof( *phdr );
		phdr->texturedataindex = sizeof( *phdr );
	}

	mod->type = mod_studio;
	mod->flags = phdr->flags;
#if defined(HW_ENGINE) && !defined(SW_ENGINE)
	total = phdr->length;
	if ( phdr->textureindex )
		total = phdr->texturedataindex;
#else
	// The cached texture palettes use four shorts per color instead of three bytes.
	total = phdr->length + phdr->numtextures * 256 * ( 4 * sizeof( short ) - 3 );
#endif
	Cache_Alloc( &mod->cache, total, mod->name );
	pout = mod->cache.data;
	if ( !pout )
		return;

#if defined(HW_ENGINE) && !defined(SW_ENGINE)
	if ( phdr->textureindex && phdr->numtextures > 0 )
	{
		for ( i = 0, ptexture = (mstudiotexture_t *)(pin + phdr->textureindex); i < phdr->numtextures; i++, ptexture++ )
		{
			char name[256];
			qboolean mipmap;
			byte *pal;

			pal = pin + ptexture->index + ptexture->width * ptexture->height;
			snprintf( name, sizeof( name ), "%s%s", mod->name, ptexture->name );
			mipmap = !(ptexture->flags & STUDIO_NF_NOMIPS);
			if ( ptexture->flags & STUDIO_NF_MASKED )
				ptexture->index = GL_LoadTexture( name, GLT_STUDIO, ptexture->width, ptexture->height,
					pin + ptexture->index, mipmap, 1, pal );
			else
				ptexture->index = GL_LoadTexture( name, GLT_STUDIO, ptexture->width, ptexture->height,
					pin + ptexture->index, mipmap, 0, pal );
		}
	}
	Q_memcpy( pout, pin, total );
#else
	ptexture = (mstudiotexture_t *)( pout + phdr->textureindex );
	if ( !phdr->textureindex )
	{
		Q_memcpy( pout, pin, phdr->length );
		return;
	}

	Q_memcpy( pout, pin, phdr->texturedataindex );
	pindata = pin + phdr->texturedataindex;
	poutdata = pout + phdr->texturedataindex;

	for ( i = 0; i < phdr->numtextures; ++i, ++ptexture )
	{
		int j;
		ptexture->index = poutdata - pout;
		j = ptexture->width * ptexture->height;
		Q_memcpy( poutdata, pindata, j );
		poutdata += j;
		pindata += j;
		for ( j = 0; j < 256; ++j )
		{
			((unsigned short *)poutdata)[0] = texgammatable[*pindata++];
			((unsigned short *)poutdata)[1] = texgammatable[*pindata++];
			((unsigned short *)poutdata)[2] = texgammatable[*pindata++];
			((unsigned short *)poutdata)[3] = 0;
			poutdata += 8;
		}
	}
#endif
}
