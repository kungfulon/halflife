#ifndef GOOGLE_PROTOBUF_TEXT_FORMAT_H
#define GOOGLE_PROTOBUF_TEXT_FORMAT_H

#include <google/protobuf/message.h>

namespace google {
namespace protobuf {

namespace io {
class ErrorCollector;
}

class TextFormat
{
public:
	static bool Parse( io::ZeroCopyInputStream *input, Message *output );
	static bool Merge( io::ZeroCopyInputStream *input, Message *output );
	static bool ParseFromString( const string &input, Message *output );
	static bool MergeFromString( const string &input, Message *output );
	static bool Print( const Message &message, io::ZeroCopyOutputStream *output );
	static bool PrintUnknownFields( const UnknownFieldSet &fields, io::ZeroCopyOutputStream *output );
	static bool PrintToString( const Message &message, string *output );
	static bool PrintUnknownFieldsToString( const UnknownFieldSet &fields, string *output );
	static void PrintFieldValueToString( const Message &message, const FieldDescriptor *field, int index, string *output );
	static bool ParseFieldValueFromString( const string &input, const FieldDescriptor *field, Message *output );

	class Printer
	{
	public:
		Printer();
		~Printer();
		bool Print( const Message &message, io::ZeroCopyOutputStream *output );
		bool PrintUnknownFields( const UnknownFieldSet &fields, io::ZeroCopyOutputStream *output );
		bool PrintToString( const Message &message, string *output );
		bool PrintUnknownFieldsToString( const UnknownFieldSet &fields, string *output );
		void PrintFieldValueToString( const Message &message, const FieldDescriptor *field, int index, string *output );

		void SetInitialIndentLevel( int level ) { initial_indent_level_ = level; }
		void SetSingleLineMode( bool enabled ) { single_line_mode_ = enabled; }
		void SetUseShortRepeatedPrimitives( bool enabled ) { short_repeated_primitives_ = enabled; }
		void SetUseUtf8StringEscaping( bool enabled ) { utf8_string_escaping_ = enabled; }

	private:
		class TextGenerator;
		void Print( const Message &message, TextGenerator &generator );
		void PrintUnknownFields( const UnknownFieldSet &fields, TextGenerator &generator );
		void PrintField( const Message &, const Reflection *, const FieldDescriptor *, TextGenerator & );
		void PrintShortRepeatedField( const Message &, const Reflection *, const FieldDescriptor *, TextGenerator & );
		void PrintFieldName( const Message &, const Reflection *, const FieldDescriptor *, TextGenerator & );
		void PrintFieldValue( const Message &, const Reflection *, const FieldDescriptor *, int, TextGenerator & );

		int initial_indent_level_;
		bool single_line_mode_;
		bool short_repeated_primitives_;
		bool utf8_string_escaping_;
		GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( Printer );
	};

	class Parser
	{
	public:
		Parser();
		~Parser();
		bool Parse( io::ZeroCopyInputStream *input, Message *output );
		bool Merge( io::ZeroCopyInputStream *input, Message *output );
		bool ParseFromString( const string &input, Message *output );
		bool MergeFromString( const string &input, Message *output );
		bool ParseFieldValueFromString( const string &input, const FieldDescriptor *field, Message *output );

		void RecordErrorsTo( io::ErrorCollector *collector ) { error_collector_ = collector; }
		void AllowPartialMessage( bool enabled ) { allow_partial_ = enabled; }

	private:
		class ParserImpl;
		bool MergeUsingImpl( io::ZeroCopyInputStream *input, Message *output, ParserImpl *parser );
		io::ErrorCollector *error_collector_;
		bool allow_partial_;
		GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( Parser );
	};

private:
	GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( TextFormat );
};

}
}
#endif
