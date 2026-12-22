#ifndef GOOGLE_PROTOBUF_IO_TOKENIZER_H
#define GOOGLE_PROTOBUF_IO_TOKENIZER_H

#include <google/protobuf/stubs/common.h>

namespace google {
namespace protobuf {
namespace io {

class ZeroCopyInputStream;

class ErrorCollector
{
public:
	ErrorCollector() {}
	virtual ~ErrorCollector();
	virtual void AddError( int line, int column, const string &message ) = 0;
	virtual void AddWarning( int line, int column, const string &message ) {}

private:
	GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( ErrorCollector );
};

class Tokenizer
{
public:
	enum TokenType
	{
		TYPE_START, TYPE_END, TYPE_IDENTIFIER, TYPE_INTEGER, TYPE_FLOAT, TYPE_STRING, TYPE_SYMBOL
	};
	enum CommentStyle
	{
		CPP_COMMENT_STYLE, SH_COMMENT_STYLE
	};
	struct Token
	{
		TokenType type;
		string text;
		int line;
		int column;
	};

	Tokenizer( ZeroCopyInputStream *input, ErrorCollector *errors );
	~Tokenizer();
	void set_allow_f_after_float( bool enabled ) { allow_f_after_float_ = enabled; }
	void set_comment_style( CommentStyle style ) { comment_style_ = style; }
	const Token &current() { return current_; }
	bool Next();
	static bool ParseInteger( const string &text, uint64 limit, uint64 *output );
	static double ParseFloat( const string &text );
	static void ParseStringAppend( const string &text, string *output );

private:
	void AddError( const string &message ) { errors_->AddError( line_, column_, message ); }
	void NextChar();
	void Refresh();
	void StartToken();
	void EndToken();
	bool TryConsume( char c );
	template<class T> bool LookingAt();
	template<class T> bool TryConsumeOne();
	template<class T> void ConsumeZeroOrMore();
	template<class T> void ConsumeOneOrMore( const char *error );
	void ConsumeString( char quote );
	TokenType ConsumeNumber( bool leadingZero, bool leadingDot );
	void ConsumeLineComment();
	void ConsumeBlockComment();

	Token current_;
	ZeroCopyInputStream *input_;
	ErrorCollector *errors_;
	char current_char_;
	const char *buffer_;
	int buffer_size_;
	int buffer_pos_;
	bool read_error_;
	int line_;
	int column_;
	int token_start_;
	bool allow_f_after_float_;
	CommentStyle comment_style_;
	GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( Tokenizer );
};

}
}
}
#endif
