#ifndef GOOGLE_PROTOBUF_IO_ZERO_COPY_STREAM_IMPL_H
#define GOOGLE_PROTOBUF_IO_ZERO_COPY_STREAM_IMPL_H

#include <google/protobuf/io/zero_copy_stream_impl_lite.h>
#include <iosfwd>

namespace google {
namespace protobuf {
namespace io {

class FileInputStream : public ZeroCopyInputStream
{
public:
	explicit FileInputStream( int fd, int blockSize = -1 );
	virtual ~FileInputStream();
	bool Close();
	void SetCloseOnDelete( bool value ) { copying_stream_.SetCloseOnDelete( value ); }
	int GetErrno() { return copying_stream_.GetErrno(); }
	virtual bool Next( const void **data, int *size );
	virtual void BackUp( int count );
	virtual bool Skip( int count );
	virtual int64 ByteCount() const;

private:
	class CopyingFileInputStream : public CopyingInputStream
	{
	public:
		explicit CopyingFileInputStream( int fd );
		virtual ~CopyingFileInputStream();
		bool Close();
		void SetCloseOnDelete( bool value ) { close_on_delete_ = value; }
		int GetErrno() { return errno_; }
		virtual int Read( void *data, int size );
		virtual int Skip( int count );

	private:
		const int fd_;
		bool close_on_delete_;
		bool is_closed_;
		int errno_;
		bool seek_failed_;
		GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( CopyingFileInputStream );
	};

	CopyingFileInputStream copying_stream_;
	CopyingInputStreamAdaptor adaptor_;
	GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( FileInputStream );
};

class FileOutputStream : public ZeroCopyOutputStream
{
public:
	explicit FileOutputStream( int fd, int blockSize = -1 );
	virtual ~FileOutputStream();
	bool Close();
	bool Flush();
	void SetCloseOnDelete( bool value ) { copying_stream_.SetCloseOnDelete( value ); }
	int GetErrno() { return copying_stream_.GetErrno(); }
	virtual bool Next( void **data, int *size );
	virtual void BackUp( int count );
	virtual int64 ByteCount() const;

private:
	class CopyingFileOutputStream : public CopyingOutputStream
	{
	public:
		explicit CopyingFileOutputStream( int fd );
		virtual ~CopyingFileOutputStream();
		bool Close();
		void SetCloseOnDelete( bool value ) { close_on_delete_ = value; }
		int GetErrno() { return errno_; }
		virtual bool Write( const void *data, int size );

	private:
		const int fd_;
		bool close_on_delete_;
		bool is_closed_;
		int errno_;
		GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( CopyingFileOutputStream );
	};

	CopyingFileOutputStream copying_stream_;
	CopyingOutputStreamAdaptor adaptor_;
	GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( FileOutputStream );
};

class IstreamInputStream : public ZeroCopyInputStream
{
public:
	explicit IstreamInputStream( std::istream *stream, int blockSize = -1 );
	virtual ~IstreamInputStream();
	virtual bool Next( const void **data, int *size );
	virtual void BackUp( int count );
	virtual bool Skip( int count );
	virtual int64 ByteCount() const;

private:
	class CopyingIstreamInputStream : public CopyingInputStream
	{
	public:
		explicit CopyingIstreamInputStream( std::istream *stream );
		virtual ~CopyingIstreamInputStream();
		virtual int Read( void *data, int size );

	private:
		std::istream *stream_;
		GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( CopyingIstreamInputStream );
	};

	CopyingIstreamInputStream copying_stream_;
	CopyingInputStreamAdaptor adaptor_;
	GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( IstreamInputStream );
};

class OstreamOutputStream : public ZeroCopyOutputStream
{
public:
	explicit OstreamOutputStream( std::ostream *stream, int blockSize = -1 );
	virtual ~OstreamOutputStream();
	virtual bool Next( void **data, int *size );
	virtual void BackUp( int count );
	virtual int64 ByteCount() const;

private:
	class CopyingOstreamOutputStream : public CopyingOutputStream
	{
	public:
		explicit CopyingOstreamOutputStream( std::ostream *stream );
		virtual ~CopyingOstreamOutputStream();
		virtual bool Write( const void *data, int size );

	private:
		std::ostream *stream_;
		GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( CopyingOstreamOutputStream );
	};

	CopyingOstreamOutputStream copying_stream_;
	CopyingOutputStreamAdaptor adaptor_;
	GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( OstreamOutputStream );
};

class ConcatenatingInputStream : public ZeroCopyInputStream
{
public:
	ConcatenatingInputStream( ZeroCopyInputStream *const *streams, int count );
	virtual ~ConcatenatingInputStream();
	virtual bool Next( const void **data, int *size );
	virtual void BackUp( int count );
	virtual bool Skip( int count );
	virtual int64 ByteCount() const;

private:
	ZeroCopyInputStream *const *streams_;
	int count_;
	int64 bytes_;
	GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( ConcatenatingInputStream );
};

class LimitingInputStream : public ZeroCopyInputStream
{
public:
	LimitingInputStream( ZeroCopyInputStream *stream, int64 limit );
	virtual ~LimitingInputStream();
	virtual bool Next( const void **data, int *size );
	virtual void BackUp( int count );
	virtual bool Skip( int count );
	virtual int64 ByteCount() const;

private:
	ZeroCopyInputStream *stream_;
	int64 limit_;
	GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( LimitingInputStream );
};

}
}
}
#endif
