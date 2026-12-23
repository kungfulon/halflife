#include "quakedef.h"
#include "../common/stricmp.h"

#define ZONEID 0x1d4a11
#define MINFRAGMENT 64

typedef struct memblock_s
{
	int size;
	int tag;
	int id;
	struct memblock_s *next, *prev;
	int pad;
} memblock_t;

typedef struct
{
	int size;
	memblock_t blocklist;
	memblock_t *rover;
} memzone_t;

extern cvar_t sv_cheats;
cvar_t mem_dbgfile = { "mem_dbgfile", ".\\mem.txt" };
memzone_t *mainzone;

void *Z_TagMalloc( int size, int tag );
void Cache_Init( void );
void Cache_FreeLow( int new_low_hunk );
void Cache_FreeHigh( int new_high_hunk );
void Hunk_FreeToHighMark( int mark );
char *CommatizeNumber( int num, char *pout );

void Z_ClearZone( memzone_t *zone, int size )
{
	memblock_t *block = (memblock_t *)( zone + 1 );

	zone->blocklist.next = zone->blocklist.prev = block;
	zone->rover = block;
	zone->blocklist.tag = 1;
	zone->blocklist.id = 0;
	zone->blocklist.size = 0;

	block->prev = block->next = &zone->blocklist;
	block->tag = 0;
	block->id = ZONEID;
	block->size = size - sizeof( memzone_t );
}

void Z_Free( void *ptr )
{
	memblock_t *block, *other;

	if ( !ptr )
		Sys_Error( "Z_Free: NULL pointer" );
	block = (memblock_t *)ptr - 1;
	if ( block->id != ZONEID )
		Sys_Error( "Z_Free: freed a pointer without ZONEID" );
	if ( !block->tag )
		Sys_Error( "Z_Free: freed a freed pointer" );

	block->tag = 0;
	other = block->prev;
	if ( !other->tag )
	{
		other->size += block->size;
		other->next = block->next;
		other->next->prev = other;
		if ( block == mainzone->rover )
			mainzone->rover = other;
		block = other;
	}

	other = block->next;
	if ( !other->tag )
	{
		block->size += other->size;
		block->next = other->next;
		block->next->prev = block;
		if ( other == mainzone->rover )
			mainzone->rover = block;
	}
}

void *Z_Malloc( int size )
{
	void *buf = Z_TagMalloc( size, 1 );
	if ( !buf )
		Sys_Error( "Z_Malloc: failed on allocation of %i bytes", size );
	Q_memset( buf, 0, size );
	return buf;
}

void *Z_TagMalloc( int size, int tag )
{
	int extra;
	memblock_t *start, *rover, *newmem, *base;

	if ( !tag )
		Sys_Error( "Z_TagMalloc: tried to use a 0 tag" );
	size += sizeof( memblock_t ) + sizeof( int );
	size = ( size + 7 ) & ~7;

	base = rover = mainzone->rover;
	start = base->prev;
	do
	{
		if ( rover == start )
			return NULL;
		if ( rover->tag )
			base = rover = rover->next;
		else
			rover = rover->next;
	} while ( base->tag || base->size < size );

	extra = base->size - size;
	if ( extra > MINFRAGMENT )
	{
		newmem = (memblock_t *)( (byte *)base + size );
		newmem->size = extra;
		newmem->tag = 0;
		newmem->prev = base;
		newmem->id = ZONEID;
		newmem->next = base->next;
		newmem->next->prev = newmem;
		base->next = newmem;
		base->size = size;
	}

	base->tag = tag;
	mainzone->rover = base->next;
	base->id = ZONEID;
	*(int *)( (byte *)base + base->size - sizeof( int ) ) = ZONEID;
	return base + 1;
}

void Z_Print( memzone_t *zone )
{
	memblock_t *block;
	Con_Printf( "zone size: %i  location: %p\n", mainzone->size, mainzone );
	for ( block = zone->blocklist.next; ; block = block->next )
	{
		Con_Printf( "block:%p    size:%7i    tag:%3i\n", block, block->size, block->tag );
		if ( block->next == &zone->blocklist )
			break;
		if ( (byte *)block + block->size != (byte *)block->next )
			Con_Printf( "ERROR: block size does not touch the next block\n" );
		if ( block->next->prev != block )
			Con_Printf( "ERROR: next block doesn't have proper back link\n" );
		if ( !block->tag && !block->next->tag )
			Con_Printf( "ERROR: two consecutive free blocks\n" );
	}
}

