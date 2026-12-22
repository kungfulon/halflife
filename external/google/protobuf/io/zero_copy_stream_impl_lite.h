#ifndef GOOGLE_PROTOBUF_IO_ZERO_COPY_STREAM_IMPL_LITE_H
#define GOOGLE_PROTOBUF_IO_ZERO_COPY_STREAM_IMPL_LITE_H

#include <google/protobuf/io/zero_copy_stream.h>

namespace google {
namespace protobuf {
namespace io {

class ArrayInputStream : public ZeroCopyInputStream
{
public:
	ArrayInputStream( const void *data, int size, int blockSize = -1 );
	virtual ~ArrayInputStream();
	virtual bool Next( const void **data, int *size );
	virtual void BackUp( int count );
	virtual bool Skip( int count );
	virtual int64 ByteCount() const;

private:
	const uint8 *const data_;
	const int size_;
	const int block_size_;
	int position_;
	int last_returned_size_;
	GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( ArrayInputStream );
};

class ArrayOutputStream : public ZeroCopyOutputStream
{
public:
	ArrayOutputStream( void *data, int size, int blockSize = -1 );
	virtual ~ArrayOutputStream();
	virtual bool Next( void **data, int *size );
	virtual void BackUp( int count );
	virtual int64 ByteCount() const;

private:
	uint8 *const data_;
	const int size_;
	const int block_size_;
	int position_;
	int last_returned_size_;
	GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( ArrayOutputStream );
};

class StringOutputStream : public ZeroCopyOutputStream
{
public:
	explicit StringOutputStream( string *target );
	virtual ~StringOutputStream();
	virtual bool Next( void **data, int *size );
	virtual void BackUp( int count );
	virtual int64 ByteCount() const;

private:
	string *target_;
	GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( StringOutputStream );
};

class CopyingInputStream
{
public:
	virtual ~CopyingInputStream();
	virtual int Read( void *data, int size ) = 0;
	virtual int Skip( int count );
};

class CopyingInputStreamAdaptor : public ZeroCopyInputStream
{
public:
	explicit CopyingInputStreamAdaptor( CopyingInputStream *stream, int blockSize = -1 );
	virtual ~CopyingInputStreamAdaptor();
	void SetOwnsCopyingStream( bool value ) { owns_copying_stream_ = value; }
	virtual bool Next( const void **data, int *size );
	virtual void BackUp( int count );
	virtual bool Skip( int count );
	virtual int64 ByteCount() const;

private:
	CopyingInputStream *const copying_stream_;
	bool owns_copying_stream_;
	bool failed_;
	int64 position_;
	internal::scoped_array<uint8> buffer_;
	const int buffer_size_;
	int buffer_used_;
	int backup_bytes_;

	void AllocateBufferIfNeeded();
	void FreeBuffer();
	GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( CopyingInputStreamAdaptor );
};

class CopyingOutputStream
{
public:
	virtual ~CopyingOutputStream();
	virtual bool Write( const void *data, int size ) = 0;
};

class CopyingOutputStreamAdaptor : public ZeroCopyOutputStream
{
public:
	explicit CopyingOutputStreamAdaptor( CopyingOutputStream *stream, int blockSize = -1 );
	virtual ~CopyingOutputStreamAdaptor();
	void SetOwnsCopyingStream( bool value ) { owns_copying_stream_ = value; }
	bool Flush();
	virtual bool Next( void **data, int *size );
	virtual void BackUp( int count );
	virtual int64 ByteCount() const;

private:
	CopyingOutputStream *const copying_stream_;
	bool owns_copying_stream_;
	bool failed_;
	int64 position_;
	internal::scoped_array<uint8> buffer_;
	const int buffer_size_;
	int buffer_used_;

	bool WriteBuffer();
	void AllocateBufferIfNeeded();
	void FreeBuffer();
	GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( CopyingOutputStreamAdaptor );
};

}
}
}
#endif
