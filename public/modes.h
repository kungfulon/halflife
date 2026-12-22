#ifndef MODES_H
#define MODES_H
#ifdef _WIN32
#pragma once
#endif

struct vmode_s
{
	int width;
	int height;
	int bpp;
};
typedef struct vmode_s vmode_t;

#endif // MODES_H
