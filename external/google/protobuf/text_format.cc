#include <google/protobuf/text_format.h>
#include <google/protobuf/descriptor.h>
#include <google/protobuf/descriptor.pb.h>
#include <google/protobuf/unknown_field_set.h>
#include <google/protobuf/io/tokenizer.h>
#include <google/protobuf/io/zero_copy_stream_impl_lite.h>
#include <google/protobuf/stubs/strutil.h>
#include <cstdio>
#include <cstring>
#include <limits>

namespace google {
namespace protobuf {

using io::Tokenizer;

string Message::DebugString() const
{
	string result;
	TextFormat::PrintToString( *this, &result );
	return result;
}

string Message::ShortDebugString() const
{
	string result;
	TextFormat::Printer printer;
	printer.SetSingleLineMode( true );
	printer.PrintToString( *this, &result );
	if ( result.size() > 0 && result[result.size() - 1] == ' ' )
		result.resize( result.size() - 1 );
	return result;
}

string Message::Utf8DebugString() const
{
	string result;
	TextFormat::Printer printer;
	printer.SetUseUtf8StringEscaping( true );
	printer.PrintToString( *this, &result );
	return result;
}

void Message::PrintDebugString() const
{
	printf( "%s", DebugString().c_str() );
}

#define REQUIRE_TOKEN( expr ) if ( expr ) {} else return false

class TextFormat::Parser::ParserImpl
{
public:
	enum SingularOverwritePolicy
	{
		ALLOW_SINGULAR_OVERWRITES,
		FORBID_SINGULAR_OVERWRITES
	};

	ParserImpl( const Descriptor *root, io::ZeroCopyInputStream *input, io::ErrorCollector *collector, SingularOverwritePolicy policy ) :
		error_collector_( collector ), tokenizer_errors_( this ), tokenizer_( input, &tokenizer_errors_ ),
		root_( root ), policy_( policy ), had_errors_( false )
	{
		tokenizer_.set_allow_f_after_float( true );
		tokenizer_.set_comment_style( Tokenizer::SH_COMMENT_STYLE );
		tokenizer_.Next();
	}

	~ParserImpl()
	{
	}

	bool Parse( Message *message )
	{
		for ( ;; )
		{
			if ( LookingAtType( Tokenizer::TYPE_END ) )
				return !had_errors_;
			REQUIRE_TOKEN( ConsumeField( message ) );
		}
	}

	bool ParseField( const FieldDescriptor *field, Message *message )
	{
		bool success;
		if ( field->cpp_type() == FieldDescriptor::CPPTYPE_MESSAGE )
			success = ConsumeFieldMessage( message, message->GetReflection(), field );
		else
			success = ConsumeFieldValue( message, message->GetReflection(), field );
		return success && LookingAtType( Tokenizer::TYPE_END );
	}

	void ReportError( int line, int column, const string &message )
	{
		had_errors_ = true;
		if ( error_collector_ == NULL )
		{
			if ( line >= 0 )
			{
#line 169 "google/protobuf/text_format.cc"
				GOOGLE_LOG( ERROR ) << "Error parsing text-format " << root_->full_name()
					<< ": " << line + 1 << ":" << column + 1 << ": " << message;
			}
			else
			{
#line 174
				GOOGLE_LOG( ERROR ) << "Error parsing text-format " << root_->full_name() << ": " << message;
			}
		}
		else
		{
			error_collector_->AddError( line, column, message );
		}
	}

	void ReportWarning( int line, int column, const string &message )
	{
		if ( error_collector_ == NULL )
		{
			if ( line >= 0 )
			{
#line 186 "google/protobuf/text_format.cc"
				GOOGLE_LOG( WARNING ) << "Warning parsing text-format " << root_->full_name()
					<< ": " << line + 1 << ":" << column + 1 << ": " << message;
			}
			else
			{
#line 191
				GOOGLE_LOG( WARNING ) << "Warning parsing text-format " << root_->full_name() << ": " << message;
			}
		}
		else
		{
			error_collector_->AddWarning( line, column, message );
		}
	}

private:
	void ReportError( const string &message )
	{
		ReportError( tokenizer_.current().line, tokenizer_.current().column, message );
	}

