#ifndef Z_WEATHER_H
#define Z_WEATHER_H

#include "com_model.h"

class CEnvironment
{
	int m_iWeatherType;
	bool m_bGrassActive;
	Vector m_vWeatherOrigin;
	float m_flWeatherTime;
	Vector m_vGrassOrigin;
	float m_flGrassTime;
	model_t *m_pSnowSprite;
	model_t *m_pRainSprite;
	model_t *m_pRipple;
	model_t *m_pRainSplash;
	model_t *m_pGrassSprite1;
	model_t *m_pGrassSprite2;
	Vector m_vWind;
	Vector m_vDesiredWindDirection;
	float m_flDesiredWindSpeed;
	float m_flNextWindChangeTime;
	float m_flOldTime;
	float m_flIdealYaw;
	float m_flWeatherValue;

public:
	void Initialize( void );
	void SetWeatherType( int value ) { m_iWeatherType = value; }
	int GetWeatherType( void ) { return m_iWeatherType; }
	void SetSnowSprite( model_t *value ) { m_pSnowSprite = value; }
	void SetRainSprite( model_t *value ) { m_pRainSprite = value; }
	void SetRippleSprite( model_t *value ) { m_pRipple = value; }
	void SetSplashSprite( model_t *value ) { m_pRainSplash = value; }
	float GetOldTime( void ) { return m_flOldTime; }
	void SetupGrass( void );
	void UpdateGrass( void );
	void SetGrassSprites( model_t *first, model_t *second )
	{
		m_pGrassSprite1 = first;
		m_pGrassSprite2 = second;
	}
	model_t *GetSnowSprite( void ) { return m_pSnowSprite; }
	model_t *GetRainSprite( void ) { return m_pRainSprite; }
	model_t *GetRippleSprite( void ) { return m_pRipple; }
	model_t *GetSplashSprite( void ) { return m_pRainSplash; }
	model_t *GetGrassSprites( void )
	{
		if ( gEngfuncs.pfnRandomLong( 0, 1 ) )
			return m_pGrassSprite1;
		return m_pGrassSprite2;
	}
	void SetWeatherTime( float value ) { m_flWeatherTime = value; }
	float GetWeatherTime( void ) { return m_flWeatherTime; }
	void SetWeatherOrigin( Vector value ) { m_vWeatherOrigin = value; }
	Vector GetWeatherOrigin( void ) { return m_vWeatherOrigin; }
	void SetGrassOrigin( Vector value ) { m_vGrassOrigin = value; }
	Vector GetGrassOrigin( void ) { return m_vGrassOrigin; }
	void Update( void );
	void UpdateSnow( void );
	void UpdateRain( void );
	void CreateRaindrop(float *);
	void CreateSnowFlake(float *);
	void CreateGrassPiece(float *, Vector);
	void CreateWindParticle(float *);
	void SetWindSpeed( Vector value ) { m_vWind = value; }
	Vector GetWindSpeed( void ) { return m_vWind; }
	void UpdateWind( void );
};

extern CEnvironment g_Environment;

#endif // Z_WEATHER_H
