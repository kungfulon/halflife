#include <google/protobuf/io/tokenizer.h>
#include <google/protobuf/io/zero_copy_stream.h>
#include <google/protobuf/stubs/strutil.h>

namespace google {
namespace protobuf {
namespace io {

namespace {
struct Whitespace
{
	static bool InClass( char c )
	{
		return c == ' ' || c == '\n' || c == '\t' || c == '\r' || c == '\v' || c == '\f';
	}
};
struct Unprintable
{
	static bool InClass( char c ) { return c < 32 && c > 0; }
};
struct Digit
{
	static bool InClass( char c ) { return c >= '0' && c <= '9'; }
};
struct OctalDigit
{
	static bool InClass( char c ) { return c >= '0' && c <= '7'; }
};
struct HexDigit
{
	static bool InClass( char c )
	{
		return ( c >= '0' && c <= '9' ) || ( c >= 'a' && c <= 'f' ) || ( c >= 'A' && c <= 'F' );
	}
};
struct Letter
{
	static bool InClass( char c )
	{
		return ( c >= 'a' && c <= 'z' ) || ( c >= 'A' && c <= 'Z' ) || c == '_';
	}
};
struct Alphanumeric
{
	static bool InClass( char c )
	{
		return ( c >= 'a' && c <= 'z' ) || ( c >= 'A' && c <= 'Z' ) || ( c >= '0' && c <= '9' ) || c == '_';
	}
};
struct Escape
{
	static bool InClass( char c )
	{
		return c == 'a' || c == 'b' || c == 'f' || c == 'n' || c == 'r' || c == 't' ||
			c == 'v' || c == '\\' || c == '?' || c == '\'' || c == '"';
	}
};

int DigitValue( char c )
{
	if ( c >= '0' && c <= '9' )
		return c - '0';
	if ( c >= 'a' && c <= 'z' )
		return c - 'a' + 10;
	if ( c >= 'A' && c <= 'Z' )
		return c - 'A' + 10;
	return -1;
}

char TranslateEscape( char c )
{
	switch ( c )
	{
	case 'a': return '\a';
	case 'b': return '\b';
	case 'f': return '\f';
	case 'n': return '\n';
	case 'r': return '\r';
	case 't': return '\t';
	case 'v': return '\v';
	case '\\': return '\\';
	case '?': return '?';
	case '\'': return '\'';
	case '"': return '"';
	default: return '?';
	}
}
}

ErrorCollector::~ErrorCollector()
{
}

Tokenizer::Tokenizer( ZeroCopyInputStream *input, ErrorCollector *errors ) :
	input_( input ), errors_( errors ), buffer_( NULL ), buffer_size_( 0 ), buffer_pos_( 0 ),
	read_error_( false ), line_( 0 ), column_( 0 ), token_start_( -1 ),
	allow_f_after_float_( false ), comment_style_( CPP_COMMENT_STYLE )
{
	current_.line = 0;
	current_.column = 0;
	current_.type = TYPE_START;
	Refresh();
}

Tokenizer::~Tokenizer()
{
	if ( buffer_size_ > buffer_pos_ )
		input_->BackUp( buffer_size_ - buffer_pos_ );
}

void Tokenizer::NextChar()
{
	if ( current_char_ == '\n' )
	{
		++line_;
		column_ = 0;
	}
	else if ( current_char_ == '\t' )
	{
		column_ += 8 - column_ % 8;
	}
	else
	{
		++column_;
	}

	++buffer_pos_;
	if ( buffer_pos_ < buffer_size_ )
		current_char_ = buffer_[buffer_pos_];
	else
		Refresh();
}

void Tokenizer::Refresh()
{
	if ( read_error_ )
	{
		current_char_ = 0;
		return;
	}
	if ( token_start_ >= 0 && token_start_ < buffer_size_ )
	{
		current_.text.append( buffer_ + token_start_, buffer_size_ - token_start_ );
		token_start_ = 0;
	}
	const void *data = NULL;
	buffer_ = NULL;
	buffer_pos_ = 0;
	do
	{
		if ( !input_->Next( &data, &buffer_size_ ) )
		{
			buffer_size_ = 0;
			read_error_ = true;
			current_char_ = 0;
			return;
		}
	} while ( !buffer_size_ );
	buffer_ = static_cast<const char *>( data );
	current_char_ = buffer_[0];
}

inline void Tokenizer::StartToken()
{
	token_start_ = buffer_pos_;
	current_.type = TYPE_START;
	current_.text.clear();
	current_.line = line_;
	current_.column = column_;
}

inline void Tokenizer::EndToken()
{
	if ( buffer_pos_ != token_start_ )
		current_.text.append( buffer_ + token_start_, buffer_pos_ - token_start_ );
	token_start_ = -1;
}

inline bool Tokenizer::TryConsume( char c )
{
	if ( current_char_ == c )
	{
		NextChar();
		return true;
	}
	return false;
}

template<class T> bool Tokenizer::LookingAt()
{
	return T::InClass( current_char_ );
}

template<class T> bool Tokenizer::TryConsumeOne()
{
	if ( T::InClass( current_char_ ) )
	{
		NextChar();
		return true;
	}
	return false;
}

template<class T> void Tokenizer::ConsumeZeroOrMore()
{
	while ( T::InClass( current_char_ ) )
		NextChar();
}

template<class T> void Tokenizer::ConsumeOneOrMore( const char *error )
{
	if ( !T::InClass( current_char_ ) )
		AddError( error );
	else
	{
		do
		{
			NextChar();
		} while ( T::InClass( current_char_ ) );
	}
}

void Tokenizer::ConsumeString( char quote )
{
	for ( ;; )
	{
		switch ( current_char_ )
		{
		case 0:
		case '\n':
			AddError( "String literals cannot cross line boundaries." );
			return;
		case '\\':
			NextChar();
			if ( TryConsumeOne<Escape>() )
			{
			}
			else if ( TryConsumeOne<OctalDigit>() )
			{
			}
			else if ( TryConsume( 'x' ) || TryConsume( 'X' ) )
			{
				if ( !TryConsumeOne<HexDigit>() )
					AddError( "Expected hex digits for escape sequence." );
			}
			else
			{
				AddError( "Invalid escape sequence in string literal." );
			}
			break;
		default:
			if ( current_char_ == quote )
			{
				NextChar();
				return;
			}
			NextChar();
			break;
		}
	}
}

Tokenizer::TokenType Tokenizer::ConsumeNumber( bool leadingZero, bool leadingDot )
{
	bool isFloat = false;
	if ( leadingZero && ( TryConsume( 'x' ) || TryConsume( 'X' ) ) )
	{
		ConsumeOneOrMore<HexDigit>( "\"0x\" must be followed by hex digits." );
	}
	else if ( leadingZero && LookingAt<Digit>() )
	{
		ConsumeZeroOrMore<OctalDigit>();
		if ( LookingAt<Digit>() )
		{
			AddError( "Numbers starting with leading zero must be in octal." );
			ConsumeZeroOrMore<Digit>();
		}
	}
	else
	{
		if ( leadingDot )
		{
			isFloat = true;
			ConsumeZeroOrMore<Digit>();
		}
		else
		{
			ConsumeZeroOrMore<Digit>();
			if ( TryConsume( '.' ) )
			{
				isFloat = true;
				ConsumeZeroOrMore<Digit>();
			}
		}
		if ( TryConsume( 'e' ) || TryConsume( 'E' ) )
		{
			isFloat = true;
			TryConsume( '-' ) || TryConsume( '+' );
			ConsumeOneOrMore<Digit>( "\"e\" must be followed by exponent." );
		}
		if ( allow_f_after_float_ && ( TryConsume( 'f' ) || TryConsume( 'F' ) ) )
			isFloat = true;
	}

	if ( LookingAt<Letter>() )
		AddError( "Need space between number and identifier." );
	else if ( current_char_ == '.' )
	{
		if ( isFloat )
			AddError( "Already saw decimal point or exponent; can't have another one." );
		else
			AddError( "Hex and octal numbers must be integers." );
	}
	return isFloat ? TYPE_FLOAT : TYPE_INTEGER;
}

void Tokenizer::ConsumeLineComment()
{
	while ( current_char_ && current_char_ != '\n' )
		NextChar();
	TryConsume( '\n' );
}

void Tokenizer::ConsumeBlockComment()
{
	int startLine = line_;
	int startColumn = column_ - 2;
	for ( ;; )
	{
		while ( current_char_ && current_char_ != '*' && current_char_ != '/' )
			NextChar();
		if ( TryConsume( '*' ) && TryConsume( '/' ) )
			break;
		if ( TryConsume( '/' ) && current_char_ == '*' )
			AddError( "\"/*\" inside block comment.  Block comments cannot be nested." );
		else if ( current_char_ == 0 )
		{
			AddError( "End-of-file inside block comment." );
			errors_->AddError( startLine, startColumn, "  Comment started here." );
			return;
		}
	}
}

bool Tokenizer::Next()
{
	TokenType previous = current_.type;
	for ( bool skipped = false; !read_error_; skipped = true )
	{
		if ( TryConsumeOne<Whitespace>() )
		{
			ConsumeZeroOrMore<Whitespace>();
			continue;
		}
		if ( comment_style_ == CPP_COMMENT_STYLE && TryConsume( '/' ) )
		{
			if ( TryConsume( '/' ) )
			{
				ConsumeLineComment();
				continue;
			}
			if ( TryConsume( '*' ) )
			{
				ConsumeBlockComment();
				continue;
			}
			current_.type = TYPE_SYMBOL;
			current_.text = "/";
			current_.line = line_;
			current_.column = column_ - 1;
			return true;
		}
		if ( comment_style_ == SH_COMMENT_STYLE && TryConsume( '#' ) )
		{
			ConsumeLineComment();
			continue;
		}
		if ( LookingAt<Unprintable>() || current_char_ == 0 )
		{
			AddError( "Invalid control characters encountered in text." );
			NextChar();
			while ( TryConsumeOne<Unprintable>() || ( !read_error_ && TryConsume( 0 ) ) )
				;
			continue;
		}

		StartToken();
		if ( TryConsumeOne<Letter>() )
		{
			ConsumeZeroOrMore<Alphanumeric>();
			current_.type = TYPE_IDENTIFIER;
		}
		else if ( TryConsume( '0' ) )
		{
			current_.type = ConsumeNumber( true, false );
		}
		else if ( TryConsume( '.' ) )
		{
			if ( TryConsumeOne<Digit>() )
			{
				if ( previous == TYPE_IDENTIFIER && !skipped )
					errors_->AddError( line_, column_ - 2, "Need space between identifier and decimal point." );
				current_.type = ConsumeNumber( false, true );
			}
			else
			{
				current_.type = TYPE_SYMBOL;
			}
		}
		else if ( TryConsumeOne<Digit>() )
		{
			current_.type = ConsumeNumber( false, false );
		}
		else if ( TryConsume( '"' ) )
		{
			ConsumeString( '"' );
			current_.type = TYPE_STRING;
		}
		else if ( TryConsume( '\'' ) )
		{
			ConsumeString( '\'' );
			current_.type = TYPE_STRING;
		}
		else
		{
			NextChar();
			current_.type = TYPE_SYMBOL;
		}
		EndToken();
		return true;
	}
	current_.type = TYPE_END;
	current_.text.clear();
	current_.line = line_;
	current_.column = column_;
	return false;
}

bool Tokenizer::ParseInteger( const string &text, uint64 limit, uint64 *output )
{
	const char *p = text.c_str();
	int base = 10;
	if ( *p == '0' )
	{
		if ( p[1] == 'x' || p[1] == 'X' )
		{
			base = 16;
			p += 2;
		}
		else
		{
			base = 8;
		}
	}
	uint64 value = 0;
	for ( ; *p; ++p )
	{
		int digit = DigitValue( *p );
#line 587
		GOOGLE_LOG_IF( DFATAL, digit < 0 || digit >= base )
			<< " Tokenizer::ParseInteger() passed text that could not have been tokenized as an integer: " << CEscape( text );
		if ( digit > limit || value > ( limit - digit ) / base )
			return false;
		value = value * base + digit;
	}
	*output = value;
	return true;
}

double Tokenizer::ParseFloat( const string &text )
{
	const char *start = text.c_str();
	char *end;
	double result = NoLocaleStrtod( start, &end );
	if ( *end == 'e' || *end == 'E' )
	{
		++end;
		if ( *end == '-' || *end == '+' )
			++end;
	}
	if ( *end == 'f' || *end == 'F' )
		++end;
#line 620
	GOOGLE_LOG_IF( DFATAL, end - start != text.size() || *start == '-' )
		<< " Tokenizer::ParseFloat() passed text that could not have been tokenized as a float: " << CEscape( text );
	return result;
}

void Tokenizer::ParseStringAppend( const string &text, string *output )
{
	if ( text.empty() )
	{
#line 630
		GOOGLE_LOG( DFATAL )
			<< " Tokenizer::ParseStringAppend() passed text that could not have been tokenized as a string: " << CEscape( text );
		return;
	}
	output->reserve( output->size() + text.size() );
	for ( const char *p = text.c_str() + 1; *p; ++p )
	{
		if ( *p == '\\' && p[1] )
		{
			++p;
			if ( OctalDigit::InClass( *p ) )
			{
				int n = DigitValue( *p );
				if ( OctalDigit::InClass( p[1] ) )
				{
					++p;
					n = n * 8 + DigitValue( *p );
				}
				if ( OctalDigit::InClass( p[1] ) )
				{
					++p;
					n = n * 8 + DigitValue( *p );
				}
				output->push_back( n );
			}
			else if ( *p == 'x' )
			{
				int n = 0;
				if ( HexDigit::InClass( p[1] ) )
					n = DigitValue( *++p );
				if ( HexDigit::InClass( p[1] ) )
				{
					++p;
					n = n * 16 + DigitValue( *p );
				}
				output->push_back( n );
			}
			else
			{
				output->push_back( TranslateEscape( *p ) );
			}
		}
		else if ( *p == text[0] )
		{
			// Ignore the closing quote.
		}
		else
		{
			output->push_back( *p );
		}
	}
}

}
}
}