	void ReportWarning( const string &message )
	{
		ReportWarning( tokenizer_.current().line, tokenizer_.current().column, message );
	}

	bool ConsumeMessage( Message *message, string end )
	{
		while ( !LookingAt( ">" ) && !LookingAt( "}" ) )
		{
			REQUIRE_TOKEN( ConsumeField( message ) );
		}
		REQUIRE_TOKEN( Consume( end ) );
		return true;
	}

	bool ConsumeField( Message *message )
	{
		const Reflection *reflection = message->GetReflection();
		const Descriptor *descriptor = message->GetDescriptor();
		string name;
		const FieldDescriptor *field = NULL;
		if ( TryConsume( "[" ) )
		{
			REQUIRE_TOKEN( ConsumeIdentifier( &name ) );
			while ( TryConsume( "." ) )
			{
				string part;
				REQUIRE_TOKEN( ConsumeIdentifier( &part ) );
				name += ".";
				name += part;
			}
			REQUIRE_TOKEN( Consume( "]" ) );
			field = reflection->FindKnownExtensionByName( name );
			if ( !field )
			{
				ReportError( "Extension \"" + name + "\" is not defined or is not an extension of \"" + descriptor->full_name() + "\"." );
				return false;
			}
		}
		else
		{
			REQUIRE_TOKEN( ConsumeIdentifier( &name ) );
			field = descriptor->FindFieldByName( name );
			if ( !field )
			{
				string lower = name;
				LowerString( &lower );
				field = descriptor->FindFieldByName( lower );
				if ( field && field->type() != FieldDescriptor::TYPE_GROUP )
					field = NULL;
			}
			if ( field && field->type() == FieldDescriptor::TYPE_GROUP && field->message_type()->name() != name )
				field = NULL;
			if ( !field )
			{
				ReportError( "Message type \"" + descriptor->full_name() + "\" has no field named \"" + name + "\"." );
				return false;
			}
		}

		if ( policy_ == FORBID_SINGULAR_OVERWRITES && !field->is_repeated() && reflection->HasField( *message, field ) )
		{
			ReportError( "Non-repeated field \"" + name + "\" is specified multiple times." );
			return false;
		}

		if ( field->cpp_type() == FieldDescriptor::CPPTYPE_MESSAGE )
		{
			TryConsume( ":" );
			REQUIRE_TOKEN( ConsumeFieldMessage( message, reflection, field ) );
		}
		else
		{
			REQUIRE_TOKEN( Consume( ":" ) );
			REQUIRE_TOKEN( ConsumeFieldValue( message, reflection, field ) );
		}
		if ( field->options().deprecated() )
			ReportWarning( "text format contains deprecated field \"" + name + "\"" );
		return true;
	}

	bool ConsumeFieldMessage( Message *message, const Reflection *reflection, const FieldDescriptor *field )
	{
		string end;
		if ( TryConsume( "<" ) )
		{
			end = ">";
		}
		else
		{
			REQUIRE_TOKEN( Consume( "{" ) );
			end = "}";
		}

		if ( field->is_repeated() )
		{
			REQUIRE_TOKEN( ConsumeMessage( reflection->AddMessage( message, field ), end ) );
		}
		else
		{
			REQUIRE_TOKEN( ConsumeMessage( reflection->MutableMessage( message, field ), end ) );
		}
		return true;
	}

