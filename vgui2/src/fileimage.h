#ifndef VGUI_FILEIMAGE_H
#define VGUI_FILEIMAGE_H
#ifdef _WIN32
#pragma once
#endif

#include "FileSystem.h"

class FileImageStream
{
public:
	virtual void Read( void *pData, int len ) = 0;
	virtual bool ErrorStatus() = 0;
};

class FileImageStream_Memory : public FileImageStream
{
public:
	FileImageStream_Memory( void *pData, int dataLen );
	virtual void Read( void *pData, int len );
	virtual bool ErrorStatus();

private:
	unsigned char *m_pData;
	int m_DataLen;
	int m_CurPos;
	bool m_bError;
};

class FileImage
{
public:
	FileImage() { Clear(); }
	~FileImage() { Term(); }

	void Term()
	{
		if ( m_pData )
			delete [] m_pData;
		Clear();
	}

	void Clear()
	{
		m_Width = m_Height = 0;
		m_pData = NULL;
	}

	int m_Width, m_Height;
	unsigned char *m_pData;
};

bool Load32BitTGA( FileImageStream *fp, FileImage *pImage );
void Save32BitTGA( FileHandle_t fp, FileImage *pImage );

#endif // VGUI_FILEIMAGE_H
