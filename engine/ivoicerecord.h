#ifndef HL_ENGINE_IVOICERECORD_H
#define HL_ENGINE_IVOICERECORD_H


class IVoiceRecord
{
protected:
	virtual ~IVoiceRecord( void ) {}

public:
	virtual void Release( void ) = 0;
	virtual bool RecordStart( void ) = 0;
	virtual void RecordStop( void ) = 0;
	virtual void Idle( void ) = 0;
	virtual int GetRecordedData( short *pOut, int nSamples ) = 0;
};

IVoiceRecord *CreateVoiceRecord( int sampleRate );

#endif // HL_ENGINE_IVOICERECORD_H