	bool ConsumeFieldValue( Message *message, const Reflection *reflection, const FieldDescriptor *field )
	{
		switch ( field->cpp_type() )
		{
		case FieldDescriptor::CPPTYPE_INT32:
		{
			int64 value;
			REQUIRE_TOKEN( ConsumeSignedInteger( &value, kint32max ) );
			if ( field->is_repeated() )
				reflection->AddInt32( message, field, value );
			else
				reflection->SetInt32( message, field, value );
			break;
		}
		case FieldDescriptor::CPPTYPE_UINT32:
		{
			uint64 value;
			REQUIRE_TOKEN( ConsumeUnsignedInteger( &value, kuint32max ) );
			if ( field->is_repeated() )
				reflection->AddUInt32( message, field, value );
			else
				reflection->SetUInt32( message, field, value );
			break;
		}
		case FieldDescriptor::CPPTYPE_INT64:
		{
			int64 value;
			REQUIRE_TOKEN( ConsumeSignedInteger( &value, kint64max ) );
			if ( field->is_repeated() )
				reflection->AddInt64( message, field, value );
			else
				reflection->SetInt64( message, field, value );
			break;
		}
		case FieldDescriptor::CPPTYPE_UINT64:
		{
			uint64 value;
			REQUIRE_TOKEN( ConsumeUnsignedInteger( &value, kuint64max ) );
			if ( field->is_repeated() )
				reflection->AddUInt64( message, field, value );
			else
				reflection->SetUInt64( message, field, value );
			break;
		}
		case FieldDescriptor::CPPTYPE_FLOAT:
		{
			double value;
			REQUIRE_TOKEN( ConsumeDouble( &value ) );
			if ( field->is_repeated() )
				reflection->AddFloat( message, field, value );
			else
				reflection->SetFloat( message, field, value );
			break;
		}
		case FieldDescriptor::CPPTYPE_DOUBLE:
		{
			double value;
			REQUIRE_TOKEN( ConsumeDouble( &value ) );
			if ( field->is_repeated() )
				reflection->AddDouble( message, field, value );
			else
				reflection->SetDouble( message, field, value );
			break;
		}
		case FieldDescriptor::CPPTYPE_STRING:
		{
			string value;
			REQUIRE_TOKEN( ConsumeString( &value ) );
			if ( field->is_repeated() )
				reflection->AddString( message, field, value );
			else
				reflection->SetString( message, field, value );
			break;
		}
		case FieldDescriptor::CPPTYPE_BOOL:
		{
			string name;
			REQUIRE_TOKEN( ConsumeIdentifier( &name ) );
			if ( name == "true" )
			{
				if ( field->is_repeated() )
					reflection->AddBool( message, field, true );
				else
					reflection->SetBool( message, field, true );
			}
			else if ( name == "false" )
			{
				if ( field->is_repeated() )
					reflection->AddBool( message, field, false );
				else
					reflection->SetBool( message, field, false );
			}
			else
			{
				ReportError( "Invalid value for boolean field \"" + field->name() + "\". Value: \"" + name + "\"." );
				return false;
			}
			break;
		}
		case FieldDescriptor::CPPTYPE_ENUM:
		{
			string name;
			REQUIRE_TOKEN( ConsumeIdentifier( &name ) );
			const EnumDescriptor *type = field->enum_type();
			const EnumValueDescriptor *value = type->FindValueByName( name );
			if ( !value )
			{
				ReportError( "Unknown enumeration value of \"" + name + "\" for field \"" + field->name() + "\"." );
				return false;
			}
			if ( field->is_repeated() )
				reflection->AddEnum( message, field, value );
			else
				reflection->SetEnum( message, field, value );
			break;
		}
		case FieldDescriptor::CPPTYPE_MESSAGE:
#line 437
			GOOGLE_LOG( FATAL ) << "Reached an unintended state: CPPTYPE_MESSAGE";
			break;
		}
		return true;
	}

	bool LookingAt( const string &text )
	{
		return tokenizer_.current().text == text;
	}

	bool LookingAtType( Tokenizer::TokenType type )
	{
		return tokenizer_.current().type == type;
	}

	bool ConsumeIdentifier( string *value )
	{
		if ( !LookingAtType( Tokenizer::TYPE_IDENTIFIER ) )
		{
			ReportError( "Expected identifier." );
			return false;
		}
		*value = tokenizer_.current().text;
		tokenizer_.Next();
		return true;
	}

