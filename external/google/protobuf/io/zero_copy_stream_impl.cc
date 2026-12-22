#include <google/protobuf/io/zero_copy_stream_impl.h>
#include <iostream>
#include <cerrno>
#include <cstring>
#include <unistd.h>

namespace google {
namespace protobuf {
namespace io {

namespace {
int close_no_eintr( int fd )
{
	int result;
	do
	{
		result = close( fd );
	} while ( result < 0 && errno == EINTR );
	return result;
}
}

FileInputStream::FileInputStream( int fd, int blockSize ) :
	copying_stream_( fd ), adaptor_( &copying_stream_, blockSize )
{
}

FileInputStream::~FileInputStream()
{
}

bool FileInputStream::Close()
{
	return copying_stream_.Close();
}

bool FileInputStream::Next( const void **data, int *size )
{
	return adaptor_.Next( data, size );
}

void FileInputStream::BackUp( int count )
{
	adaptor_.BackUp( count );
}

bool FileInputStream::Skip( int count )
{
	return adaptor_.Skip( count );
}

int64 FileInputStream::ByteCount() const
{
	return adaptor_.ByteCount();
}

FileInputStream::CopyingFileInputStream::CopyingFileInputStream( int fd ) :
	fd_( fd ), close_on_delete_( false ), is_closed_( false ), errno_( 0 ), seek_failed_( false )
{
}

FileInputStream::CopyingFileInputStream::~CopyingFileInputStream()
{
	if ( close_on_delete_ )
	{
		if ( !Close() )
#line 116
			GOOGLE_LOG( ERROR ) << "close() failed: " << strerror( errno_ );
	}
}

bool FileInputStream::CopyingFileInputStream::Close()
{
#line 122
	GOOGLE_CHECK( !is_closed_ );
	is_closed_ = true;
	if ( close_no_eintr( fd_ ) != 0 )
	{
		errno_ = errno;
		return false;
	}
	return true;
}

int FileInputStream::CopyingFileInputStream::Read( void *data, int size )
{
#line 137
	GOOGLE_CHECK( !is_closed_ );
	int result;
	do
	{
		result = read( fd_, data, size );
	} while ( result < 0 && errno == EINTR );
	if ( result < 0 )
		errno_ = errno;
	return result;
}

int FileInputStream::CopyingFileInputStream::Skip( int count )
{
#line 153
	GOOGLE_CHECK( !is_closed_ );
	if ( !seek_failed_ && lseek( fd_, count, SEEK_CUR ) != -1 )
		return count;
	seek_failed_ = true;
	return CopyingInputStream::Skip( count );
}

FileOutputStream::FileOutputStream( int fd, int blockSize ) :
	copying_stream_( fd ), adaptor_( &copying_stream_, blockSize )
{
}

FileOutputStream::~FileOutputStream()
{
	adaptor_.Flush();
}

bool FileOutputStream::Close()
{
	bool success = adaptor_.Flush();
	return copying_stream_.Close() && success;
}

bool FileOutputStream::Flush()
{
	return adaptor_.Flush();
}

bool FileOutputStream::Next( void **data, int *size )
{
	return adaptor_.Next( data, size );
}

void FileOutputStream::BackUp( int count )
{
	adaptor_.BackUp( count );
}

int64 FileOutputStream::ByteCount() const
{
	return adaptor_.ByteCount();
}

FileOutputStream::CopyingFileOutputStream::CopyingFileOutputStream( int fd ) :
	fd_( fd ), close_on_delete_( false ), is_closed_( false ), errno_( 0 )
{
}

FileOutputStream::CopyingFileOutputStream::~CopyingFileOutputStream()
{
	if ( close_on_delete_ )
	{
		if ( !Close() )
#line 214
			GOOGLE_LOG( ERROR ) << "close() failed: " << strerror( errno_ );
	}
}

bool FileOutputStream::CopyingFileOutputStream::Close()
{
#line 220
	GOOGLE_CHECK( !is_closed_ );
	is_closed_ = true;
	if ( close_no_eintr( fd_ ) != 0 )
	{
		errno_ = errno;
		return false;
	}
	return true;
}

bool FileOutputStream::CopyingFileOutputStream::Write( const void *data, int size )
{
#line 236
	GOOGLE_CHECK( !is_closed_ );
	int written = 0;
	const uint8 *bytes = static_cast<const uint8 *>( data );
	while ( written < size )
	{
		int result;
		do
		{
			result = write( fd_, bytes + written, size - written );
		} while ( result < 0 && errno == EINTR );
		if ( result <= 0 )
		{
			if ( result < 0 )
				errno_ = errno;
			return false;
		}
		written += result;
	}
	return true;
}

IstreamInputStream::IstreamInputStream( std::istream *stream, int blockSize ) :
	copying_stream_( stream ), adaptor_( &copying_stream_, blockSize )
{
}

IstreamInputStream::~IstreamInputStream()
{
}

bool IstreamInputStream::Next( const void **data, int *size )
{
	return adaptor_.Next( data, size );
}

void IstreamInputStream::BackUp( int count )
{
	adaptor_.BackUp( count );
}

bool IstreamInputStream::Skip( int count )
{
	return adaptor_.Skip( count );
}

int64 IstreamInputStream::ByteCount() const
{
	return adaptor_.ByteCount();
}

IstreamInputStream::CopyingIstreamInputStream::CopyingIstreamInputStream( std::istream *stream ) :
	stream_( stream )
{
}

IstreamInputStream::CopyingIstreamInputStream::~CopyingIstreamInputStream()
{
}

int IstreamInputStream::CopyingIstreamInputStream::Read( void *data, int size )
{
	stream_->read( static_cast<char *>( data ), size );
	int result = stream_->gcount();
	if ( result == 0 && stream_->fail() && !stream_->eof() )
		return -1;
	return result;
}

OstreamOutputStream::OstreamOutputStream( std::ostream *stream, int blockSize ) :
	copying_stream_( stream ), adaptor_( &copying_stream_, blockSize )
{
}

OstreamOutputStream::~OstreamOutputStream()
{
	adaptor_.Flush();
}

bool OstreamOutputStream::Next( void **data, int *size )
{
	return adaptor_.Next( data, size );
}

void OstreamOutputStream::BackUp( int count )
{
	adaptor_.BackUp( count );
}

int64 OstreamOutputStream::ByteCount() const
{
	return adaptor_.ByteCount();
}

OstreamOutputStream::CopyingOstreamOutputStream::CopyingOstreamOutputStream( std::ostream *stream ) :
	stream_( stream )
{
}

OstreamOutputStream::CopyingOstreamOutputStream::~CopyingOstreamOutputStream()
{
}

bool OstreamOutputStream::CopyingOstreamOutputStream::Write( const void *data, int size )
{
	stream_->write( static_cast<const char *>( data ), size );
	return stream_->good();
}

ConcatenatingInputStream::ConcatenatingInputStream( ZeroCopyInputStream *const *streams, int count ) :
	streams_( streams ), count_( count ), bytes_( 0 )
{
}

ConcatenatingInputStream::~ConcatenatingInputStream()
{
}

bool ConcatenatingInputStream::Next( const void **data, int *size )
{
	while ( count_ > 0 )
	{
		if ( streams_[0]->Next( data, size ) )
			return true;
		bytes_ += streams_[0]->ByteCount();
		++streams_;
		--count_;
	}
	return false;
}

void ConcatenatingInputStream::BackUp( int count )
{
	if ( count_ > 0 )
		streams_[0]->BackUp( count );
	else
#line 376
		GOOGLE_LOG( FATAL ) << "Can't BackUp() after failed Next().";
}

bool ConcatenatingInputStream::Skip( int count )
{
	while ( count_ > 0 )
	{
		int64 target_byte_count = streams_[0]->ByteCount() + count;
		if ( streams_[0]->Skip( count ) )
			return true;
		int64 final_byte_count = streams_[0]->ByteCount();
#line 390
		GOOGLE_DCHECK_LT( final_byte_count, target_byte_count );
		count = target_byte_count - final_byte_count;
		bytes_ += final_byte_count;
		++streams_;
		--count_;
	}
	return false;
}

int64 ConcatenatingInputStream::ByteCount() const
{
	if ( count_ == 0 )
		return bytes_;
	return bytes_ + streams_[0]->ByteCount();
}

LimitingInputStream::LimitingInputStream( ZeroCopyInputStream *stream, int64 limit ) :
	stream_( stream ), limit_( limit )
{
}

LimitingInputStream::~LimitingInputStream()
{
	if ( limit_ < 0 )
		stream_->BackUp( -limit_ );
}

bool LimitingInputStream::Next( const void **data, int *size )
{
	if ( limit_ <= 0 )
		return false;
	if ( !stream_->Next( data, size ) )
		return false;
	limit_ -= *size;
	if ( limit_ < 0 )
		*size += limit_;
	return true;
}

void LimitingInputStream::BackUp( int count )
{
	if ( limit_ < 0 )
	{
		stream_->BackUp( count - limit_ );
		limit_ = count;
	}
	else
	{
		stream_->BackUp( count );
		limit_ += count;
	}
}

bool LimitingInputStream::Skip( int count )
{
	if ( count > limit_ )
	{
		if ( limit_ < 0 )
			return false;
		stream_->Skip( limit_ );
		limit_ = 0;
		return false;
	}
	if ( !stream_->Skip( count ) )
		return false;
	limit_ -= count;
	return true;
}

int64 LimitingInputStream::ByteCount() const
{
	if ( limit_ < 0 )
		return stream_->ByteCount() + limit_;
	return stream_->ByteCount();
}

}
}
}