void Z_CheckHeap( void )
{
	memblock_t *block;
	for ( block = mainzone->blocklist.next; ; block = block->next )
	{
		if ( block->next == &mainzone->blocklist )
			break;
		if ( (byte *)block + block->size != (byte *)block->next )
			Sys_Error( "Z_CheckHeap: block size does not touch the next block\n" );
		if ( block->next->prev != block )
			Sys_Error( "Z_CheckHeap: next block doesn't have proper back link\n" );
		if ( !block->tag && !block->next->tag )
			Sys_Error( "Z_CheckHeap: two consecutive free blocks\n" );
	}
}

#define HUNK_SENTINAL 0x1df001ed

typedef struct
{
	int sentinal;
	int size;
	char name[64];
} hunk_t;

byte *hunk_base;
int hunk_size;
int hunk_low_used;
int hunk_high_used;
qboolean hunk_tempactive;
int hunk_tempmark;

void Hunk_Check( void )
{
	hunk_t *h;
	for ( h = (hunk_t *)hunk_base; (byte *)h != hunk_base + hunk_low_used; h = (hunk_t *)( (byte *)h + h->size ) )
	{
		if ( h->sentinal != HUNK_SENTINAL )
			Sys_Error( "Hunk_Check: trahsed sentinal" );
		if ( h->size < 16 || (byte *)h + h->size - hunk_base > hunk_size )
			Sys_Error( "Hunk_Check: bad size" );
	}
}

void Hunk_Print( qboolean all )
{
	hunk_t *h, *next, *endlow, *starthigh, *endhigh;
	int count, sum, totalblocks;
	char name[65];
	FILE *file;
	char commabuf[50];

	name[64] = 0;
	count = sum = totalblocks = 0;
	file = FS_Open( mem_dbgfile.string, "a" );
	if ( !file )
		return;

	h = (hunk_t *)hunk_base;
	endlow = (hunk_t *)( hunk_base + hunk_low_used );
	starthigh = (hunk_t *)( hunk_base + hunk_size - hunk_high_used );
	endhigh = (hunk_t *)( hunk_base + hunk_size );

	FS_FPrintf( file, "          :%16.16s total hunk size\n", CommatizeNumber( hunk_size, commabuf ) );
	FS_FPrintf( file, "-------------------------\n" );
	for ( ; ; h = next )
	{
		if ( h == endlow )
		{
			FS_FPrintf( file, "-------------------------\n" );
			FS_FPrintf( file, "          :%16.16s REMAINING\n", CommatizeNumber( hunk_size - hunk_low_used - hunk_high_used, commabuf ) );
			FS_FPrintf( file, "-------------------------\n" );
			h = starthigh;
		}
		if ( h == endhigh )
			break;
		if ( h->sentinal != HUNK_SENTINAL )
			Sys_Error( "Hunk_Check: trahsed sentinal" );
		if ( h->size < 16 || (byte *)h + h->size - hunk_base > hunk_size )
			Sys_Error( "Hunk_Check: bad size" );

		next = (hunk_t *)( (byte *)h + h->size );
		count++;
		sum += h->size;
		totalblocks++;
		Q_memcpy( name, h->name, 64 );
		if ( all )
			FS_FPrintf( file, "%8p :%16.16s %16s\n", h, CommatizeNumber( h->size, commabuf ), name );

		if ( next == endlow || next == endhigh || Q_strncmp( h->name, next->name, 64 ) )
		{
			if ( !all )
				FS_FPrintf( file, "          :%16.16s %16s (TOTAL)\n", CommatizeNumber( sum, commabuf ), name );
			count = sum = 0;
		}
	}

	FS_FPrintf( file, "-------------------------\n" );
	FS_FPrintf( file, "%8i total blocks\n", totalblocks );
	FS_Close( file );
}

