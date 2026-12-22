#ifndef CHARACTERSET_H
#define CHARACTERSET_H
#ifdef _WIN32
#pragma once
#endif

typedef struct characterset_s
{
	char set[256];
} characterset_t;

void CharacterSetBuild( characterset_t *pSetBuffer, const char *pszSetString );

#endif // CHARACTERSET_H
