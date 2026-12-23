#ifndef Z_WEATHER_H
#define Z_WEATHER_H

#include "com_model.h"

class CEnvironment
{
public:
	void Initialize();
	void SetWeatherType( int value ) { m_iWeatherType = value; }
	int GetWeatherType( void ) { return m_iWeatherType; }
	void SetSnowSprite( model_t *value ) { m_pSnowSprite = value; }
	void SetRainSprite( model_t *value ) { m_pRainSprite = value; }
	void SetRippleSprite( model_t *value ) { m_pRipple = value; }
	void SetSplashSprite( model_t *value ) { m_pRainSplash = value; }
	void SetupGrass();
	void UpdateGrass();
	void PlaceGrass(float, float, int, const Vector &);
	void PlaceGrassSquare(float, int);
	float GetGrassFadeDist() { return m_fGrassFadeDist; }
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
	void Update();
	void UpdateSnow();
	void UpdateRain();
	void CreateRaindrop(float *);
	void CreateSnowFlake(float *);
	void CreateGrassPiece(float *, Vector, float);
	void CreateWindParticle(float *);
	void SetWindSpeed( Vector value ) { m_vWind = value; }
	Vector GetWindSpeed( void ) { return m_vWind; }
	void UpdateWind();
	float GetOldTime( void ) { return m_flOldTime; }
	Vector &GetCameraForward() { return m_cameraForward; }
	void SetWindDirectionConstraints(float, float, float, float);
	void SetWindChangeTimeConstraints(float, float);
	void SetGrassConstraints(const char *, float, float, float, int);

	int m_iWeatherType;
	bool m_bGrassActive;
	bool m_bPlaceInitialGrass;
	Vector m_vWeatherOrigin;
	float m_flWeatherTime;
	Vector m_vGrassOrigin;
	float m_flGrassTime;
	Vector m_cameraForward;
	model_t *m_pSnowSprite;
	model_t *m_pRainSprite;
	model_t *m_pRipple;
	model_t *m_pRainSplash;
	model_t *m_pGrassSprite1;
	model_t *m_pGrassSprite2;
	Vector m_vWind;
	float m_flNextWindChangeTime;
	Vector m_vDesiredWindDirection;
	float m_flDesiredWindSpeed;
	float m_flIdealYaw;
	float m_flOldTime;
	float m_fWindDirectionMinX;
	float m_fWindDirectionMaxX;
	float m_fWindDirectionMinY;
	float m_fWindDirectionMaxY;
	float m_fWindChangeTimeMin;
	float m_fWindChangeTimeMax;
	char m_szGrassSpriteName[255];
	float m_fGrassFadeDist;
	float m_fGrassMinHeight;
	float m_fGrassMaxHeight;
	int m_iGrassDensity;
	float m_flWeatherValue;
	int m_grassCount;
};

extern CEnvironment g_Environment;

#endif // Z_WEATHER_H
