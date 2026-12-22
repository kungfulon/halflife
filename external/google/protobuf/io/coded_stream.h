#ifndef GOOGLE_PROTOBUF_IO_CODED_STREAM_H
#define GOOGLE_PROTOBUF_IO_CODED_STREAM_H

#include <google/protobuf/stubs/common.h>
#include <string.h>

namespace google {
namespace protobuf {
inline void STLStringResizeUninitialized( string *s, size_t size );
inline char *string_as_array( string *s );

class DescriptorPool;
class MessageFactory;

namespace io {
class ZeroCopyInputStream;
class ZeroCopyOutputStream;

class CodedInputStream
{
public:
	explicit CodedInputStream( ZeroCopyInputStream *input );
	CodedInputStream( const uint8 *buffer, int size );
	~CodedInputStream();

	bool Skip( int count );
	bool GetDirectBufferPointer( const void **data, int *size );
	void GetDirectBufferPointerInline( const void **data, int *size );
	bool ReadRaw( void *data, int size );
	bool ReadString( string *value, int size );
	bool InternalReadStringInline( string *value, int size );
	bool ReadLittleEndian32( uint32 *value );
	bool ReadLittleEndian64( uint64 *value );
	static const uint8 *ReadLittleEndian32FromArray( const uint8 *p, uint32 *value );
	static const uint8 *ReadLittleEndian64FromArray( const uint8 *p, uint64 *value );
	bool ReadVarint32( uint32 *value );
	bool ReadVarint64( uint64 *value );
	uint32 ReadTag();
	bool ExpectTag( uint32 expected );
	static const uint8 *ExpectTagFromArray( const uint8 *p, uint32 tag );
	bool ExpectAtEnd();
	bool LastTagWas( uint32 tag );
	bool ConsumedEntireMessage();

	typedef int Limit;
	Limit PushLimit( int byteLimit );
	void PopLimit( Limit limit );
	int BytesUntilLimit();
	void SetTotalBytesLimit( int total, int warning );
	void SetRecursionLimit( int limit );
	bool IncrementRecursionDepth();
	void DecrementRecursionDepth();
	void SetExtensionRegistry( DescriptorPool *pool, MessageFactory *factory );
	const DescriptorPool *GetExtensionPool();
	MessageFactory *GetExtensionFactory();

private:
	GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( CodedInputStream );
	ZeroCopyInputStream *input_;
	const uint8 *buffer_;
	const uint8 *buffer_end_;
	int total_bytes_read_;
	int overflow_bytes_;
	uint32 last_tag_;
	bool legitimate_message_end_;
	bool aliasing_enabled_;
	Limit current_limit_;
	int buffer_size_after_limit_;
	int total_bytes_limit_;
	int total_bytes_warning_threshold_;
	int recursion_depth_;
	int recursion_limit_;
	const DescriptorPool *extension_pool_;
	MessageFactory *extension_factory_;

	void Advance( int count );
	void BackUpInputToCurrentPosition();
	void RecomputeBufferLimits();
	void PrintTotalBytesLimitError();
	bool Refresh();
	bool ReadVarint32Fallback( uint32 *value );
	bool ReadVarint64Fallback( uint64 *value );
	bool ReadVarint32Slow( uint32 *value );
	bool ReadVarint64Slow( uint64 *value );
	bool ReadLittleEndian32Fallback( uint32 *value );
	bool ReadLittleEndian64Fallback( uint64 *value );
	uint32 ReadTagFallback();
	uint32 ReadTagSlow();
	bool ReadStringFallback( string *value, int size );
	int BufferSize() const;

