#ifndef HL_ENGINE_IVOICECODEC_H
#define HL_ENGINE_IVOICECODEC_H

#include "tier1/interface.h"

class IVoiceCodec : public IBaseInterface
{
protected:
	virtual ~IVoiceCodec( void ) {}

public:
	virtual bool Init( int quality ) = 0;
	virtual void Release( void ) = 0;
	virtual int Compress( const char *input, int samples, char *output, int maxBytes, bool final ) = 0;
	virtual int Decompress( const char *input, int bytes, char *output, int maxBytes ) = 0;
	virtual bool ResetState( void ) = 0;
};

#endif // HL_ENGINE_IVOICECODEC_H
