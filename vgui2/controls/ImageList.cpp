#include "vgui_controls/ImageList.h"

class BlankImage : public vgui2::IImage
{
public:
	virtual void Paint() {}
	virtual void SetPos( int x, int y ) {}
	virtual void GetContentSize( int &wide, int &tall ) { wide = 0; tall = 0; }
	virtual void GetSize( int &wide, int &tall ) { wide = 0; tall = 0; }
	virtual void SetSize( int wide, int tall ) {}
	virtual void SetColor( Color col ) {}
	virtual void SetAdditive( bool bAdditive ) {}
};

using namespace vgui2;

ImageList::ImageList( bool deleteImagesWhenDone )
{
	m_bDeleteImagesWhenDone = deleteImagesWhenDone;
	m_Images.AddToTail( new BlankImage );
}

ImageList::~ImageList()
{
	if ( m_bDeleteImagesWhenDone )
	{
		for ( int i = 1; i < m_Images.Count(); i++ )
		{
			if ( m_Images[i] ) delete m_Images[i];
		}
	}
}

int ImageList::AddImage( IImage *image )
{
	return m_Images.AddToTail( image );
}

void ImageList::SetImageAtIndex( int index, IImage *image )
{
	while ( index >= m_Images.Count() ) m_Images.AddToTail( (IImage *)NULL );
	m_Images[index] = image;
}

int ImageList::GetImageCount()
{
	return m_Images.Count();
}

IImage *ImageList::GetImage( int imageIndex )
{
	return m_Images[imageIndex];
}

bool ImageList::IsValidIndex( int imageIndex )
{
	return imageIndex >= 0 && imageIndex < m_Images.Count();
}