	bool ConsumeString( string *value )
	{
		if ( !LookingAtType( Tokenizer::TYPE_STRING ) )
		{
			ReportError( "Expected string." );
			return false;
		}
		value->clear();
		while ( LookingAtType( Tokenizer::TYPE_STRING ) )
		{
			Tokenizer::ParseStringAppend( tokenizer_.current().text, value );
			tokenizer_.Next();
		}
		return true;
	}

	bool ConsumeUnsignedInteger( uint64 *value, uint64 max_value )
	{
		if ( !LookingAtType( Tokenizer::TYPE_INTEGER ) )
		{
			ReportError( "Expected integer." );
			return false;
		}
		if ( !Tokenizer::ParseInteger( tokenizer_.current().text, max_value, value ) )
		{
			ReportError( "Integer out of range." );
			return false;
		}
		tokenizer_.Next();
		return true;
	}

	bool ConsumeSignedInteger( int64 *value, uint64 max_value )
	{
		bool negative = false;
		if ( TryConsume( "-" ) )
		{
			negative = true;
			++max_value;
		}
		uint64 magnitude;
		REQUIRE_TOKEN( ConsumeUnsignedInteger( &magnitude, max_value ) );
		*value = magnitude;
		if ( negative )
			*value = -*value;
		return true;
	}

	bool ConsumeDouble( double *value )
	{
		bool negative = false;
		if ( TryConsume( "-" ) )
			negative = true;

		if ( LookingAtType( Tokenizer::TYPE_INTEGER ) )
		{
			uint64 integer;
			REQUIRE_TOKEN( ConsumeUnsignedInteger( &integer, kuint64max ) );
			*value = integer;
		}
		else if ( LookingAtType( Tokenizer::TYPE_FLOAT ) )
		{
			*value = Tokenizer::ParseFloat( tokenizer_.current().text );
			tokenizer_.Next();
		}
		else if ( LookingAtType( Tokenizer::TYPE_IDENTIFIER ) )
		{
			string text = tokenizer_.current().text;
			LowerString( &text );
			if ( text == "inf" || text == "infinity" )
			{
				*value = std::numeric_limits<double>::infinity();
				tokenizer_.Next();
			}
			else if ( text == "nan" )
			{
				*value = std::numeric_limits<double>::quiet_NaN();
				tokenizer_.Next();
			}
			else
			{
				ReportError( "Expected double." );
				return false;
			}
		}
		else
		{
			ReportError( "Expected double." );
			return false;
		}
		if ( negative )
			*value = -*value;
		return true;
	}

	bool Consume( const string &text )
	{
		const string &current = tokenizer_.current().text;
		if ( current != text )
		{
			ReportError( "Expected \"" + text + "\", found \"" + current + "\"." );
			return false;
		}
		tokenizer_.Next();
		return true;
	}

	bool TryConsume( const string &text )
	{
		if ( tokenizer_.current().text == text )
		{
			tokenizer_.Next();
			return true;
		}
		return false;
	}

	class ParserErrorCollector : public io::ErrorCollector
	{
	public:
		explicit ParserErrorCollector( ParserImpl *parser ) : parser_( parser ) {}
		virtual ~ParserErrorCollector() {}
		virtual void AddError( int line, int column, const string &message )
		{
			parser_->ReportError( line, column, message );
		}
		virtual void AddWarning( int line, int column, const string &message )
		{
			parser_->ReportWarning( line, column, message );
		}

	private:
		ParserImpl *parser_;
	};

	io::ErrorCollector *error_collector_;
	ParserErrorCollector tokenizer_errors_;
	Tokenizer tokenizer_;
	const Descriptor *root_;
	SingularOverwritePolicy policy_;
	bool had_errors_;
};

#undef REQUIRE_TOKEN

class TextFormat::Printer::TextGenerator
{
public:
	TextGenerator( io::ZeroCopyOutputStream *output, int initial_indent_level ) :
		output_( output ), buffer_( NULL ), buffer_size_( 0 ), at_start_of_line_( true ),
		failed_( false ), indent_( "" ), initial_indent_level_( initial_indent_level )
	{
		indent_.resize( 2 * initial_indent_level_, ' ' );
	}

