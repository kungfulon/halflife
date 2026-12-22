#ifdef SW_ENGINE
#define HL_ENGINE_CORE_ONLY
#elif defined( HW_ENGINE )
#define HL_BSP_COLLISION_ONLY
#endif

#include "engine_common.h"
#include "engine_files.h"
#include "conprint.h"
#include "mem.h"
#include "server.h"
#include "cmodel.h"
#include "world.h"
#include "sys.h"
#include "cmd.h"
#include "sv_proto.h"

#if !defined(HW_ENGINE) || defined(SW_ENGINE)
extern void SW_Mod_Init( void );
#endif
static byte *gPAS;
static byte *gPVS;
static int gPVSRowBytes;
static byte mod_novis[1024];

void CM_DecompressPVS( byte *in, byte *decompressed, int byteCount );

void Mod_Init( void )
{
#if !defined(HW_ENGINE) || defined(SW_ENGINE)
	SW_Mod_Init();
#endif
	Q_memset( mod_novis, 255, sizeof(mod_novis) );
}

byte *Mod_DecompressVis( byte *in, model_t *model )
{
	static byte decompressed[1024];
	int row;

	row = (model->numleafs + 7) >> 3;
	if ( !in )
		return mod_novis;
	CM_DecompressPVS( in, decompressed, row );
	return decompressed;
}

byte *Mod_LeafPVS( mleaf_t *leaf, model_t *model )
{

	if ( leaf == model->leafs )
		return mod_novis;
	if ( gPVS )
	{
		int leafnum = leaf - model->leafs;
		return CM_LeafPVS( leafnum );
	}
	return Mod_DecompressVis( leaf->compressed_vis, model );
}

void CM_DecompressPVS( byte *in, byte *decompressed, int byteCount )
{
	int c;
	byte *out;

	if ( !in )
	{
		Q_memcpy( decompressed, mod_novis, byteCount );
		return;
	}

	out = decompressed;
	decompressed += byteCount;
	do
	{
		if ( *in )
		{
			*out++ = *in++;
			continue;
		}

		c = in[1];
		in += 2;
		while ( c )
		{
			*out++ = 0;
			c--;
		}
	} while ( out < decompressed );
}

byte *CM_LeafPVS( int leafnum )
{
	if ( !gPVS )
		return mod_novis;
	return gPVS + leafnum * gPVSRowBytes;
}

byte *CM_LeafPAS( int leafnum )
{
	if ( !gPAS )
		return mod_novis;
	return gPAS + leafnum * gPVSRowBytes;
}

void CM_FreePAS( void )
{
	if ( gPAS )
		Mem_Free( gPAS );
	if ( gPVS )
		Mem_Free( gPVS );

	gPAS = NULL;
	gPVS = NULL;
}

void CM_CalcPAS( model_t *pModel )
{
	int rowwords, actualRowBytes;
	int i, j, k, l, index, num, bitbyte;
	unsigned int *dest, *src;
	byte *scan;
	int count, vcount;

	Con_DPrintf( "Building PAS...\n" );
	CM_FreePAS();

	num = pModel->numleafs + 1;
	actualRowBytes = (pModel->numleafs + 7) >> 3;
	gPVSRowBytes = (actualRowBytes + 3) & ~3;
	rowwords = gPVSRowBytes >> 2;

	gPVS = (byte *)Mem_Calloc( gPVSRowBytes, num );
	vcount = 0;
	for ( i = 0, scan = gPVS; i < num; i++, scan += gPVSRowBytes )
	{
		CM_DecompressPVS( pModel->leafs[i].compressed_vis, scan, actualRowBytes );

		if ( !i )
			continue;

		for ( j = 0; j < num; j++ )
			if ( scan[j >> 3] & (1 << (j & 7)) )
				vcount++;
	}

	gPAS = (byte *)Mem_Calloc( gPVSRowBytes, num );
	count = 0;
	for ( i = 0, scan = gPVS, dest = (unsigned int *)gPAS;
		i < num; i++, scan += gPVSRowBytes, dest += rowwords )
	{
		Q_memcpy( dest, scan, gPVSRowBytes );
		for ( j = 0; j < gPVSRowBytes; j++ )
		{
			bitbyte = scan[j];
			if ( !bitbyte )
				continue;
			for ( k = 0; k < 8; k++ )
			{
				if ( !(bitbyte & (1 << k)) )
					continue;
				// Bit zero refers to leaf one. Leaf zero is solid.
				index = (j << 3) + k + 1;
				if ( index >= num || index <= 0 )
					continue;
				src = (unsigned int *)(gPVS + index * gPVSRowBytes);
				for ( l = 0; l < rowwords; l++ )
					dest[l] |= src[l];
			}
		}

		if ( !i )
			continue;

		for ( j = 0; j < num; j++ )
			if ( ((byte *)dest)[j >> 3] & (1 << (j & 7)) )
				count++;
	}

	Con_DPrintf( "Average leaves visible / audible / total: %i / %i / %i\n", vcount / num, count / num, num );
}

qboolean CM_HeadnodeVisible( mnode_t *node, byte *visbits, int *first_visible_leafnum )
{
	int leafnum;
	mleaf_t *leaf;

	if ( !node || node->contents == CONTENTS_SOLID )
		return false;
	if ( node->contents < 0 )
	{
		leaf = (mleaf_t *)node;
		leafnum = leaf - sv.worldmodel->leafs - 1;
		if ( !(visbits[leafnum >> 3] & (1 << (leafnum & 7))) )
			return false;
		if ( first_visible_leafnum )
			*first_visible_leafnum = leafnum;
		return true;
	}

	if ( CM_HeadnodeVisible( node->children[0], visbits, first_visible_leafnum ) )
		return true;
	return CM_HeadnodeVisible( node->children[1], visbits, first_visible_leafnum );
}