	static const int kDefaultTotalBytesLimit = 64 * 1024 * 1024;
	static const int kDefaultTotalBytesWarningThreshold = 32 * 1024 * 1024;
	static const int kDefaultRecursionLimit = 64;
};

class CodedOutputStream
{
public:
	explicit CodedOutputStream( ZeroCopyOutputStream *output );
	~CodedOutputStream();
	bool Skip( int count );
	bool GetDirectBufferPointer( void **data, int *size );
	uint8 *GetDirectBufferForNBytesAndAdvance( int n );
	void WriteRaw( const void *data, int size );
	static uint8 *WriteRawToArray( const void *data, int size, uint8 *p );
	void WriteString( const string &value );
	static uint8 *WriteStringToArray( const string &value, uint8 *p );
	void WriteLittleEndian32( uint32 value );
	static uint8 *WriteLittleEndian32ToArray( uint32 value, uint8 *p );
	void WriteLittleEndian64( uint64 value );
	static uint8 *WriteLittleEndian64ToArray( uint64 value, uint8 *p );
	void WriteVarint32( uint32 value );
	static uint8 *WriteVarint32ToArray( uint32 value, uint8 *p );
	void WriteVarint64( uint64 value );
	static uint8 *WriteVarint64ToArray( uint64 value, uint8 *p );
	void WriteVarint32SignExtended( int32 value );
	static uint8 *WriteVarint32SignExtendedToArray( int32 value, uint8 *p );
	void WriteTag( uint32 tag );
	static uint8 *WriteTagToArray( uint32 tag, uint8 *p );
	static int VarintSize32( uint32 value );
	static int VarintSize64( uint64 value );
	static int VarintSize32SignExtended( int32 value );
	int ByteCount() const;
	bool HadError() const { return had_error_; }

private:
	GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( CodedOutputStream );
	ZeroCopyOutputStream *output_;
	uint8 *buffer_;
	int buffer_size_;
	int total_bytes_;
	bool had_error_;
	void Advance( int n );
	bool Refresh();
	static uint8 *WriteVarint32FallbackToArray( uint32 value, uint8 *p );
	static uint8 *WriteVarint32FallbackToArrayInline( uint32 value, uint8 *p );
	static uint8 *WriteVarint64ToArrayInline( uint64 value, uint8 *p );
	static int VarintSize32Fallback( uint32 value );
};

inline __attribute__((always_inline)) bool CodedInputStream::InternalReadStringInline( string *value, int size )
{
	if ( size < 0 )
		return false;
	if ( size <= BufferSize() )
	{
		STLStringResizeUninitialized( value, size );
		memcpy( string_as_array( value ), buffer_, size );
		Advance( size );
		return true;
	}
	return ReadStringFallback( value, size );
}

inline bool CodedInputStream::ReadVarint32( uint32 *value )
{
	if ( __builtin_expect( buffer_ < buffer_end_, 1 ) && *buffer_ < 0x80 )
	{
		*value = *buffer_;
		Advance( 1 );
		return true;
	}
	return ReadVarint32Fallback( value );
}

inline bool CodedInputStream::ReadVarint64( uint64 *value )
{
	if ( __builtin_expect( buffer_ < buffer_end_, 1 ) && *buffer_ < 0x80 )
	{
		*value = *buffer_;
		Advance( 1 );
		return true;
	}
	return ReadVarint64Fallback( value );
}

inline bool CodedInputStream::ReadLittleEndian32( uint32 *value )
{
	if ( __builtin_expect( BufferSize() >= sizeof( *value ), 1 ) )
	{
		memcpy( value, buffer_, sizeof( *value ) );
		Advance( sizeof( *value ) );
		return true;
	}
	return ReadLittleEndian32Fallback( value );
}

inline const uint8 *CodedInputStream::ReadLittleEndian32FromArray( const uint8 *p, uint32 *value )
{
	memcpy( value, p, sizeof( *value ) );
	return p + sizeof( *value );
}

inline bool CodedInputStream::ReadLittleEndian64( uint64 *value )
{
	if ( __builtin_expect( BufferSize() >= sizeof( *value ), 1 ) )
	{
		memcpy( value, buffer_, sizeof( *value ) );
		Advance( sizeof( *value ) );
		return true;
	}
	return ReadLittleEndian64Fallback( value );
}

inline const uint8 *CodedInputStream::ReadLittleEndian64FromArray( const uint8 *p, uint64 *value )
{
	memcpy( value, p, sizeof( *value ) );
	return p + sizeof( *value );
}

inline __attribute__((always_inline)) uint32 CodedInputStream::ReadTag()
{
	if ( __builtin_expect( buffer_ < buffer_end_, 1 ) && *buffer_ < 0x80 )
	{
		last_tag_ = *buffer_;
		Advance( 1 );
		return last_tag_;
	}
	return last_tag_ = ReadTagFallback();
}

inline __attribute__((always_inline)) bool CodedInputStream::ExpectTag( uint32 tag )
{
	if ( tag < 128 )
	{
		if ( __builtin_expect( buffer_ < buffer_end_, 1 ) && *buffer_ == tag )
		{
			Advance( 1 );
			return true;
		}
		return false;
	}
	else if ( tag < 16384 )
	{
		if ( __builtin_expect( BufferSize() >= 2, 1 ) && buffer_[0] == static_cast<uint8>( tag | 0x80 ) &&
			buffer_[1] == static_cast<uint8>( tag >> 7 ) )
		{
			Advance( 2 );
			return true;
		}
		return false;
	}
	return false;
}

inline bool CodedInputStream::ExpectAtEnd()
{
	if ( buffer_ == buffer_end_ && buffer_size_after_limit_ )
	{
		last_tag_ = 0;
		legitimate_message_end_ = true;
		return true;
	}
	return false;
}

inline bool CodedInputStream::LastTagWas( uint32 tag )
{
	return last_tag_ == tag;
}

inline bool CodedInputStream::ConsumedEntireMessage()
{
	return legitimate_message_end_;
}

inline uint8 *CodedOutputStream::WriteLittleEndian32ToArray( uint32 value, uint8 *p )
{
	memcpy( p, &value, sizeof( value ) );
	return p + sizeof( value );
}

inline uint8 *CodedOutputStream::WriteLittleEndian64ToArray( uint64 value, uint8 *p )
{
	memcpy( p, &value, sizeof( value ) );
	return p + sizeof( value );
}

inline uint8 *CodedOutputStream::WriteVarint32ToArray( uint32 value, uint8 *p )
{
	if ( value < 128 )
	{
		p[0] = value;
		return p + 1;
	}
	return WriteVarint32FallbackToArray( value, p );
}

inline void CodedOutputStream::WriteVarint32SignExtended( int32 value )
{
	if ( value < 0 )
		WriteVarint64( value );
	else
		WriteVarint32( value );
}

inline uint8 *CodedOutputStream::WriteVarint32SignExtendedToArray( int32 value, uint8 *p )
{
	if ( value < 0 )
		return WriteVarint64ToArray( value, p );
	return WriteVarint32ToArray( value, p );
}

inline void CodedOutputStream::WriteTag( uint32 tag )
{
	WriteVarint32( tag );
}

inline __attribute__((always_inline)) uint8 *CodedOutputStream::WriteTagToArray( uint32 tag, uint8 *p )
{
	if ( tag < 128 )
	{
		p[0] = tag;
		return p + 1;
	}
	if ( tag < ( 1u << 14 ) )
	{
		p[0] = tag | 0x80;
		p[1] = tag >> 7;
		return p + 2;
	}
	return WriteVarint32FallbackToArray( tag, p );
}

inline int CodedOutputStream::VarintSize32( uint32 value )
{
	if ( value < 0x80 )
		return 1;
	return VarintSize32Fallback( value );
}

inline int CodedOutputStream::VarintSize32SignExtended( int32 value )
{
	if ( value < 0 )
		return 10;
	return VarintSize32( value );
}

inline void CodedOutputStream::WriteString( const string &value )
{
	WriteRaw( value.data(), value.size() );
}

inline uint8 *CodedOutputStream::WriteStringToArray( const string &value, uint8 *p )
{
	return WriteRawToArray( value.data(), value.size(), p );
}

inline void CodedInputStream::Advance( int count )
{
	buffer_ += count;
}

inline bool CodedInputStream::IncrementRecursionDepth()
{
	return ++recursion_depth_ <= recursion_limit_;
}

inline void CodedInputStream::DecrementRecursionDepth()
{
	if ( recursion_depth_ > 0 )
		--recursion_depth_;
}

inline int CodedInputStream::BufferSize() const
{
	return buffer_end_ - buffer_;
}

inline uint8 *CodedOutputStream::GetDirectBufferForNBytesAndAdvance( int n )
{
	if ( buffer_size_ < n )
		return NULL;
	uint8 *start = buffer_;
	Advance( n );
	return start;
}

inline int CodedOutputStream::ByteCount() const
{
	return total_bytes_ - buffer_size_;
}

inline void CodedOutputStream::Advance( int n )
{
	buffer_ += n;
	buffer_size_ -= n;
}

inline const DescriptorPool *CodedInputStream::GetExtensionPool()
{
	return extension_pool_;
}

inline MessageFactory *CodedInputStream::GetExtensionFactory()
{
	return extension_factory_;
}

inline CodedInputStream::CodedInputStream( ZeroCopyInputStream *input ) :
	input_( input ), buffer_( NULL ), buffer_end_( NULL ), total_bytes_read_( 0 ),
	overflow_bytes_( 0 ), last_tag_( 0 ), legitimate_message_end_( false ), aliasing_enabled_( false ),
	current_limit_( kint32max ), buffer_size_after_limit_( 0 ), total_bytes_limit_( kDefaultTotalBytesLimit ),
	total_bytes_warning_threshold_( kDefaultTotalBytesWarningThreshold ), recursion_depth_( 0 ),
	recursion_limit_( kDefaultRecursionLimit ), extension_pool_( NULL ), extension_factory_( NULL )
{
	Refresh();
}

inline CodedInputStream::CodedInputStream( const uint8 *buffer, int size ) :
	input_( NULL ), buffer_( buffer ), buffer_end_( buffer + size ), total_bytes_read_( size ),
	overflow_bytes_( 0 ), last_tag_( 0 ), legitimate_message_end_( false ), aliasing_enabled_( false ),
	current_limit_( size ), buffer_size_after_limit_( 0 ), total_bytes_limit_( kDefaultTotalBytesLimit ),
	total_bytes_warning_threshold_( kDefaultTotalBytesWarningThreshold ), recursion_depth_( 0 ),
	recursion_limit_( kDefaultRecursionLimit ), extension_pool_( NULL ), extension_factory_( NULL )
{
}

inline CodedInputStream::~CodedInputStream()
{
	if ( input_ )
		BackUpInputToCurrentPosition();
}

}
}
}

#include <google/protobuf/stubs/stl_util-inl.h>
#endif
