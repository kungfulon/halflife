#ifndef TOKENLINE_H
#define TOKENLINE_H

class TokenLine
{
public:
	TokenLine();
	TokenLine( char *string );
	virtual ~TokenLine();

	char *GetRestOfLine( int i );
	int CountToken();
	char *CheckToken( char *parm );
	char *GetToken( int i );
	char *GetLine();
	bool SetLine( const char *newLine );

	char m_tokenBuffer[2048];
	char m_fullLine[2048];
	char *m_token[128];
	int m_tokenNumber;
};

#endif // TOKENLINE_H
