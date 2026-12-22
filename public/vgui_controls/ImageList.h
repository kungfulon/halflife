#ifndef VGUI_IMAGELIST_H
#define VGUI_IMAGELIST_H
#ifdef _WIN32
#pragma once
#endif

#include "UtlVector.h"
#include "vgui/IImage.h"

namespace vgui2
{
	class ImageList
	{
	public:
		ImageList( bool deleteImagesWhenDone );
		~ImageList();
		int AddImage( IImage *image );
		int GetImageCount();
		bool IsValidIndex( int imageIndex );
		void SetImageAtIndex( int index, IImage *image );
		IImage *GetImage( int imageIndex );
	private:
		CUtlVector<IImage *> m_Images;
		bool m_bDeleteImagesWhenDone;
	};
}

#endif // VGUI_IMAGELIST_H