	~TextGenerator()
	{
		if ( buffer_size_ > 0 )
			output_->BackUp( buffer_size_ );
	}

	void Indent()
	{
		indent_ += "  ";
	}

	void Outdent()
	{
		if ( indent_.empty() || indent_.size() < 2 * initial_indent_level_ )
		{
#line 681
			GOOGLE_LOG( DFATAL ) << " Outdent() without matching Indent().";
			return;
		}
		indent_.resize( indent_.size() - 2 );
	}

	void Print( const string &s ) { Print( s.data(), s.size() ); }
	void Print( const char *s ) { Print( s, strlen( s ) ); }
	void Print( const char *s, int size )
	{
		int start = 0;
		for ( int i = 0; i < size; ++i )
		{
			if ( s[i] == '\n' )
			{
				Write( s + start, i - start + 1 );
				start = i + 1;
				at_start_of_line_ = true;
			}
		}
		Write( s + start, size - start );
	}

	bool failed() const { return failed_; }

private:
	void Write( const char *s, int size )
	{
		if ( failed_ )
			return;
		if ( size == 0 )
			return;

		if ( at_start_of_line_ )
		{
			at_start_of_line_ = false;
			Write( indent_.data(), indent_.size() );
			if ( failed_ )
				return;
		}

		while ( buffer_size_ < size )
		{
			memcpy( buffer_, s, buffer_size_ );
			s += buffer_size_;
			size -= buffer_size_;

			void *data;
			failed_ = !output_->Next( &data, &buffer_size_ );
			if ( failed_ )
				return;
			buffer_ = static_cast<char *>( data );
		}
		memcpy( buffer_, s, size );
		buffer_ += size;
		buffer_size_ -= size;
	}

