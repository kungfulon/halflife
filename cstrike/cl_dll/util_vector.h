/***
*
*	Copyright (c) 1996-2002, Valve LLC. All rights reserved.
*
*	This product contains software technology licensed from Id
*	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc.
*	All Rights Reserved.
*
*   Use, distribution, and modification of this source code and/or resulting
*   object code is restricted to non-commercial enhancements to products from
*   Valve LLC.  All other use, distribution, or modification is prohibited
*   without written permission from Valve LLC.
*
****/
#ifndef CLIENT_UTIL_VECTOR_H
#define CLIENT_UTIL_VECTOR_H

// The SDK cl_dll.h provides Vector. The client also uses this helper from dlls/vector.h.
inline Vector RotateVectorZ(const Vector& a, int angle)
{
	float x_old, y_old, R_angle;

	Vector new_vector;
	x_old = a.x;
	y_old = a.y;

	R_angle = (float)(angle * (3.141517 / 180));

	new_vector.x = (float)(x_old * cos(R_angle) - y_old * sin(R_angle));
	new_vector.y = (float)(y_old * cos(R_angle) + x_old * sin(R_angle));
	new_vector.z = 0;
	return new_vector;
}

#endif // CLIENT_UTIL_VECTOR_H