void *Hunk_AllocName( int size, char *name )
{
	hunk_t *h;
	if ( size < 0 )
		Sys_Error( "Hunk_Alloc: bad size: %i", size );

	size = sizeof( hunk_t ) + ( ( size + 15 ) & ~15 );
	if ( hunk_size - hunk_low_used - hunk_high_used < size )
		Sys_Error( "Hunk_Alloc: failed on %i bytes", size );

	h = (hunk_t *)( hunk_base + hunk_low_used );
	hunk_low_used += size;
	Cache_FreeLow( hunk_low_used );

	Q_memset( h, 0, size );
	h->size = size;
	h->sentinal = HUNK_SENTINAL;
	Q_strncpy( h->name, name, sizeof( h->name ) );
	h->name[sizeof( h->name ) - 1] = 0;
	return h + 1;
}

void *Hunk_Alloc( int size )
{
	return Hunk_AllocName( size, "unknown" );
}

int Hunk_LowMark( void )
{
	return hunk_low_used;
}

void Hunk_FreeToLowMark( int mark )
{
	if ( mark < 0 || mark > hunk_low_used )
		Sys_Error( "Hunk_FreeToLowMark: bad mark %i", mark );
	hunk_low_used = mark;
}

int Hunk_HighMark( void )
{
	if ( hunk_tempactive )
	{
		hunk_tempactive = false;
		Hunk_FreeToHighMark( hunk_tempmark );
	}
	return hunk_high_used;
}

void Hunk_FreeToHighMark( int mark )
{
	if ( hunk_tempactive )
	{
		hunk_tempactive = false;
		Hunk_FreeToHighMark( hunk_tempmark );
	}

	if ( mark < 0 || mark > hunk_high_used )
		Sys_Error( "Hunk_FreeToHighMark: bad mark %i", mark );
	hunk_high_used = mark;
}

void *Hunk_HighAllocName( int size, char *name )
{
	hunk_t *h;

	if ( size < 0 )
		Sys_Error( "Hunk_HighAllocName: bad size: %i", size );
	if ( hunk_tempactive )
	{
		Hunk_FreeToHighMark( hunk_tempmark );
		hunk_tempactive = false;
	}

	size = sizeof( hunk_t ) + ( ( size + 15 ) & ~15 );
	if ( hunk_size - hunk_low_used - hunk_high_used < size )
	{
		Con_Printf( "Hunk_HighAlloc: failed on %i bytes\n", size );
		return NULL;
	}

	hunk_high_used += size;
	Cache_FreeHigh( hunk_high_used );
	h = (hunk_t *)( hunk_base + hunk_size - hunk_high_used );
	Q_memset( h, 0, size );
	h->size = size;
	h->sentinal = HUNK_SENTINAL;
	Q_strncpy( h->name, name, sizeof( h->name ) );
	h->name[sizeof( h->name ) - 1] = 0;
	return h + 1;
}

void *Hunk_TempAlloc( int size )
{
	void *buf;
	size = ( size + 15 ) & ~15;
	if ( hunk_tempactive )
	{
		Hunk_FreeToHighMark( hunk_tempmark );
		hunk_tempactive = false;
	}
	hunk_tempmark = Hunk_HighMark();
	buf = Hunk_HighAllocName( size, "temp" );
	hunk_tempactive = true;
	return buf;
}

typedef struct cache_system_s
{
	int size;
	cache_user_t *user;
	char name[64];
	struct cache_system_s *prev, *next;
	struct cache_system_s *lru_prev, *lru_next;
} cache_system_t;

cache_system_t cache_head;

cache_system_t *Cache_TryAlloc( int size, qboolean nobottom );

// Move an entry clear of a growing hunk, or drop it if no gap fits.
void Cache_Move( cache_system_t *c )
{
	cache_system_t *newmem;
	newmem = Cache_TryAlloc( c->size, true );
	if ( newmem )
	{
		Q_memcpy( newmem + 1, c + 1, c->size - sizeof( cache_system_t ) );
		newmem->user = c->user;
		Q_memcpy( newmem->name, c->name, sizeof( c->name ) );
		Cache_Free( c->user );
		newmem->user->data = newmem + 1;
	}
	else
		Cache_Free( c->user );
}

