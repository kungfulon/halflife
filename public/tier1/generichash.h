#ifndef TIER1_GENERICHASH_H
#define TIER1_GENERICHASH_H
#ifdef _WIN32
#pragma once
#endif

unsigned int HashString( const char *pszKey );
unsigned int HashStringCaseless( const char *pszKey );
unsigned int Hash4( const void *pKey );
unsigned int Hash8( const void *pKey );
unsigned int Hash16( const void *pKey );
unsigned int HashBlock( const void *pKey, unsigned int size );
#endif // TIER1_GENERICHASH_H
