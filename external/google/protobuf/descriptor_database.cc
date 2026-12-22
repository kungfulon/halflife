#include <google/protobuf/descriptor_database.h>
#include <google/protobuf/descriptor.h>
#include <google/protobuf/descriptor.pb.h>
#include <google/protobuf/wire_format_lite_inl.h>
#include <google/protobuf/stubs/strutil.h>
#include <google/protobuf/stubs/map-util.h>
#include <google/protobuf/stubs/stl_util-inl.h>
#include <algorithm>
#include <set>
#include <iterator>
#include <cstring>

namespace google {
namespace protobuf {

using internal::WireFormatLite;

DescriptorDatabase::~DescriptorDatabase()
{
}

template<class Value>
bool SimpleDescriptorDatabase::DescriptorIndex<Value>::AddFile( const FileDescriptorProto &file, Value value )
{
	if ( !InsertIfNotPresent( &files_, file.name(), value ) )
	{
#line 57 "google/protobuf/descriptor_database.cc"
		GOOGLE_LOG( ERROR ) << "File already exists in database: " << file.name();
		return false;
	}
	string prefix = file.has_package() ? file.package() : string();
	if ( !prefix.empty() )
		prefix += '.';

	for ( int i = 0; i < file.message_type_size(); ++i )
	{
		if ( !AddSymbol( prefix + file.message_type( i ).name(), value ) )
			return false;
		if ( !AddNestedExtensions( file.message_type( i ), value ) )
			return false;
	}
	for ( int i = 0; i < file.enum_type_size(); ++i )
	{
		if ( !AddSymbol( prefix + file.enum_type( i ).name(), value ) )
			return false;
	}
	for ( int i = 0; i < file.extension_size(); ++i )
	{
		if ( !AddSymbol( prefix + file.extension( i ).name(), value ) )
			return false;
		if ( !AddExtension( file.extension( i ), value ) )
			return false;
	}
	for ( int i = 0; i < file.service_size(); ++i )
	{
		if ( !AddSymbol( prefix + file.service( i ).name(), value ) )
			return false;
	}
	return true;
}

template<class Value>
bool SimpleDescriptorDatabase::DescriptorIndex<Value>::AddSymbol( const string &name, Value value )
{
	if ( !ValidateSymbolName( name ) )
	{
#line 94
		GOOGLE_LOG( ERROR ) << "Invalid symbol name: " << name;
		return false;
	}

	typename SymbolMap::iterator it = FindLastLessOrEqual( name );
	if ( it == symbols_.end() )
	{
		symbols_.insert( std::make_pair( name, value ) );
		return true;
	}
	if ( IsSubSymbol( it->first, name ) )
	{
#line 109
		GOOGLE_LOG( ERROR ) << "Symbol name \"" << name << "\" conflicts with the existing symbol \"" << it->first << "\".";
		return false;
	}

	++it;
	if ( it != symbols_.end() && IsSubSymbol( name, it->first ) )
	{
#line 122
		GOOGLE_LOG( ERROR ) << "Symbol name \"" << name << "\" conflicts with the existing symbol \"" << it->first << "\".";
		return false;
	}
	symbols_.insert( it, std::make_pair( name, value ) );
	return true;
}

template<class Value>
bool SimpleDescriptorDatabase::DescriptorIndex<Value>::AddNestedExtensions( const DescriptorProto &message, Value value )
{
	for ( int i = 0; i < message.nested_type_size(); ++i )
		if ( !AddNestedExtensions( message.nested_type( i ), value ) )
			return false;
	for ( int i = 0; i < message.extension_size(); ++i )
		if ( !AddExtension( message.extension( i ), value ) )
			return false;
	return true;
}

template<class Value>
bool SimpleDescriptorDatabase::DescriptorIndex<Value>::AddExtension( const FieldDescriptorProto &field, Value value )
{
	if ( !field.extendee().empty() && field.extendee()[0] == '.' )
	{
		if ( !InsertIfNotPresent( &extensions_, std::make_pair( field.extendee().substr( 1 ), field.number() ), value ) )
		{
#line 160
			GOOGLE_LOG( ERROR ) << "Extension conflicts with extension already in database: extend "
				<< field.extendee() << " { " << field.name() << " = " << field.number() << " }";
			return false;
		}
	}
	return true;
}

template<class Value>
bool SimpleDescriptorDatabase::DescriptorIndex<Value>::ValidateSymbolName( const string &name )
{
	for ( int i = 0; i < name.size(); ++i )
	{
		if ( name[i] != '.' && name[i] != '_'
			&& !( name[i] >= '0' && name[i] <= '9' )
			&& !( name[i] >= 'A' && name[i] <= 'Z' )
			&& !( name[i] >= 'a' && name[i] <= 'z' ) )
			return false;
	}
	return true;
}

template<class Value>
bool SimpleDescriptorDatabase::DescriptorIndex<Value>::IsSubSymbol( const string &parent, const string &child )
{
	return parent == child || ( HasPrefixString( child, parent ) && child[parent.size()] == '.' );
}

template<class Value>
typename SimpleDescriptorDatabase::DescriptorIndex<Value>::SymbolMap::iterator
SimpleDescriptorDatabase::DescriptorIndex<Value>::FindLastLessOrEqual( const string &name )
{
	typename SymbolMap::iterator it = symbols_.upper_bound( name );
	if ( it != symbols_.begin() )
		--it;
	return it;
}

template<class Value>
Value SimpleDescriptorDatabase::DescriptorIndex<Value>::FindFile( const string &name )
{
	return FindWithDefault( files_, name, Value() );
}

template<class Value>
Value SimpleDescriptorDatabase::DescriptorIndex<Value>::FindSymbol( const string &name )
{
	typename SymbolMap::iterator it = FindLastLessOrEqual( name );
	return it != symbols_.end() && IsSubSymbol( it->first, name ) ? it->second : Value();
}

template<class Value>
Value SimpleDescriptorDatabase::DescriptorIndex<Value>::FindExtension( const string &extendee, int number )
{
	return FindWithDefault( extensions_, std::make_pair( extendee, number ), Value() );
}

template<class Value>
bool SimpleDescriptorDatabase::DescriptorIndex<Value>::FindAllExtensionNumbers( const string &extendee, std::vector<int> *output )
{
	typename ExtensionMap::const_iterator it = extensions_.lower_bound( std::make_pair( extendee, 0 ) );
	bool found = false;
	while ( it != extensions_.end() && it->first.first == extendee )
	{
		output->push_back( it->first.second );
		found = true;
		++it;
	}
	return found;
}

SimpleDescriptorDatabase::SimpleDescriptorDatabase()
{
}

SimpleDescriptorDatabase::~SimpleDescriptorDatabase()
{
	STLDeleteElements( &files_ );
}

bool SimpleDescriptorDatabase::Add( const FileDescriptorProto &file )
{
	FileDescriptorProto *copy = new FileDescriptorProto;
	copy->CopyFrom( file );
	return AddAndOwn( copy );
}

bool SimpleDescriptorDatabase::AddAndOwn( const FileDescriptorProto *file )
{
	files_.push_back( file );
	return index_.AddFile( *file, file );
}

bool SimpleDescriptorDatabase::FindFileByName( const string &name, FileDescriptorProto *output )
{
	return MaybeCopy( index_.FindFile( name ), output );
}

bool SimpleDescriptorDatabase::FindFileContainingSymbol( const string &symbol, FileDescriptorProto *output )
{
	return MaybeCopy( index_.FindSymbol( symbol ), output );
}

bool SimpleDescriptorDatabase::FindFileContainingExtension( const string &extendee, int number, FileDescriptorProto *output )
{
	return MaybeCopy( index_.FindExtension( extendee, number ), output );
}

bool SimpleDescriptorDatabase::FindAllExtensionNumbers( const string &extendee, std::vector<int> *output )
{
	return index_.FindAllExtensionNumbers( extendee, output );
}

bool SimpleDescriptorDatabase::MaybeCopy( const FileDescriptorProto *file, FileDescriptorProto *output )
{
	if ( file == NULL )
		return false;
	output->CopyFrom( *file );
	return true;
}

EncodedDescriptorDatabase::EncodedDescriptorDatabase()
{
}

EncodedDescriptorDatabase::~EncodedDescriptorDatabase()
{
	for ( int i = 0; i < allocations_.size(); ++i )
		operator delete( allocations_[i] );
}

bool EncodedDescriptorDatabase::Add( const void *data, int size )
{
	FileDescriptorProto file;
	if ( file.ParseFromArray( data, size ) )
		return index_.AddFile( file, std::make_pair( data, size ) );
	else
	{
#line 314
		GOOGLE_LOG( ERROR ) << "Invalid file descriptor data passed to EncodedDescriptorDatabase::Add().";
		return false;
	}
}

bool EncodedDescriptorDatabase::AddCopy( const void *data, int size )
{
	void *copy = operator new( size );
	memcpy( copy, data, size );
	allocations_.push_back( copy );
	return Add( copy, size );
}

bool EncodedDescriptorDatabase::FindFileByName( const string &name, FileDescriptorProto *output )
{
	return MaybeParse( index_.FindFile( name ), output );
}

bool EncodedDescriptorDatabase::FindFileContainingSymbol( const string &symbol, FileDescriptorProto *output )
{
	return MaybeParse( index_.FindSymbol( symbol ), output );
}

bool EncodedDescriptorDatabase::FindNameOfFileContainingSymbol( const string &symbol, string *name )
{
	EncodedFile data = index_.FindSymbol( symbol );
	if ( !data.first )
		return false;

	io::CodedInputStream input( static_cast<const uint8 *>( data.first ), data.second );
	const uint32 name_tag = WireFormatLite::MakeTag( FileDescriptorProto::kNameFieldNumber, WireFormatLite::WIRETYPE_LENGTH_DELIMITED );
	if ( input.ReadTag() == name_tag )
		return WireFormatLite::ReadString( &input, name );

	FileDescriptorProto file;
	if ( !file.ParseFromArray( data.first, data.second ) )
		return false;
	*name = file.name();
	return true;
}

bool EncodedDescriptorDatabase::FindFileContainingExtension( const string &extendee, int number, FileDescriptorProto *output )
{
	return MaybeParse( index_.FindExtension( extendee, number ), output );
}

bool EncodedDescriptorDatabase::FindAllExtensionNumbers( const string &extendee, std::vector<int> *output )
{
	return index_.FindAllExtensionNumbers( extendee, output );
}

bool EncodedDescriptorDatabase::MaybeParse( EncodedFile file, FileDescriptorProto *output )
{
	if ( !file.first )
		return false;
	return output->ParseFromArray( file.first, file.second );
}

DescriptorPoolDatabase::DescriptorPoolDatabase( const DescriptorPool &pool ) : pool_( pool )
{
}

DescriptorPoolDatabase::~DescriptorPoolDatabase()
{
}

bool DescriptorPoolDatabase::FindFileByName( const string &name, FileDescriptorProto *output )
{
	const FileDescriptor *file = pool_.FindFileByName( name );
	if ( !file )
		return false;
	output->Clear();
	file->CopyTo( output );
	return true;
}

bool DescriptorPoolDatabase::FindFileContainingSymbol( const string &symbol, FileDescriptorProto *output )
{
	const FileDescriptor *file = pool_.FindFileContainingSymbol( symbol );
	if ( !file )
		return false;
	output->Clear();
	file->CopyTo( output );
	return true;
}

bool DescriptorPoolDatabase::FindFileContainingExtension( const string &extendee, int number, FileDescriptorProto *output )
{
	const Descriptor *type = pool_.FindMessageTypeByName( extendee );
	if ( !type )
		return false;
	const FieldDescriptor *field = pool_.FindExtensionByNumber( type, number );
	if ( !field )
		return false;
	output->Clear();
	field->file()->CopyTo( output );
	return true;
}

bool DescriptorPoolDatabase::FindAllExtensionNumbers( const string &extendee, std::vector<int> *output )
{
	const Descriptor *type = pool_.FindMessageTypeByName( extendee );
	if ( !type )
		return false;
	std::vector<const FieldDescriptor *> fields;
	pool_.FindAllExtensions( type, &fields );
	for ( int i = 0; i < fields.size(); ++i )
		output->push_back( fields[i]->number() );
	return true;
}

MergedDescriptorDatabase::MergedDescriptorDatabase( DescriptorDatabase *first, DescriptorDatabase *second )
{
	sources_.push_back( first );
	sources_.push_back( second );
}

MergedDescriptorDatabase::MergedDescriptorDatabase( const std::vector<DescriptorDatabase *> &sources ) :
	sources_( sources )
{
}

MergedDescriptorDatabase::~MergedDescriptorDatabase()
{
}

bool MergedDescriptorDatabase::FindFileByName( const string &name, FileDescriptorProto *output )
{
	for ( int i = 0; i < sources_.size(); ++i )
	{
		if ( sources_[i]->FindFileByName( name, output ) )
			return true;
	}
	return false;
}

bool MergedDescriptorDatabase::FindFileContainingSymbol( const string &symbol, FileDescriptorProto *output )
{
	for ( int i = 0; i < sources_.size(); ++i )
	{
		if ( sources_[i]->FindFileContainingSymbol( symbol, output ) )
		{
			FileDescriptorProto other;
			for ( int j = 0; j < i; ++j )
				if ( sources_[j]->FindFileByName( output->name(), &other ) )
					return false;
			return true;
		}
	}
	return false;
}

bool MergedDescriptorDatabase::FindFileContainingExtension( const string &extendee, int number, FileDescriptorProto *output )
{
	for ( int i = 0; i < sources_.size(); ++i )
	{
		if ( sources_[i]->FindFileContainingExtension( extendee, number, output ) )
		{
			FileDescriptorProto other;
			for ( int j = 0; j < i; ++j )
				if ( sources_[j]->FindFileByName( output->name(), &other ) )
					return false;
			return true;
		}
	}
	return false;
}

bool MergedDescriptorDatabase::FindAllExtensionNumbers( const string &extendee, std::vector<int> *output )
{
	std::set<int> numbers;
	std::vector<int> current;
	bool found = false;
	for ( int i = 0; i < sources_.size(); ++i )
	{
		if ( sources_[i]->FindAllExtensionNumbers( extendee, &current ) )
		{
			std::copy( current.begin(), current.end(), std::insert_iterator<std::set<int> >( numbers, numbers.begin() ) );
			found = true;
		}
		current.clear();
	}
	std::copy( numbers.begin(), numbers.end(), std::insert_iterator<std::vector<int> >( *output, output->end() ) );
	return found;
}

}
}