void Cache_FreeLow( int new_low_hunk )
{
	cache_system_t *c;
	while ( 1 )
	{
		c = cache_head.next;
		if ( c == &cache_head )
			return;
		if ( (byte *)c >= hunk_base + new_low_hunk )
			return;
		Cache_Move( c );
	}
}

void Cache_FreeHigh( int new_high_hunk )
{
	cache_system_t *c, *prev = NULL;
	while ( 1 )
	{
		c = cache_head.prev;
		if ( c == &cache_head )
			return;
		if ( (byte *)c + c->size <= hunk_base + hunk_size - new_high_hunk )
			return;
		if ( c == prev )
			Cache_Free( c->user );
		else
		{
			Cache_Move( c );
			prev = c;
		}
	}
}

void Cache_UnlinkLRU( cache_system_t *cs )
{
	if ( !cs->lru_next || !cs->lru_prev )
		Sys_Error( "Cache_UnlinkLRU: NULL link" );
	cs->lru_next->lru_prev = cs->lru_prev;
	cs->lru_prev->lru_next = cs->lru_next;
	cs->lru_prev = cs->lru_next = NULL;
}

void Cache_MakeLRU( cache_system_t *cs )
{
	if ( cs->lru_next || cs->lru_prev )
		Sys_Error( "Cache_MakeLRU: active link" );

	cache_head.lru_next->lru_prev = cs;
	cs->lru_next = cache_head.lru_next;
	cs->lru_prev = &cache_head;
	cache_head.lru_next = cs;
}

cache_system_t *Cache_TryAlloc( int size, qboolean nobottom )
{
	cache_system_t *cs, *newmem;

	if ( !nobottom && cache_head.prev == &cache_head )
	{
		if ( hunk_size - hunk_high_used - hunk_low_used < size )
			Sys_Error( "Cache_TryAlloc: %i is greater then free hunk", size );

		newmem = (cache_system_t *)( hunk_base + hunk_low_used );
		Q_memset( newmem, 0, sizeof( *newmem ) );
		newmem->size = size;
		cache_head.next = cache_head.prev = newmem;
		newmem->prev = newmem->next = &cache_head;
		Cache_MakeLRU( newmem );
		return newmem;
	}

	newmem = (cache_system_t *)( hunk_base + hunk_low_used );
	cs = cache_head.next;
	do
	{
		if ( !nobottom || cs != cache_head.next )
		{
			if ( (byte *)cs - (byte *)newmem >= size )
			{
				Q_memset( newmem, 0, sizeof( *newmem ) );
				newmem->size = size;
				newmem->next = cs;
				newmem->prev = cs->prev;
				cs->prev->next = newmem;
				cs->prev = newmem;
				Cache_MakeLRU( newmem );
				return newmem;
			}
		}
		newmem = (cache_system_t *)( (byte *)cs + cs->size );
		cs = cs->next;
	} while ( cs != &cache_head );

	if ( hunk_base + hunk_size - hunk_high_used - (byte *)newmem >= size )
	{
		Q_memset( newmem, 0, sizeof( *newmem ) );
		newmem->size = size;
		newmem->next = &cache_head;
		newmem->prev = cache_head.prev;
		cache_head.prev->next = newmem;
		cache_head.prev = newmem;
		Cache_MakeLRU( newmem );
		return newmem;
	}
	return NULL;
}

void Cache_Force_Flush( void )
{
	while ( cache_head.next != &cache_head )
		Cache_Free( cache_head.next->user );
}

void Cache_Flush( void )
{
	if ( cl.maxclients <= 1 || sv_cheats.value )
		Cache_Force_Flush();
	else
		Con_Printf( "Server must enable sv_cheats to activate the flush command in multiplayer games.\n" );
}

static int CacheSystemCompare( const void *ppcs1, const void *ppcs2 )
{
	cache_system_t *pcs1 = *(cache_system_t **)ppcs1;
	cache_system_t *pcs2 = *(cache_system_t **)ppcs2;
	return stricmp( pcs1->name, pcs2->name );
}

