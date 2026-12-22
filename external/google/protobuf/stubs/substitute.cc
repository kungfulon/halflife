#include <google/protobuf/stubs/substitute.h>
#include <google/protobuf/stubs/stl_util-inl.h>

namespace google {
namespace protobuf {
namespace strings {

using internal::SubstituteArg;

static int CountSubstituteArgs( const SubstituteArg *const *args )
{
	int i = 0;
	while ( args[i] && args[i]->size() != -1 )
		++i;
	return i;
}

string Substitute( const char *format,
	const SubstituteArg &a0, const SubstituteArg &a1,
	const SubstituteArg &a2, const SubstituteArg &a3,
	const SubstituteArg &a4, const SubstituteArg &a5,
	const SubstituteArg &a6, const SubstituteArg &a7,
	const SubstituteArg &a8, const SubstituteArg &a9 )
{
	string result;
	SubstituteAndAppend( &result, format, a0, a1, a2, a3, a4, a5, a6, a7, a8, a9 );
	return result;
}

void SubstituteAndAppend( string *output, const char *format,
	const SubstituteArg &a0, const SubstituteArg &a1,
	const SubstituteArg &a2, const SubstituteArg &a3,
	const SubstituteArg &a4, const SubstituteArg &a5,
	const SubstituteArg &a6, const SubstituteArg &a7,
	const SubstituteArg &a8, const SubstituteArg &a9 )
{
	const SubstituteArg *const args[] = { &a0, &a1, &a2, &a3, &a4, &a5, &a6, &a7, &a8, &a9, NULL };
	int size = 0;
	for ( int i = 0; format[i]; ++i )
	{
		if ( format[i] == '$' )
		{
			if ( ascii_isdigit( format[i + 1] ) )
			{
				const int index = format[i + 1] - '0';
				if ( args[index]->size() == -1 )
				{
#line 84
					GOOGLE_LOG( DFATAL ) << "strings::Substitute format string invalid: asked for \"$"
						<< index << "\", but only " << CountSubstituteArgs( args )
						<< " args were given.  Full format string was: \"" << CEscape( format ) << "\".";
					return;
				}
				size += args[index]->size();
				++i;
			}
			else if ( format[i + 1] == '$' )
			{
				++size;
				++i;
			}
			else
			{
#line 97
				GOOGLE_LOG( DFATAL ) << "Invalid strings::Substitute() format string: \""
					<< CEscape( format ) << "\".";
				return;
			}
		}
		else
		{
			++size;
		}
	}
	if ( size == 0 )
		return;

	const int offset = output->size();
	STLStringResizeUninitialized( output, offset + size );
	char *target = string_as_array( output ) + offset;
	for ( int i = 0; format[i]; ++i )
	{
		if ( format[i] == '$' )
		{
			if ( ascii_isdigit( format[i + 1] ) )
			{
				const SubstituteArg &arg = *args[format[i + 1] - '0'];
				memcpy( target, arg.data(), arg.size() );
				target += arg.size();
				++i;
			}
			else if ( format[i + 1] == '$' )
			{
				*target++ = '$';
				++i;
			}
		}
		else
		{
			*target++ = format[i];
		}
	}
#line 129
	GOOGLE_DCHECK_EQ( target - output->data(), output->size() );
}

}
}
}