	io::ZeroCopyOutputStream *output_;
	char *buffer_;
	int buffer_size_;
	bool at_start_of_line_;
	bool failed_;
	string indent_;
	int initial_indent_level_;
};

TextFormat::Parser::Parser() : error_collector_( NULL ), allow_partial_( false )
{
}

TextFormat::Parser::~Parser()
{
}

bool TextFormat::Parser::Parse( io::ZeroCopyInputStream *input, Message *output )
{
	output->Clear();
	ParserImpl impl( output->GetDescriptor(), input, error_collector_, ParserImpl::FORBID_SINGULAR_OVERWRITES );
	return MergeUsingImpl( input, output, &impl );
}

bool TextFormat::Parser::ParseFromString( const string &input, Message *output )
{
	io::ArrayInputStream stream( input.data(), input.size() );
	return Parse( &stream, output );
}

bool TextFormat::Parser::Merge( io::ZeroCopyInputStream *input, Message *output )
{
	ParserImpl impl( output->GetDescriptor(), input, error_collector_, ParserImpl::ALLOW_SINGULAR_OVERWRITES );
	return MergeUsingImpl( input, output, &impl );
}

bool TextFormat::Parser::MergeFromString( const string &input, Message *output )
{
	io::ArrayInputStream stream( input.data(), input.size() );
	return Merge( &stream, output );
}

bool TextFormat::Parser::MergeUsingImpl( io::ZeroCopyInputStream *input, Message *output, ParserImpl *parser )
{
	if ( !parser->Parse( output ) )
		return false;
	if ( !allow_partial_ && !output->IsInitialized() )
	{
		std::vector<string> errors;
		output->FindInitializationErrors( &errors );
		parser->ReportError( -1, 0, "Message missing required fields: " + JoinStrings( errors, ", " ) );
		return false;
	}
	return true;
}

bool TextFormat::Parser::ParseFieldValueFromString( const string &input, const FieldDescriptor *field, Message *output )
{
	io::ArrayInputStream stream( input.data(), input.size() );
	ParserImpl impl( output->GetDescriptor(), &stream, error_collector_, ParserImpl::ALLOW_SINGULAR_OVERWRITES );
	return impl.ParseField( field, output );
}

bool TextFormat::Parse( io::ZeroCopyInputStream *input, Message *output )
{
	return Parser().Parse( input, output );
}

bool TextFormat::Merge( io::ZeroCopyInputStream *input, Message *output )
{
	return Parser().Merge( input, output );
}

bool TextFormat::ParseFromString( const string &input, Message *output )
{
	return Parser().ParseFromString( input, output );
}

bool TextFormat::MergeFromString( const string &input, Message *output )
{
	return Parser().MergeFromString( input, output );
}

TextFormat::Printer::Printer() : initial_indent_level_( 0 ), single_line_mode_( false ),
	short_repeated_primitives_( false ), utf8_string_escaping_( false )
{
}

TextFormat::Printer::~Printer()
{
}

bool TextFormat::Printer::PrintToString( const Message &message, string *output )
{
#line 857
	GOOGLE_DCHECK( output ) << "output specified is NULL";
	output->clear();
	io::StringOutputStream stream( output );
	bool success = Print( message, &stream );
	return success;
}

bool TextFormat::Printer::PrintUnknownFieldsToString( const UnknownFieldSet &fields, string *output )
{
#line 870
	GOOGLE_DCHECK( output ) << "output specified is NULL";
	output->clear();
	io::StringOutputStream stream( output );
	return PrintUnknownFields( fields, &stream );
}

bool TextFormat::Printer::Print( const Message &message, io::ZeroCopyOutputStream *output )
{
	TextGenerator generator( output, initial_indent_level_ );
	Print( message, generator );
	return !generator.failed();
}

bool TextFormat::Printer::PrintUnknownFields( const UnknownFieldSet &fields, io::ZeroCopyOutputStream *output )
{
	TextGenerator generator( output, initial_indent_level_ );
	PrintUnknownFields( fields, generator );
	return !generator.failed();
}

void TextFormat::Printer::Print( const Message &message, TextGenerator &generator )
{
	const Reflection *reflection = message.GetReflection();
	std::vector<const FieldDescriptor *> fields;
	reflection->ListFields( message, &fields );
	for ( int i = 0; i < fields.size(); ++i )
		PrintField( message, reflection, fields[i], generator );
	PrintUnknownFields( reflection->GetUnknownFields( message ), generator );
}

void TextFormat::Printer::PrintFieldValueToString( const Message &message, const FieldDescriptor *field, int index, string *output )
{
#line 915
	GOOGLE_DCHECK( output ) << "output specified is NULL";
	output->clear();
	io::StringOutputStream stream( output );
	TextGenerator generator( &stream, initial_indent_level_ );
	PrintFieldValue( message, message.GetReflection(), field, index, generator );
}

void TextFormat::Printer::PrintField( const Message &message, const Reflection *reflection,
	const FieldDescriptor *field, TextGenerator &generator )
{
	if ( short_repeated_primitives_ && field->is_repeated()
		&& field->cpp_type() != FieldDescriptor::CPPTYPE_STRING && field->cpp_type() != FieldDescriptor::CPPTYPE_MESSAGE )
	{
		PrintShortRepeatedField( message, reflection, field, generator );
		return;
	}

	int count = 0;
	if ( field->is_repeated() )
		count = reflection->FieldSize( message, field );
	else if ( reflection->HasField( message, field ) )
		count = 1;

	for ( int i = 0; i < count; ++i )
	{
		PrintFieldName( message, reflection, field, generator );
		if ( field->cpp_type() == FieldDescriptor::CPPTYPE_MESSAGE )
		{
			if ( single_line_mode_ )
			{
				generator.Print( " { " );
			}
			else
			{
				generator.Print( " {\n" );
				generator.Indent();
			}
		}
		else
		{
			generator.Print( ": " );
		}

		int index = i;
		if ( !field->is_repeated() )
			index = -1;
		PrintFieldValue( message, reflection, field, index, generator );

		if ( field->cpp_type() == FieldDescriptor::CPPTYPE_MESSAGE )
		{
			if ( single_line_mode_ )
			{
				generator.Print( "} " );
			}
			else
			{
				generator.Outdent();
				generator.Print( "}\n" );
			}
		}
		else if ( single_line_mode_ )
			generator.Print( " " );
		else
			generator.Print( "\n" );
	}
}

void TextFormat::Printer::PrintShortRepeatedField( const Message &message, const Reflection *reflection,
	const FieldDescriptor *field, TextGenerator &generator )
{
	PrintFieldName( message, reflection, field, generator );
	int count = reflection->FieldSize( message, field );
	generator.Print( ": [" );
	for ( int i = 0; i < count; ++i )
	{
		if ( i > 0 )
			generator.Print( ", " );
		PrintFieldValue( message, reflection, field, i, generator );
	}
	if ( single_line_mode_ )
		generator.Print( "] " );
	else
		generator.Print( "]\n" );
}

void TextFormat::Printer::PrintFieldName( const Message &message, const Reflection *reflection,
	const FieldDescriptor *field, TextGenerator &generator )
{
	if ( field->is_extension() )
	{
		generator.Print( "[" );
		if ( field->containing_type()->options().message_set_wire_format()
			&& field->type() == FieldDescriptor::TYPE_MESSAGE && field->is_optional()
			&& field->extension_scope() == field->message_type() )
			generator.Print( field->message_type()->full_name() );
		else
			generator.Print( field->full_name() );
		generator.Print( "]" );
	}
	else if ( field->type() == FieldDescriptor::TYPE_GROUP )
		generator.Print( field->message_type()->name() );
	else
		generator.Print( field->name() );
}

void TextFormat::Printer::PrintFieldValue( const Message &message, const Reflection *reflection,
	const FieldDescriptor *field, int index, TextGenerator &generator )
{
#line 1035
	GOOGLE_DCHECK( field->is_repeated() || (index == -1) ) << "Index must be -1 for non-repeated fields";
	switch ( field->cpp_type() )
	{
	case FieldDescriptor::CPPTYPE_INT32:
		generator.Print( SimpleItoa( field->is_repeated()
			? reflection->GetRepeatedInt32( message, field, index )
			: reflection->GetInt32( message, field ) ) );
		break;
	case FieldDescriptor::CPPTYPE_INT64:
		generator.Print( SimpleItoa( field->is_repeated()
			? reflection->GetRepeatedInt64( message, field, index )
			: reflection->GetInt64( message, field ) ) );
		break;
	case FieldDescriptor::CPPTYPE_UINT32:
		generator.Print( SimpleItoa( field->is_repeated()
			? reflection->GetRepeatedUInt32( message, field, index )
			: reflection->GetUInt32( message, field ) ) );
		break;
	case FieldDescriptor::CPPTYPE_UINT64:
		generator.Print( SimpleItoa( field->is_repeated()
			? reflection->GetRepeatedUInt64( message, field, index )
			: reflection->GetUInt64( message, field ) ) );
		break;
	case FieldDescriptor::CPPTYPE_FLOAT:
		generator.Print( SimpleFtoa( field->is_repeated()
			? reflection->GetRepeatedFloat( message, field, index )
			: reflection->GetFloat( message, field ) ) );
		break;
	case FieldDescriptor::CPPTYPE_DOUBLE:
		generator.Print( SimpleDtoa( field->is_repeated()
			? reflection->GetRepeatedDouble( message, field, index )
			: reflection->GetDouble( message, field ) ) );
		break;
	case FieldDescriptor::CPPTYPE_STRING:
	{
		string scratch;
		const string &value = field->is_repeated()
			? reflection->GetRepeatedStringReference( message, field, index, &scratch )
			: reflection->GetStringReference( message, field, &scratch );
		generator.Print( "\"" );
		if ( utf8_string_escaping_ )
			generator.Print( strings::Utf8SafeCEscape( value ) );
		else
			generator.Print( CEscape( value ) );
		generator.Print( "\"" );
		break;
	}
	case FieldDescriptor::CPPTYPE_BOOL:
		if ( field->is_repeated() )
			generator.Print( reflection->GetRepeatedBool( message, field, index ) ? "true" : "false" );
		else
			generator.Print( reflection->GetBool( message, field ) ? "true" : "false" );
		break;
	case FieldDescriptor::CPPTYPE_ENUM:
		generator.Print( field->is_repeated()
			? reflection->GetRepeatedEnum( message, field, index )->name()
			: reflection->GetEnum( message, field )->name() );
		break;
	case FieldDescriptor::CPPTYPE_MESSAGE:
		Print( field->is_repeated()
			? reflection->GetRepeatedMessage( message, field, index )
			: reflection->GetMessage( message, field ), generator );
		break;
	}
}

bool TextFormat::Print( const Message &message, io::ZeroCopyOutputStream *output )
{
	return Printer().Print( message, output );
}

bool TextFormat::PrintUnknownFields( const UnknownFieldSet &fields, io::ZeroCopyOutputStream *output )
{
	return Printer().PrintUnknownFields( fields, output );
}

bool TextFormat::PrintToString( const Message &message, string *output )
{
	return Printer().PrintToString( message, output );
}

bool TextFormat::PrintUnknownFieldsToString( const UnknownFieldSet &fields, string *output )
{
	return Printer().PrintUnknownFieldsToString( fields, output );
}

void TextFormat::PrintFieldValueToString( const Message &message, const FieldDescriptor *field, int index, string *output )
{
	Printer().PrintFieldValueToString( message, field, index, output );
}

bool TextFormat::ParseFieldValueFromString( const string &input, const FieldDescriptor *field, Message *output )
{
	return Parser().ParseFieldValueFromString( input, field, output );
}

void TextFormat::Printer::PrintUnknownFields( const UnknownFieldSet &fields, TextGenerator &generator )
{
	char buffer[kFastToBufferSize];
	for ( int i = 0; i < fields.field_count(); ++i )
	{
		const UnknownField &field = fields.field( i );
		string name = SimpleItoa( field.number() );
		switch ( field.type() )
		{
		case UnknownField::TYPE_VARINT:
			generator.Print( name );
			generator.Print( ": " );
			generator.Print( SimpleItoa( field.varint() ) );
			if ( single_line_mode_ )
				generator.Print( " " );
			else
				generator.Print( "\n" );
			break;
		case UnknownField::TYPE_FIXED32:
			generator.Print( name );
			generator.Print( ": 0x" );
			generator.Print( FastHex32ToBuffer( field.fixed32(), buffer ) );
			if ( single_line_mode_ )
				generator.Print( " " );
			else
				generator.Print( "\n" );
			break;
		case UnknownField::TYPE_FIXED64:
			generator.Print( name );
			generator.Print( ": 0x" );
			generator.Print( FastHex64ToBuffer( field.fixed64(), buffer ) );
			if ( single_line_mode_ )
				generator.Print( " " );
			else
				generator.Print( "\n" );
			break;
		case UnknownField::TYPE_LENGTH_DELIMITED:
		{
			generator.Print( name );
			const string &data = field.length_delimited();
			UnknownFieldSet sub;
			if ( !data.empty() && sub.ParseFromString( data ) )
			{
				if ( single_line_mode_ )
				{
					generator.Print( " { " );
				}
				else
				{
					generator.Print( " {\n" );
					generator.Indent();
				}
				PrintUnknownFields( sub, generator );
				if ( single_line_mode_ )
				{
					generator.Print( "} " );
				}
				else
				{
					generator.Outdent();
					generator.Print( "}\n" );
				}
			}
			else
			{
				generator.Print( ": \"" );
				generator.Print( CEscape( data ) );
				generator.Print( "\"" );
				if ( single_line_mode_ )
					generator.Print( " " );
				else
					generator.Print( "\n" );
			}
			break;
		}
		case UnknownField::TYPE_GROUP:
			generator.Print( name );
			if ( single_line_mode_ )
			{
				generator.Print( " { " );
			}
			else
			{
				generator.Print( " {\n" );
				generator.Indent();
			}
			PrintUnknownFields( field.group(), generator );
			if ( single_line_mode_ )
			{
				generator.Print( "} " );
			}
			else
			{
				generator.Outdent();
				generator.Print( "}\n" );
			}
			break;
		}
	}
}

}
}