void Cache_Print( void )
{
	cache_system_t *cd, *sortarray[512];
	int i, j;
	FileHandle_t file;
	char commabuf[50];

	file = FS_Open( mem_dbgfile.string, "a" );
	if ( !file )
		return;
	// The original report passes zero as the count. Only the filled entries are sorted.
	Q_memset( sortarray, sizeof( sortarray ), 0 );
	FS_FPrintf( file, "\nCACHE:\n" );
	i = 0;
	for ( cd = cache_head.next; cd != &cache_head; cd = cd->next )
		sortarray[i++] = cd;
	qsort( sortarray, i, sizeof( sortarray[0] ), CacheSystemCompare );

	for ( j = 0; j < i; j++ )
		FS_FPrintf( file, "%16.16s : %-16s\n", CommatizeNumber( sortarray[j]->size, commabuf ), sortarray[j]->name );
	FS_Close( file );
}

int ComparePath1( char *path1, char *path2 )
{
	while ( *path1 != '/' && *path1 != '\\' && *path1 )
	{
		if ( *path1 != *path2 )
			return 0;
		path1++;
		path2++;
	}
	return 1;
}

char *CommatizeNumber( int num, char *pout )
{
	int len, i;
	char outbuf[50];

	Q_memset( outbuf, 0, sizeof( outbuf ) );
	while ( num )
	{
		char tempbuf[50];
		int temp = num % 1000;
		num /= 1000;
		Q_strncpy( tempbuf, outbuf, sizeof( tempbuf ) - 1 );
		tempbuf[sizeof( tempbuf ) - 1] = 0;
		snprintf( outbuf, sizeof( outbuf ), ",%03i%s", temp, tempbuf );
	}

	len = Q_strlen( outbuf );
	for ( i = 0; i < len; i++ )
		if ( outbuf[i] != ',' && outbuf[i] != '0' )
			break;
	if ( i == len )
		Q_strcpy( pout, "0" );
	else
		Q_strcpy( pout, &outbuf[i] );
	return pout;
}

void Cache_Report( void )
{
	Con_DPrintf( "%4.1f megabyte data cache\n", ( hunk_size - hunk_high_used - hunk_low_used ) / ( 1024.0 * 1024.0 ) );
}

void Cache_Compact( void )
{
}

void Cache_Init( void )
{
	cache_head.next = cache_head.prev = &cache_head;
	cache_head.lru_next = cache_head.lru_prev = &cache_head;

	Cmd_AddCommand( "flush", Cache_Flush );
}

void Cache_Free( cache_user_t *c )
{
	cache_system_t *cs;
	if ( !c->data )
		Sys_Error( "Cache_Free: not allocated" );
	cs = (cache_system_t *)c->data - 1;

	cs->prev->next = cs->next;
	cs->next->prev = cs->prev;
	cs->next = cs->prev = NULL;
	c->data = NULL;
	Cache_UnlinkLRU( cs );
}

int Cache_TotalUsed( void )
{
	cache_system_t *cd;
	int Total = 0;
	for ( cd = cache_head.next; cd != &cache_head; cd = cd->next )
		Total += cd->size;
	return Total;
}

void *Cache_Check( cache_user_t *c )
{
	cache_system_t *cs;
	if ( !c->data )
		return NULL;
	cs = (cache_system_t *)c->data - 1;
	Cache_UnlinkLRU( cs );
	Cache_MakeLRU( cs );
	return c->data;
}

void *Cache_Alloc( cache_user_t *c, int size, char *name )
{
	cache_system_t *cs;

	if ( c->data )
		Sys_Error( "Cache_Alloc: already allocated" );
	if ( size <= 0 )
		Sys_Error( "Cache_Alloc: size %i", size );
	size = ( size + sizeof( cache_system_t ) + 15 ) & ~15;

	while ( 1 )
	{
		cs = Cache_TryAlloc( size, false );
		if ( cs )
		{
			Q_strncpy( cs->name, name, sizeof( cs->name ) - 1 );
			cs->name[sizeof( cs->name ) - 1] = 0;
			c->data = cs + 1;
			cs->user = c;
			break;
		}

		if ( cache_head.lru_prev == &cache_head )
			Sys_Error( "Cache_Alloc: out of memory" );
		Cache_Free( cache_head.lru_prev->user );
	}
	return Cache_Check( c );
}

void Memory_Init( void *buf, int size )
{
	int p, zonesize = 0x200000;
	hunk_base = buf;
	hunk_size = size;
	hunk_low_used = 0;
	hunk_high_used = 0;
	hunk_tempactive = false;
	hunk_tempmark = 0;

	Cache_Init();
	p = COM_CheckParm( "-zone" );
	if ( p )
	{
		if ( p < com_argc - 1 )
			zonesize = Q_atoi( com_argv[p + 1] ) * 1024;
		else
			Sys_Error( "Memory_Init: you must specify a size in KB after -zone" );
	}
	mainzone = Hunk_AllocName( zonesize, "zone" );
	Z_ClearZone( mainzone, zonesize );
}

void Cache_Print_Models_And_Totals( void )
{
	char buf[50];
	cache_system_t *cd, *sortarray[512];
	int32 i = 0, j = 0;
	int32 totalbytes = 0;
	FileHandle_t file = FS_Open( mem_dbgfile.string, "a" );
	int subtot;

	if ( !file )
		return;
	Q_memset( sortarray, sizeof( sortarray ), 0 );
	for ( cd = cache_head.next; cd != &cache_head; cd = cd->next )
		if ( Q_strstr( cd->name, ".mdl" ) )
			sortarray[i++] = cd;
	qsort( sortarray, i, sizeof( sortarray[0] ), CacheSystemCompare );

	FS_FPrintf( file, "\nCACHED MODELS:\n" );
	for ( j = 0; j < i; j++ )
	{
		// The dedicated report only prints cache sizes. The original debug
		// records assume a complete studio header for each cached model.
		int k;
		mstudiotexture_t *ptexture;
		studiohdr_t *phdr = (studiohdr_t *)sortarray[j]->user->data;
		ptexture = (mstudiotexture_t *)( (byte *)phdr + phdr->textureindex );
		k = 0;

		FS_FPrintf( file, "\t%16.16s : %s\n", CommatizeNumber( sortarray[j]->size, buf ), sortarray[j]->name );
		totalbytes += sortarray[j]->size;
	}
	FS_FPrintf( file, "Total bytes in cache used by models:  %s\n", CommatizeNumber( totalbytes, buf ) );
	FS_Close( file );
}

void Cache_Print_Sounds_And_Totals( void )
{
	char buf[50];
	cache_system_t *cd, *sortarray[1024];
	int32 i = 0, j = 0;
	int32 totalsndbytes = 0;
	FileHandle_t file = FS_Open( mem_dbgfile.string, "a" );
	int subtot = 0;

	if ( !file )
		return;
	Q_memset( sortarray, sizeof( sortarray ), 0 );
	for ( cd = cache_head.next; cd != &cache_head; cd = cd->next )
		if ( Q_strstr( cd->name, ".wav" ) )
			sortarray[i++] = cd;
	qsort( sortarray, i, sizeof( sortarray[0] ), CacheSystemCompare );

	if ( !file )
		return;

	FS_FPrintf( file, "\nCACHED SOUNDS:\n" );
	for ( j = 0; j < i; j++ )
	{
		FS_FPrintf( file, "\t%16.16s : %s\n", CommatizeNumber( sortarray[j]->size, buf ), sortarray[j]->name );
		totalsndbytes += sortarray[j]->size;
		if ( j + 1 == i || !ComparePath1( sortarray[j]->name, sortarray[j + 1]->name ) )
		{
			char pathbuf[512];
			Sys_SplitPath( sortarray[j]->name, NULL, pathbuf, NULL, NULL );
			FS_FPrintf( file, "\tTotal Bytes used in \"%s\": %s\n", pathbuf, CommatizeNumber( totalsndbytes - subtot, buf ) );
			subtot = totalsndbytes;
		}
	}
	FS_FPrintf( file, "Total bytes in cache used by sound:  %s\n", CommatizeNumber( totalsndbytes, buf ) );
	FS_Close( file );
}
