#include <google/protobuf/stubs/hash.h>
#include <limits>
#include <google/protobuf/descriptor.h>
#include <google/protobuf/descriptor.pb.h>
#include <google/protobuf/descriptor_database.h>
#include <google/protobuf/wire_format.h>
#include <google/protobuf/stubs/strutil.h>
#include <google/protobuf/stubs/substitute.h>
#include <google/protobuf/stubs/map-util.h>
#include <google/protobuf/stubs/stl_util-inl.h>
#include <google/protobuf/stubs/once.h>
#include <google/protobuf/text_format.h>
#include <map>
#include <set>
#include <algorithm>
#include <google/protobuf/io/zero_copy_stream_impl_lite.h>

namespace google {
namespace protobuf {

using std::vector;
using std::pair;
using std::make_pair;
using internal::MutexLockMaybe;
using internal::WireFormat;
using internal::WireFormatLite;

const FieldDescriptor::CppType FieldDescriptor::kTypeToCppTypeMap[] =
{
	static_cast<CppType>( 0 ), CPPTYPE_DOUBLE, CPPTYPE_FLOAT, CPPTYPE_INT64, CPPTYPE_UINT64,
	CPPTYPE_INT32, CPPTYPE_UINT64, CPPTYPE_UINT32, CPPTYPE_BOOL, CPPTYPE_STRING,
	CPPTYPE_MESSAGE, CPPTYPE_MESSAGE, CPPTYPE_STRING, CPPTYPE_UINT32, CPPTYPE_ENUM,
	CPPTYPE_INT32, CPPTYPE_INT64, CPPTYPE_INT32, CPPTYPE_INT64
};

const char *const FieldDescriptor::kTypeToName[] =
{
	"ERROR", "double", "float", "int64", "uint64", "int32", "fixed64", "fixed32",
	"bool", "string", "group", "message", "bytes", "uint32", "enum", "sfixed32",
	"sfixed64", "sint32", "sint64"
};
const char *const FieldDescriptor::kLabelToName[] = { "ERROR", "optional", "required", "repeated" };
const int FieldDescriptor::kMaxNumber;
const int FieldDescriptor::kFirstReservedNumber;
const int FieldDescriptor::kLastReservedNumber;

namespace {
const string kEmptyString;

string ToCamelCase( const string &name )
{
	bool upper = false;
	string result;
	result.reserve( name.size() );
	for ( int i = 0; i < name.size(); ++i )
	{
		if ( name[i] == '_' )
			upper = true;
		else if ( upper )
		{
			if ( name[i] >= 'a' && name[i] <= 'z' )
				result.push_back( name[i] - 'a' + 'A' );
			else
				result.push_back( name[i] );
			upper = false;
		}
		else
			result.push_back( name[i] );
	}
	if ( !result.empty() && result[0] >= 'A' && result[0] <= 'Z' )
		result[0] = result[0] - 'A' + 'a';
	return result;
}

typedef pair<const void *, const char *> NameKey;
typedef pair<const Descriptor *, int> FieldKey;
typedef pair<const EnumDescriptor *, int> EnumKey;

struct PointerStringPairEqual
{
	bool operator()( const NameKey &a, const NameKey &b ) const
	{
		return a.first == b.first && strcmp( a.second, b.second ) == 0;
	}
};

struct PointerStringPairHash
{
	size_t operator()( const NameKey &key ) const
	{
		return reinterpret_cast<long>( key.first ) * 65535 + hash<const char *>()( key.second );
	}
};

template<class Pair>
struct PointerIntegerPairHash
{
	size_t operator()( const Pair &key ) const
	{
		return reinterpret_cast<long>( key.first ) * 65535 + key.second;
	}
};

struct Symbol
{
	enum Type { NONE, MESSAGE, FIELD, ENUM, ENUM_VALUE, SERVICE, METHOD, PACKAGE };
	Type type;
	union
	{
		const Descriptor *message;
		const FieldDescriptor *field;
		const EnumDescriptor *enum_type;
		const EnumValueDescriptor *enum_value;
		const ServiceDescriptor *service;
		const MethodDescriptor *method;
		const FileDescriptor *package;
	};

	Symbol() : type( NONE ), message( NULL ) {}
	bool IsNull() const { return type == NONE; }
	bool IsType() const { return type == MESSAGE || type == ENUM; }
	bool IsAggregate() const { return type == MESSAGE || type == PACKAGE || type == ENUM || type == SERVICE; }

	Symbol( const Descriptor *value ) : type( MESSAGE ), message( value ) {}
	Symbol( const FieldDescriptor *value ) : type( FIELD ), field( value ) {}
	Symbol( const EnumDescriptor *value ) : type( ENUM ), enum_type( value ) {}
	Symbol( const EnumValueDescriptor *value ) : type( ENUM_VALUE ), enum_value( value ) {}
	Symbol( const ServiceDescriptor *value ) : type( SERVICE ), service( value ) {}
	Symbol( const MethodDescriptor *value ) : type( METHOD ), method( value ) {}
	Symbol( const FileDescriptor *value ) : type( PACKAGE ), package( value ) {}

	const FileDescriptor *GetFile() const
	{
		switch ( type )
		{
		case NONE:       return NULL;
		case MESSAGE:    return message->file();
		case FIELD:      return field->file();
		case ENUM:       return enum_type->file();
		case ENUM_VALUE: return enum_value->type()->file();
		case SERVICE:    return service->file();
		case METHOD:     return method->service()->file();
		case PACKAGE:    return package;
		}
		return NULL;
	}
};

const Symbol kNullSymbol;
}

class DescriptorPool::Tables
{
public:
	Tables();
	~Tables();
	void Checkpoint();
	void Rollback();

	Symbol FindSymbol( const string &name ) const;
	Symbol FindByNameHelper( const DescriptorPool *pool, const string &name ) const;
	const FileDescriptor *FindFile( const string &name ) const;
	const FieldDescriptor *FindExtension( const Descriptor *type, int number );
	void FindAllExtensions( const Descriptor *type, vector<const FieldDescriptor *> *out ) const;
	bool AddSymbol( const string &name, Symbol value );
	bool AddFile( const FileDescriptor *file );
	bool AddExtension( const FieldDescriptor *field );

	string *AllocateString( const string &value );
	FileDescriptorTables *AllocateFileTables();

	template<class T> T *Allocate()
	{
		return static_cast<T *>( AllocateBytes( sizeof( T ) ) );
	}

	template<class T> T *AllocateArray( int count )
	{
		return static_cast<T *>( AllocateBytes( count * sizeof( T ) ) );
	}

	template<class T> T *AllocateMessage( T * )
	{
		T *message = new T;
		messages_.push_back( message );
		return message;
	}

	vector<string> pending_files_;
	hash_set<string> known_bad_files_;
	hash_set<const Descriptor *> extensions_loaded_;

private:
	void *AllocateBytes( int size );

	vector<string *> strings_;
	vector<Message *> messages_;
	vector<FileDescriptorTables *> file_tables_;
	vector<void *> allocations_;

	hash_map<const char *, Symbol, hash<const char *>, streq> symbols_;
	hash_map<const char *, const FileDescriptor *, hash<const char *>, streq> files_;
	typedef std::map<FieldKey, const FieldDescriptor *> ExtensionMap;
	ExtensionMap extensions_;

	int strings_checkpoint_;
	int messages_checkpoint_;
	int tables_checkpoint_;
	int allocations_checkpoint_;
	vector<const char *> new_symbols_;
	vector<const char *> new_files_;
	vector<FieldKey> new_extensions_;
	GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( Tables );
};

class FileDescriptorTables
{
public:
	FileDescriptorTables();
	~FileDescriptorTables();
	static const FileDescriptorTables kEmpty;

	Symbol FindNestedSymbol( const void *parent, const string &name ) const;
	Symbol FindNestedSymbolOfType( const void *parent, const string &name, Symbol::Type type ) const;
	const FieldDescriptor *FindFieldByNumber( const Descriptor *type, int number ) const;
	const FieldDescriptor *FindFieldByLowercaseName( const void *parent, const string &name ) const;
	const FieldDescriptor *FindFieldByCamelcaseName( const void *parent, const string &name ) const;
	const EnumValueDescriptor *FindEnumValueByNumber( const EnumDescriptor *type, int number ) const;

	bool AddAliasUnderParent( const void *parent, const string &name, Symbol value );
	void AddFieldByStylizedNames( const FieldDescriptor *field );
	bool AddFieldByNumber( const FieldDescriptor *field );
	bool AddEnumValueByNumber( const EnumValueDescriptor *value );

private:
	typedef hash_map<NameKey, const FieldDescriptor *, PointerStringPairHash, PointerStringPairEqual> FieldMap;
	hash_map<NameKey, Symbol, PointerStringPairHash, PointerStringPairEqual> nested_symbols_;
	FieldMap lowercase_fields_;
	FieldMap camelcase_fields_;
	hash_map<FieldKey, const FieldDescriptor *, PointerIntegerPairHash<FieldKey> > fields_by_number_;
	hash_map<EnumKey, const EnumValueDescriptor *, PointerIntegerPairHash<EnumKey> > enum_values_by_number_;
	GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( FileDescriptorTables );
};

const FileDescriptorTables FileDescriptorTables::kEmpty;

DescriptorPool::Tables::Tables() :
	strings_checkpoint_( 0 ), messages_checkpoint_( 0 ), allocations_checkpoint_( 0 )
{
}

DescriptorPool::Tables::~Tables()
{
	STLDeleteElements( &messages_ );
	for ( int i = 0; i < allocations_.size(); ++i )
		::operator delete( allocations_[i] );
	STLDeleteElements( &strings_ );
	STLDeleteElements( &file_tables_ );
}

FileDescriptorTables::FileDescriptorTables() {}
FileDescriptorTables::~FileDescriptorTables() {}

void DescriptorPool::Tables::Checkpoint()
{
	strings_checkpoint_ = strings_.size();
	messages_checkpoint_ = messages_.size();
	tables_checkpoint_ = file_tables_.size();
	allocations_checkpoint_ = allocations_.size();
	new_symbols_.clear();
	new_files_.clear();
	new_extensions_.clear();
}

void DescriptorPool::Tables::Rollback()
{
	for ( int i = 0; i < new_symbols_.size(); ++i )
		symbols_.erase( new_symbols_[i] );
	for ( int i = 0; i < new_files_.size(); ++i )
		files_.erase( new_files_[i] );
	for ( int i = 0; i < new_extensions_.size(); ++i )
		extensions_.erase( new_extensions_[i] );

	new_symbols_.clear();
	new_files_.clear();
	new_extensions_.clear();

	STLDeleteContainerPointers( strings_.begin() + strings_checkpoint_, strings_.end() );
	STLDeleteContainerPointers( messages_.begin() + messages_checkpoint_, messages_.end() );
	STLDeleteContainerPointers( file_tables_.begin() + tables_checkpoint_, file_tables_.end() );
	for ( int i = allocations_checkpoint_; i < allocations_.size(); ++i )
		::operator delete( allocations_[i] );

	strings_.resize( strings_checkpoint_ );
	messages_.resize( messages_checkpoint_ );
	file_tables_.resize( tables_checkpoint_ );
	allocations_.resize( allocations_checkpoint_ );
}

Symbol DescriptorPool::Tables::FindSymbol( const string &name ) const
{
	const Symbol *symbol = FindOrNull( symbols_, name.c_str() );
	if ( symbol == NULL )
		return kNullSymbol;
	return *symbol;
}

Symbol FileDescriptorTables::FindNestedSymbol( const void *parent, const string &name ) const
{
	const Symbol *symbol = FindOrNull( nested_symbols_, NameKey( parent, name.c_str() ) );
	if ( symbol == NULL )
		return kNullSymbol;
	return *symbol;
}

Symbol FileDescriptorTables::FindNestedSymbolOfType( const void *parent, const string &name, Symbol::Type type ) const
{
	const Symbol symbol = FindNestedSymbol( parent, name );
	if ( symbol.type != type )
		return kNullSymbol;
	return symbol;
}

Symbol DescriptorPool::Tables::FindByNameHelper( const DescriptorPool *pool, const string &name ) const
{
	MutexLockMaybe lock( pool->mutex_ );
	Symbol symbol = FindSymbol( name );
	if ( symbol.IsNull() && pool->underlay_ != NULL )
		symbol = pool->underlay_->tables_->FindByNameHelper( pool->underlay_, name );
	if ( symbol.IsNull() )
	{
		if ( pool->TryFindSymbolInFallbackDatabase( name ) )
			symbol = FindSymbol( name );
	}
	return symbol;
}

inline const FileDescriptor *DescriptorPool::Tables::FindFile( const string &name ) const
{
	return FindPtrOrNull( files_, name.c_str() );
}

inline const FieldDescriptor *FileDescriptorTables::FindFieldByNumber( const Descriptor *type, int number ) const
{
	return FindPtrOrNull( fields_by_number_, make_pair( type, number ) );
}

inline const FieldDescriptor *FileDescriptorTables::FindFieldByLowercaseName( const void *parent, const string &name ) const
{
	return FindPtrOrNull( lowercase_fields_, NameKey( parent, name.c_str() ) );
}

inline const FieldDescriptor *FileDescriptorTables::FindFieldByCamelcaseName( const void *parent, const string &name ) const
{
	return FindPtrOrNull( camelcase_fields_, NameKey( parent, name.c_str() ) );
}

inline const EnumValueDescriptor *FileDescriptorTables::FindEnumValueByNumber( const EnumDescriptor *type, int number ) const
{
	return FindPtrOrNull( enum_values_by_number_, make_pair( type, number ) );
}

inline const FieldDescriptor *DescriptorPool::Tables::FindExtension( const Descriptor *type, int number )
{
	return FindPtrOrNull( extensions_, make_pair( type, number ) );
}

inline void DescriptorPool::Tables::FindAllExtensions( const Descriptor *type, vector<const FieldDescriptor *> *out ) const
{
	ExtensionMap::const_iterator it = extensions_.lower_bound( make_pair( type, 0 ) );
	for ( ; it != extensions_.end() && it->first.first == type; ++it )
		out->push_back( it->second );
}

bool DescriptorPool::Tables::AddSymbol( const string &name, Symbol value )
{
	if ( InsertIfNotPresent( &symbols_, name.c_str(), value ) )
	{
		new_symbols_.push_back( name.c_str() );
		return true;
	}
	return false;
}

bool FileDescriptorTables::AddAliasUnderParent( const void *parent, const string &name, Symbol value )
{
	return InsertIfNotPresent( &nested_symbols_, NameKey( parent, name.c_str() ), value );
}

bool DescriptorPool::Tables::AddFile( const FileDescriptor *file )
{
	if ( InsertIfNotPresent( &files_, file->name().c_str(), file ) )
	{
		new_files_.push_back( file->name().c_str() );
		return true;
	}
	return false;
}

void FileDescriptorTables::AddFieldByStylizedNames( const FieldDescriptor *field )
{
	const void *parent;
	if ( field->is_extension() )
	{
		if ( field->extension_scope() == NULL )
			parent = field->file();
		else
			parent = field->extension_scope();
	}
	else
		parent = field->containing_type();

	NameKey lower( parent, field->lowercase_name().c_str() );
	InsertIfNotPresent( &lowercase_fields_, lower, field );
	NameKey camel( parent, field->camelcase_name().c_str() );
	InsertIfNotPresent( &camelcase_fields_, camel, field );
}

bool FileDescriptorTables::AddFieldByNumber( const FieldDescriptor *field )
{
	return InsertIfNotPresent( &fields_by_number_, FieldKey( field->containing_type(), field->number() ), field );
}

bool FileDescriptorTables::AddEnumValueByNumber( const EnumValueDescriptor *value )
{
	return InsertIfNotPresent( &enum_values_by_number_, EnumKey( value->type(), value->number() ), value );
}

bool DescriptorPool::Tables::AddExtension( const FieldDescriptor *field )
{
	FieldKey key( field->containing_type(), field->number() );
	if ( InsertIfNotPresent( &extensions_, key, field ) )
	{
		new_extensions_.push_back( key );
		return true;
	}
	return false;
}

string *DescriptorPool::Tables::AllocateString( const string &value )
{
	string *s = new string( value );
	strings_.push_back( s );
	return s;
}

FileDescriptorTables *DescriptorPool::Tables::AllocateFileTables()
{
	FileDescriptorTables *tables = new FileDescriptorTables;
	file_tables_.push_back( tables );
	return tables;
}

void *DescriptorPool::Tables::AllocateBytes( int size )
{
	if ( size == 0 )
		return NULL;
	void *storage = ::operator new( size );
	allocations_.push_back( storage );
	return storage;
}

DescriptorPool::ErrorCollector::~ErrorCollector() {}

DescriptorPool::DescriptorPool() :
	mutex_( NULL ), fallback_database_( NULL ), default_error_collector_( NULL ),
	underlay_( NULL ), tables_( new Tables ), enforce_dependencies_( true ), allow_unknown_( false )
{
}

DescriptorPool::DescriptorPool( DescriptorDatabase *fallback, ErrorCollector *collector ) :
	mutex_( new internal::Mutex ), fallback_database_( fallback ), default_error_collector_( collector ),
	underlay_( NULL ), tables_( new Tables ), enforce_dependencies_( true ), allow_unknown_( false )
{
}

DescriptorPool::DescriptorPool( const DescriptorPool *underlay ) :
	mutex_( NULL ), fallback_database_( NULL ), default_error_collector_( NULL ),
	underlay_( underlay ), tables_( new Tables ), enforce_dependencies_( true ), allow_unknown_( false )
{
}

DescriptorPool::~DescriptorPool()
{
	if ( mutex_ != NULL )
		delete mutex_;
}

void DescriptorPool::InternalDontEnforceDependencies()
{
	enforce_dependencies_ = false;
}

bool DescriptorPool::InternalIsFileLoaded( const string &name ) const
{
	MutexLockMaybe lock( mutex_ );
	return tables_->FindFile( name ) != NULL;
}

namespace {
EncodedDescriptorDatabase *generated_database_;
DescriptorPool *generated_pool_;
GOOGLE_PROTOBUF_DECLARE_ONCE( generated_pool_init_ );

void DeleteGeneratedPool()
{
	delete generated_database_;
	generated_database_ = NULL;
	delete generated_pool_;
	generated_pool_ = NULL;
}

void InitGeneratedPool()
{
	generated_database_ = new EncodedDescriptorDatabase;
	generated_pool_ = new DescriptorPool( generated_database_, NULL );
	internal::OnShutdown( &DeleteGeneratedPool );
}

void InitGeneratedPoolOnce()
{
	GoogleOnceInit( &generated_pool_init_, &InitGeneratedPool );
}
}

const DescriptorPool *DescriptorPool::generated_pool()
{
	InitGeneratedPoolOnce();
	return generated_pool_;
}

DescriptorPool *DescriptorPool::internal_generated_pool()
{
	InitGeneratedPoolOnce();
	return generated_pool_;
}

void DescriptorPool::InternalAddGeneratedFile( const void *encoded_file_descriptor, int size )
{
	InitGeneratedPoolOnce();
#line 860 "google/protobuf/descriptor.cc"
	GOOGLE_CHECK( generated_database_->Add(encoded_file_descriptor, size) );
}

const FileDescriptor *DescriptorPool::FindFileByName( const string &name ) const
{
	MutexLockMaybe lock( mutex_ );
	const FileDescriptor *file = tables_->FindFile( name );
	if ( file != NULL )
		return file;
	if ( underlay_ != NULL )
	{
		const FileDescriptor *file = underlay_->FindFileByName( name );
		if ( file != NULL )
			return file;
	}
	if ( TryFindFileInFallbackDatabase( name ) )
	{
		const FileDescriptor *file = tables_->FindFile( name );
		if ( file != NULL )
			return file;
	}
	return NULL;
}

const FileDescriptor *DescriptorPool::FindFileContainingSymbol( const string &name ) const
{
	MutexLockMaybe lock( mutex_ );
	Symbol symbol = tables_->FindSymbol( name );
	if ( !symbol.IsNull() )
		return symbol.GetFile();
	if ( underlay_ != NULL )
	{
		const FileDescriptor *file = underlay_->FindFileContainingSymbol( name );
		if ( file != NULL )
			return file;
	}
	if ( TryFindSymbolInFallbackDatabase( name ) )
	{
		Symbol symbol = tables_->FindSymbol( name );
		if ( !symbol.IsNull() )
			return symbol.GetFile();
	}
	return NULL;
}

const Descriptor *DescriptorPool::FindMessageTypeByName( const string &name ) const
{
	Symbol symbol = tables_->FindByNameHelper( this, name );
	if ( symbol.type == Symbol::MESSAGE )
		return symbol.message;
	return NULL;
}

const FieldDescriptor *DescriptorPool::FindFieldByName( const string &name ) const
{
	Symbol symbol = tables_->FindByNameHelper( this, name );
	if ( symbol.type == Symbol::FIELD && !symbol.field->is_extension() )
		return symbol.field;
	return NULL;
}

const FieldDescriptor *DescriptorPool::FindExtensionByName( const string &name ) const
{
	Symbol symbol = tables_->FindByNameHelper( this, name );
	if ( symbol.type == Symbol::FIELD && symbol.field->is_extension() )
		return symbol.field;
	return NULL;
}

const EnumDescriptor *DescriptorPool::FindEnumTypeByName( const string &name ) const
{
	Symbol symbol = tables_->FindByNameHelper( this, name );
	if ( symbol.type == Symbol::ENUM )
		return symbol.enum_type;
	return NULL;
}

const EnumValueDescriptor *DescriptorPool::FindEnumValueByName( const string &name ) const
{
	Symbol symbol = tables_->FindByNameHelper( this, name );
	if ( symbol.type == Symbol::ENUM_VALUE )
		return symbol.enum_value;
	return NULL;
}

const ServiceDescriptor *DescriptorPool::FindServiceByName( const string &name ) const
{
	Symbol symbol = tables_->FindByNameHelper( this, name );
	if ( symbol.type == Symbol::SERVICE )
		return symbol.service;
	return NULL;
}

const MethodDescriptor *DescriptorPool::FindMethodByName( const string &name ) const
{
	Symbol symbol = tables_->FindByNameHelper( this, name );
	if ( symbol.type == Symbol::METHOD )
		return symbol.method;
	return NULL;
}

const FieldDescriptor *DescriptorPool::FindExtensionByNumber( const Descriptor *type, int number ) const
{
	MutexLockMaybe lock( mutex_ );
	const FieldDescriptor *field = tables_->FindExtension( type, number );
	if ( field != NULL )
		return field;
	if ( underlay_ != NULL )
	{
		const FieldDescriptor *field = underlay_->FindExtensionByNumber( type, number );
		if ( field != NULL )
			return field;
	}
	if ( TryFindExtensionInFallbackDatabase( type, number ) )
	{
		const FieldDescriptor *field = tables_->FindExtension( type, number );
		if ( field != NULL )
			return field;
	}
	return NULL;
}

void DescriptorPool::FindAllExtensions( const Descriptor *type, vector<const FieldDescriptor *> *out ) const
{
	MutexLockMaybe lock( mutex_ );
	if ( fallback_database_ != NULL && tables_->extensions_loaded_.count( type ) == 0 )
	{
		vector<int> numbers;
		if ( fallback_database_->FindAllExtensionNumbers( type->full_name(), &numbers ) )
		{
			for ( int i = 0; i < numbers.size(); ++i )
			{
				int number = numbers[i];
				if ( tables_->FindExtension( type, number ) == NULL )
					TryFindExtensionInFallbackDatabase( type, number );
			}
			tables_->extensions_loaded_.insert( type );
		}
	}
	tables_->FindAllExtensions( type, out );
	if ( underlay_ != NULL )
		underlay_->FindAllExtensions( type, out );
}

const FieldDescriptor *Descriptor::FindFieldByNumber( int number ) const
{
	const FieldDescriptor *field = file()->tables_->FindFieldByNumber( this, number );
	if ( field == NULL || field->is_extension() )
		return NULL;
	return field;
}

const FieldDescriptor *Descriptor::FindFieldByLowercaseName( const string &name ) const
{
	const FieldDescriptor *field = file()->tables_->FindFieldByLowercaseName( this, name );
	if ( field == NULL || field->is_extension() )
		return NULL;
	return field;
}

const FieldDescriptor *Descriptor::FindFieldByCamelcaseName( const string &name ) const
{
	const FieldDescriptor *field = file()->tables_->FindFieldByCamelcaseName( this, name );
	if ( field == NULL || field->is_extension() )
		return NULL;
	return field;
}

const FieldDescriptor *Descriptor::FindFieldByName( const string &name ) const
{
	Symbol symbol = file()->tables_->FindNestedSymbolOfType( this, name, Symbol::FIELD );
	if ( !symbol.IsNull() && !symbol.field->is_extension() )
		return symbol.field;
	return NULL;
}

const FieldDescriptor *Descriptor::FindExtensionByName( const string &name ) const
{
	Symbol symbol = file()->tables_->FindNestedSymbolOfType( this, name, Symbol::FIELD );
	if ( !symbol.IsNull() && symbol.field->is_extension() )
		return symbol.field;
	return NULL;
}

const FieldDescriptor *Descriptor::FindExtensionByLowercaseName( const string &name ) const
{
	const FieldDescriptor *field = file()->tables_->FindFieldByLowercaseName( this, name );
	if ( field == NULL || !field->is_extension() )
		return NULL;
	return field;
}

const FieldDescriptor *Descriptor::FindExtensionByCamelcaseName( const string &name ) const
{
	const FieldDescriptor *field = file()->tables_->FindFieldByCamelcaseName( this, name );
	if ( field == NULL || !field->is_extension() )
		return NULL;
	return field;
}

const Descriptor *Descriptor::FindNestedTypeByName( const string &name ) const
{
	Symbol symbol = file()->tables_->FindNestedSymbolOfType( this, name, Symbol::MESSAGE );
	if ( !symbol.IsNull() )
		return symbol.message;
	return NULL;
}

const EnumDescriptor *Descriptor::FindEnumTypeByName( const string &name ) const
{
	Symbol symbol = file()->tables_->FindNestedSymbolOfType( this, name, Symbol::ENUM );
	if ( !symbol.IsNull() )
		return symbol.enum_type;
	return NULL;
}

const EnumValueDescriptor *Descriptor::FindEnumValueByName( const string &name ) const
{
	Symbol symbol = file()->tables_->FindNestedSymbolOfType( this, name, Symbol::ENUM_VALUE );
	if ( !symbol.IsNull() )
		return symbol.enum_value;
	return NULL;
}

const EnumValueDescriptor *EnumDescriptor::FindValueByName( const string &name ) const
{
	Symbol symbol = file()->tables_->FindNestedSymbolOfType( this, name, Symbol::ENUM_VALUE );
	if ( !symbol.IsNull() )
		return symbol.enum_value;
	return NULL;
}

const EnumValueDescriptor *EnumDescriptor::FindValueByNumber( int number ) const
{
	return file()->tables_->FindEnumValueByNumber( this, number );
}

const MethodDescriptor *ServiceDescriptor::FindMethodByName( const string &name ) const
{
	Symbol symbol = file()->tables_->FindNestedSymbolOfType( this, name, Symbol::METHOD );
	if ( !symbol.IsNull() )
		return symbol.method;
	return NULL;
}

const Descriptor *FileDescriptor::FindMessageTypeByName( const string &name ) const
{
	Symbol symbol = tables_->FindNestedSymbolOfType( this, name, Symbol::MESSAGE );
	if ( !symbol.IsNull() )
		return symbol.message;
	return NULL;
}

const EnumDescriptor *FileDescriptor::FindEnumTypeByName( const string &name ) const
{
	Symbol symbol = tables_->FindNestedSymbolOfType( this, name, Symbol::ENUM );
	if ( !symbol.IsNull() )
		return symbol.enum_type;
	return NULL;
}

const EnumValueDescriptor *FileDescriptor::FindEnumValueByName( const string &name ) const
{
	Symbol symbol = tables_->FindNestedSymbolOfType( this, name, Symbol::ENUM_VALUE );
	if ( !symbol.IsNull() )
		return symbol.enum_value;
	return NULL;
}

const ServiceDescriptor *FileDescriptor::FindServiceByName( const string &name ) const
{
	Symbol symbol = tables_->FindNestedSymbolOfType( this, name, Symbol::SERVICE );
	if ( !symbol.IsNull() )
		return symbol.service;
	return NULL;
}

const FieldDescriptor *FileDescriptor::FindExtensionByName( const string &name ) const
{
	Symbol symbol = tables_->FindNestedSymbolOfType( this, name, Symbol::FIELD );
	if ( !symbol.IsNull() && symbol.field->is_extension() )
		return symbol.field;
	return NULL;
}

const FieldDescriptor *FileDescriptor::FindExtensionByLowercaseName( const string &name ) const
{
	const FieldDescriptor *field = tables_->FindFieldByLowercaseName( this, name );
	if ( field == NULL || !field->is_extension() )
		return NULL;
	return field;
}

const FieldDescriptor *FileDescriptor::FindExtensionByCamelcaseName( const string &name ) const
{
	const FieldDescriptor *field = tables_->FindFieldByCamelcaseName( this, name );
	if ( field == NULL || !field->is_extension() )
		return NULL;
	return field;
}

bool Descriptor::IsExtensionNumber( int number ) const
{
	for ( int i = 0; i < extension_range_count(); ++i )
	{
		if ( extension_range( i )->start <= number && number < extension_range( i )->end )
			return true;
	}
	return false;
}

bool DescriptorPool::TryFindFileInFallbackDatabase( const string &name ) const
{
	if ( fallback_database_ == NULL )
		return false;
	if ( tables_->known_bad_files_.count( name ) > 0 )
		return false;
	FileDescriptorProto file;
	if ( !fallback_database_->FindFileByName( name, &file ) || BuildFileFromDatabase( file ) == NULL )
	{
		tables_->known_bad_files_.insert( name );
		return false;
	}
	return true;
}

bool DescriptorPool::TryFindSymbolInFallbackDatabase( const string &name ) const
{
	if ( fallback_database_ == NULL )
		return false;
	FileDescriptorProto file;
	if ( !fallback_database_->FindFileContainingSymbol( name, &file ) )
		return false;
	if ( tables_->FindFile( file.name() ) != NULL )
		return false;
	if ( BuildFileFromDatabase( file ) == NULL )
		return false;
	return true;
}

bool DescriptorPool::TryFindExtensionInFallbackDatabase( const Descriptor *type, int number ) const
{
	if ( fallback_database_ == NULL )
		return false;
	FileDescriptorProto file;
	if ( !fallback_database_->FindFileContainingExtension( type->full_name(), number, &file ) )
		return false;
	if ( tables_->FindFile( file.name() ) != NULL )
		return false;
	if ( BuildFileFromDatabase( file ) == NULL )
		return false;
	return true;
}

string FieldDescriptor::DefaultValueAsString( bool quote ) const
{
#line 1291 "google/protobuf/descriptor.cc"
	GOOGLE_DCHECK( has_default_value() ) << "No default value";
	switch ( cpp_type() )
	{
	case CPPTYPE_INT32:  return SimpleItoa( default_value_int32() );
	case CPPTYPE_INT64:  return SimpleItoa( default_value_int64() );
	case CPPTYPE_UINT32: return SimpleItoa( default_value_uint32() );
	case CPPTYPE_UINT64: return SimpleItoa( default_value_uint64() );
	case CPPTYPE_FLOAT:  return SimpleFtoa( default_value_float() );
	case CPPTYPE_DOUBLE: return SimpleDtoa( default_value_double() );
	case CPPTYPE_BOOL:   return default_value_bool() ? "true" : "false";
	case CPPTYPE_STRING:
		if ( quote )
			return "\"" + CEscape( default_value_string() ) + "\"";
		if ( type() == TYPE_BYTES )
			return CEscape( default_value_string() );
		return default_value_string();
	case CPPTYPE_ENUM:
		return default_value_enum()->name();
	case CPPTYPE_MESSAGE:
#line 1329 "google/protobuf/descriptor.cc"
		GOOGLE_LOG( FATAL ) << "Messages can't have default values!";
		break;
	}
#line 1332 "google/protobuf/descriptor.cc"
	GOOGLE_LOG( FATAL ) << "Can't get here: failed to get default value as string";
	return "";
}

void FileDescriptor::CopyTo( FileDescriptorProto *proto ) const
{
	proto->set_name( name() );
	if ( !package().empty() )
		proto->set_package( package() );
	for ( int i = 0; i < dependency_count(); ++i )
		proto->add_dependency( dependency( i )->name() );
	for ( int i = 0; i < message_type_count(); ++i )
		message_type( i )->CopyTo( proto->add_message_type() );
	for ( int i = 0; i < enum_type_count(); ++i )
		enum_type( i )->CopyTo( proto->add_enum_type() );
	for ( int i = 0; i < service_count(); ++i )
		service( i )->CopyTo( proto->add_service() );
	for ( int i = 0; i < extension_count(); ++i )
		extension( i )->CopyTo( proto->add_extension() );
	if ( &options() != &FileOptions::default_instance() )
		proto->mutable_options()->CopyFrom( options() );
}

void Descriptor::CopyTo( DescriptorProto *proto ) const
{
	proto->set_name( name() );
	for ( int i = 0; i < field_count(); ++i )
		field( i )->CopyTo( proto->add_field() );
	for ( int i = 0; i < nested_type_count(); ++i )
		nested_type( i )->CopyTo( proto->add_nested_type() );
	for ( int i = 0; i < enum_type_count(); ++i )
		enum_type( i )->CopyTo( proto->add_enum_type() );
	for ( int i = 0; i < extension_range_count(); ++i )
	{
		DescriptorProto::ExtensionRange *range = proto->add_extension_range();
		range->set_start( extension_range( i )->start );
		range->set_end( extension_range( i )->end );
	}
	for ( int i = 0; i < extension_count(); ++i )
		extension( i )->CopyTo( proto->add_extension() );
	if ( &options() != &MessageOptions::default_instance() )
		proto->mutable_options()->CopyFrom( options() );
}

void FieldDescriptor::CopyTo( FieldDescriptorProto *proto ) const
{
	proto->set_name( name() );
	proto->set_number( number() );
	proto->set_label( static_cast<FieldDescriptorProto::Label>( internal::implicit_cast<int>( label() ) ) );
	proto->set_type( static_cast<FieldDescriptorProto::Type>( internal::implicit_cast<int>( type() ) ) );
	if ( is_extension() )
	{
		if ( !containing_type()->is_unqualified_placeholder_ )
			proto->set_extendee( "." );
		proto->mutable_extendee()->append( containing_type()->full_name() );
	}
	if ( cpp_type() == CPPTYPE_MESSAGE )
	{
		if ( message_type()->is_placeholder_ )
			proto->clear_type();
		if ( !message_type()->is_unqualified_placeholder_ )
			proto->set_type_name( "." );
		proto->mutable_type_name()->append( message_type()->full_name() );
	}
	else if ( cpp_type() == CPPTYPE_ENUM )
	{
		if ( !enum_type()->is_unqualified_placeholder_ )
			proto->set_type_name( "." );
		proto->mutable_type_name()->append( enum_type()->full_name() );
	}
	if ( has_default_value() )
		proto->set_default_value( DefaultValueAsString( false ) );
	if ( &options() != &FieldOptions::default_instance() )
		proto->mutable_options()->CopyFrom( options() );
}

void EnumDescriptor::CopyTo( EnumDescriptorProto *proto ) const
{
	proto->set_name( name() );
	for ( int i = 0; i < value_count(); ++i )
		value( i )->CopyTo( proto->add_value() );
	if ( &options() != &EnumOptions::default_instance() )
		proto->mutable_options()->CopyFrom( options() );
}

void EnumValueDescriptor::CopyTo( EnumValueDescriptorProto *proto ) const
{
	proto->set_name( name() );
	proto->set_number( number() );
	if ( &options() != &EnumValueOptions::default_instance() )
		proto->mutable_options()->CopyFrom( options() );
}

void ServiceDescriptor::CopyTo( ServiceDescriptorProto *proto ) const
{
	proto->set_name( name() );
	for ( int i = 0; i < method_count(); ++i )
		method( i )->CopyTo( proto->add_method() );
	if ( &options() != &ServiceOptions::default_instance() )
		proto->mutable_options()->CopyFrom( options() );
}

void MethodDescriptor::CopyTo( MethodDescriptorProto *proto ) const
{
	proto->set_name( name() );
	if ( !input_type()->is_unqualified_placeholder_ )
		proto->set_input_type( "." );
	proto->mutable_input_type()->append( input_type()->full_name() );
	if ( !output_type()->is_unqualified_placeholder_ )
		proto->set_output_type( "." );
	proto->mutable_output_type()->append( output_type()->full_name() );
	if ( &options() != &MethodOptions::default_instance() )
		proto->mutable_options()->CopyFrom( options() );
}

using strings::SubstituteAndAppend;

namespace {
bool RetrieveOptions( const Message &options, vector<string> *out )
{
	out->clear();
	const Reflection *reflection = options.GetReflection();
	vector<const FieldDescriptor *> fields;
	reflection->ListFields( options, &fields );
	for ( int i = 0; i < fields.size(); ++i )
	{
		if ( fields[i]->cpp_type() == FieldDescriptor::CPPTYPE_MESSAGE )
			continue;
		int count = 1;
		bool repeated = false;
		if ( fields[i]->is_repeated() )
		{
			count = reflection->FieldSize( options, fields[i] );
			repeated = true;
		}

		for ( int j = 0; j < count; ++j )
		{
			string value;
			// The embedded runtime passes the repeated count here, even on the first iteration.
			TextFormat::PrintFieldValueToString( options, fields[i], repeated ? count : -1, &value );
			out->push_back( fields[i]->name() + " = " + value );
		}
	}
	return !out->empty();
}

bool FormatBracketedOptions( const Message &options, string *out )
{
	vector<string> values;
	if ( RetrieveOptions( options, &values ) )
		out->append( JoinStrings( values, ", " ) );
	return !values.empty();
}

bool FormatLineOptions( int depth, const Message &options, string *out )
{
	string prefix( depth * 2, ' ' );
	vector<string> values;
	if ( RetrieveOptions( options, &values ) )
	{
		for ( int i = 0; i < values.size(); ++i )
			SubstituteAndAppend( out, "$0option $1;\n", prefix, values[i] );
	}
	return !values.empty();
}
}

string FileDescriptor::DebugString() const
{
	string result = "syntax = \"proto2\";\n\n";
	for ( int i = 0; i < dependency_count(); ++i )
		SubstituteAndAppend( &result, "import \"$0\";\n", dependency( i )->name() );
	if ( !package().empty() )
		SubstituteAndAppend( &result, "package $0;\n\n", package() );
	if ( FormatLineOptions( 0, options(), &result ) )
		result.append( "\n" );

	for ( int i = 0; i < enum_type_count(); ++i )
	{
		enum_type( i )->DebugString( 0, &result );
		result.append( "\n" );
	}

	std::set<const Descriptor *> groups;
	for ( int i = 0; i < extension_count(); ++i )
	{
		if ( extension( i )->type() == FieldDescriptor::TYPE_GROUP )
			groups.insert( extension( i )->message_type() );
	}
	for ( int i = 0; i < message_type_count(); ++i )
	{
		if ( groups.count( message_type( i ) ) == 0 )
		{
			SubstituteAndAppend( &result, "message $0", message_type( i )->name() );
			message_type( i )->DebugString( 0, &result );
			result.append( "\n" );
		}
	}
	for ( int i = 0; i < service_count(); ++i )
	{
		service( i )->DebugString( &result );
		result.append( "\n" );
	}

	const Descriptor *extendee = NULL;
	for ( int i = 0; i < extension_count(); ++i )
	{
		if ( extension( i )->containing_type() != extendee )
		{
			if ( i > 0 )
				result.append( "}\n\n" );
			extendee = extension( i )->containing_type();
			SubstituteAndAppend( &result, "extend .$0 {\n", extendee->full_name() );
		}
		extension( i )->DebugString( 1, &result );
	}
	if ( extension_count() > 0 )
		result.append( "}\n\n" );
	return result;
}

string Descriptor::DebugString() const
{
	string result;
	SubstituteAndAppend( &result, "message $0", name() );
	DebugString( 0, &result );
	return result;
}

void Descriptor::DebugString( int depth, string *out ) const
{
	string prefix( depth * 2, ' ' );
	++depth;
	out->append( " {\n" );
	FormatLineOptions( depth, options(), out );

	std::set<const Descriptor *> groups;
	for ( int i = 0; i < field_count(); ++i )
	{
		if ( field( i )->type() == FieldDescriptor::TYPE_GROUP )
			groups.insert( field( i )->message_type() );
	}
	for ( int i = 0; i < extension_count(); ++i )
	{
		if ( extension( i )->type() == FieldDescriptor::TYPE_GROUP )
			groups.insert( extension( i )->message_type() );
	}
	for ( int i = 0; i < nested_type_count(); ++i )
	{
		if ( groups.count( nested_type( i ) ) == 0 )
		{
			SubstituteAndAppend( out, "$0  message $1", prefix, nested_type( i )->name() );
			nested_type( i )->DebugString( depth, out );
		}
	}
	for ( int i = 0; i < enum_type_count(); ++i )
		enum_type( i )->DebugString( depth, out );
	for ( int i = 0; i < field_count(); ++i )
		field( i )->DebugString( depth, out );
	for ( int i = 0; i < extension_range_count(); ++i )
	{
		SubstituteAndAppend( out, "$0  extensions $1 to $2;\n", prefix,
			extension_range( i )->start, extension_range( i )->end - 1 );
	}

	const Descriptor *extendee = NULL;
	for ( int i = 0; i < extension_count(); ++i )
	{
		if ( extension( i )->containing_type() != extendee )
		{
			if ( i > 0 )
				SubstituteAndAppend( out, "$0  }\n", prefix );
			extendee = extension( i )->containing_type();
			SubstituteAndAppend( out, "$0  extend .$1 {\n", prefix, extendee->full_name() );
		}
		extension( i )->DebugString( depth + 1, out );
	}
	if ( extension_count() > 0 )
		SubstituteAndAppend( out, "$0  }\n", prefix );
	SubstituteAndAppend( out, "$0}\n", prefix );
}

string FieldDescriptor::DebugString() const
{
	string result;
	int depth = 0;
	if ( is_extension() )
	{
		SubstituteAndAppend( &result, "extend .$0 {\n", containing_type()->full_name() );
		depth = 1;
	}
	DebugString( depth, &result );
	if ( is_extension() )
		result.append( "}\n" );
	return result;
}

void FieldDescriptor::DebugString( int depth, string *out ) const
{
	string prefix( depth * 2, ' ' );
	string type_name;
	switch ( type() )
	{
	case TYPE_MESSAGE:
		type_name = "." + message_type()->full_name();
		break;
	case TYPE_ENUM:
		type_name = "." + enum_type()->full_name();
		break;
	default:
		type_name = kTypeToName[type()];
	}
	SubstituteAndAppend( out, "$0$1 $2 $3 = $4", prefix, kLabelToName[label()], type_name,
		type() == TYPE_GROUP ? message_type()->name() : name(), number() );

	bool bracket = false;
	if ( has_default_value() )
	{
		bracket = true;
		SubstituteAndAppend( out, " [default = $0", DefaultValueAsString( true ) );
	}
	string values;
	if ( FormatBracketedOptions( options(), &values ) )
	{
		out->append( bracket ? ", " : " [" );
		bracket = true;
		out->append( values );
	}
	if ( bracket )
		out->append( "]" );

	if ( type() == TYPE_GROUP )
		message_type()->DebugString( depth, out );
	else
		out->append( ";\n" );
}

string EnumDescriptor::DebugString() const
{
	string result;
	DebugString( 0, &result );
	return result;
}

void EnumDescriptor::DebugString( int depth, string *out ) const
{
	string prefix( depth * 2, ' ' );
	++depth;
	SubstituteAndAppend( out, "$0enum $1 {\n", prefix, name() );
	FormatLineOptions( depth, options(), out );
	for ( int i = 0; i < value_count(); ++i )
		value( i )->DebugString( depth, out );
	SubstituteAndAppend( out, "$0}\n", prefix );
}

string EnumValueDescriptor::DebugString() const
{
	string result;
	DebugString( 0, &result );
	return result;
}

void EnumValueDescriptor::DebugString( int depth, string *out ) const
{
	string prefix( depth * 2, ' ' );
	SubstituteAndAppend( out, "$0$1 = $2", prefix, name(), number() );
	string values;
	if ( FormatBracketedOptions( options(), &values ) )
		SubstituteAndAppend( out, " [$0]", values );
	out->append( ";\n" );
}

string ServiceDescriptor::DebugString() const
{
	string result;
	DebugString( &result );
	return result;
}

void ServiceDescriptor::DebugString( string *out ) const
{
	SubstituteAndAppend( out, "service $0 {\n", name() );
	FormatLineOptions( 1, options(), out );
	for ( int i = 0; i < method_count(); ++i )
		method( i )->DebugString( 1, out );
	out->append( "}\n" );
}

string MethodDescriptor::DebugString() const
{
	string result;
	DebugString( 0, &result );
	return result;
}

void MethodDescriptor::DebugString( int depth, string *out ) const
{
	string prefix( depth * 2, ' ' );
	++depth;
	SubstituteAndAppend( out, "$0rpc $1(.$2) returns (.$3)", prefix, name(),
		input_type()->full_name(), output_type()->full_name() );
	string values;
	if ( FormatLineOptions( depth, options(), &values ) )
		SubstituteAndAppend( out, " {\n$0$1}\n", values, prefix );
	else
		out->append( ";\n" );
}

namespace {
struct OptionsToInterpret
{
	OptionsToInterpret( const string &scope, const string &name, const Message *input, Message *output ) :
		scope( scope ), name( name ), original( input ), options( output ) {}

	string scope;
	string name;
	const Message *original;
	Message *options;
};
}

typedef DescriptorPool::ErrorCollector ErrorCollector;

class DescriptorBuilder
{
public:
	DescriptorBuilder( const DescriptorPool *pool, DescriptorPool::Tables *tables, ErrorCollector *collector );
	~DescriptorBuilder();
	const FileDescriptor *BuildFile( const FileDescriptorProto &proto );

private:
	enum PlaceholderType { PLACEHOLDER_MESSAGE, PLACEHOLDER_ENUM, PLACEHOLDER_EXTENDABLE_MESSAGE };
	enum ResolveMode { ALL_SYMBOLS, TYPES_ONLY };

	void AddError( const string &, const Message &, ErrorCollector::ErrorLocation, const string & );
	void AddNotDefinedError( const string &, const Message &, ErrorCollector::ErrorLocation, const string & );
	bool IsInPackage( const FileDescriptor *, const string & );
	Symbol FindSymbolNotEnforcingDeps( const string & );
	Symbol FindSymbol( const string & );
	Symbol LookupSymbolNoPlaceholder( const string &, const string &, ResolveMode );
	Symbol LookupSymbol( const string &, const string &, PlaceholderType, ResolveMode );
	Symbol NewPlaceholder( const string &, PlaceholderType );
	const FileDescriptor *NewPlaceholderFile( const string & );
	bool AddSymbol( const string &, const void *, const string &, const Message &, Symbol );
	void AddPackage( const string &, const Message &, const FileDescriptor * );
	void ValidateSymbolName( const string &, const string &, const Message & );
	bool ValidateQualifiedName( const string & );

	template<class T> void AllocateArray( int count, T **out )
	{
		*out = tables_->AllocateArray<T>( count );
	}

	template<class T> void AllocateOptionsImpl( const string &scope, const string &name,
		const typename T::OptionsType &options, T *out )
	{
		typename T::OptionsType *const type = NULL;
		typename T::OptionsType *result = tables_->AllocateMessage( type );
		result->CopyFrom( options );
		out->options_ = result;
		if ( result->uninterpreted_option_size() > 0 )
			options_to_interpret_.push_back( OptionsToInterpret( scope, name, &options, result ) );
	}

	template<class T> void AllocateOptions( const typename T::OptionsType &options, T *out )
	{
		AllocateOptionsImpl( out->full_name(), out->full_name(), options, out );
	}

	void AllocateOptions( const FileOptions &, FileDescriptor * );
	void BuildMessage( const DescriptorProto &, const Descriptor *, Descriptor * );
	void BuildFieldOrExtension( const FieldDescriptorProto &, const Descriptor *, FieldDescriptor *, bool );
	void BuildField( const FieldDescriptorProto &proto, const Descriptor *parent, FieldDescriptor *out )
	{
		BuildFieldOrExtension( proto, parent, out, false );
	}

	void BuildExtension( const FieldDescriptorProto &proto, const Descriptor *parent, FieldDescriptor *out )
	{
		BuildFieldOrExtension( proto, parent, out, true );
	}

	void BuildExtensionRange( const DescriptorProto::ExtensionRange &, const Descriptor *, Descriptor::ExtensionRange * );
	void BuildEnum( const EnumDescriptorProto &, const Descriptor *, EnumDescriptor * );
	void BuildEnumValue( const EnumValueDescriptorProto &, const EnumDescriptor *, EnumValueDescriptor * );
	void BuildService( const ServiceDescriptorProto &, const void *, ServiceDescriptor * );
	void BuildMethod( const MethodDescriptorProto &, const ServiceDescriptor *, MethodDescriptor * );

	void CrossLinkFile( FileDescriptor *, const FileDescriptorProto & );
	void CrossLinkMessage( Descriptor *, const DescriptorProto & );
	void CrossLinkField( FieldDescriptor *, const FieldDescriptorProto & );
	void CrossLinkEnum( EnumDescriptor *, const EnumDescriptorProto & );
	void CrossLinkEnumValue( EnumValueDescriptor *, const EnumValueDescriptorProto & );
	void CrossLinkService( ServiceDescriptor *, const ServiceDescriptorProto & );
	void CrossLinkMethod( MethodDescriptor *, const MethodDescriptorProto & );
	void ValidateFileOptions( FileDescriptor *, const FileDescriptorProto & );
	void ValidateMessageOptions( Descriptor *, const DescriptorProto & );
	void ValidateFieldOptions( FieldDescriptor *, const FieldDescriptorProto & );
	void ValidateEnumOptions( EnumDescriptor *, const EnumDescriptorProto & );
	void ValidateEnumValueOptions( EnumValueDescriptor *, const EnumValueDescriptorProto & );
	void ValidateServiceOptions( ServiceDescriptor *, const ServiceDescriptorProto & );
	void ValidateMethodOptions( MethodDescriptor *, const MethodDescriptorProto & );
	void ValidateMapKey( FieldDescriptor *, const FieldDescriptorProto & );

	class OptionInterpreter
	{
	public:
		explicit OptionInterpreter( DescriptorBuilder *builder );
		~OptionInterpreter();
		bool InterpretOptions( OptionsToInterpret *options );

	private:
		typedef vector<const FieldDescriptor *>::const_iterator FieldIterator;
		bool InterpretSingleOption( Message * );
		void AddWithoutInterpreting( const UninterpretedOption &, Message * );
		bool ExamineIfOptionIsSet( FieldIterator, FieldIterator, const FieldDescriptor *, const string &, const UnknownFieldSet & );
		bool SetOptionValue( const FieldDescriptor *, UnknownFieldSet * );
		void SetInt32( int, int32, FieldDescriptor::Type, UnknownFieldSet * );
		void SetInt64( int, int64, FieldDescriptor::Type, UnknownFieldSet * );
		void SetUInt32( int, uint32, FieldDescriptor::Type, UnknownFieldSet * );
		void SetUInt64( int, uint64, FieldDescriptor::Type, UnknownFieldSet * );

		bool AddOptionError( ErrorCollector::ErrorLocation location, const string &message )
		{
			builder_->AddError( options_->name, *option_, location, message );
			return false;
		}
		bool AddNameError( const string &s ) { return AddOptionError( ErrorCollector::OPTION_NAME, s ); }
		bool AddValueError( const string &s ) { return AddOptionError( ErrorCollector::OPTION_VALUE, s ); }

		DescriptorBuilder *builder_;
		OptionsToInterpret *options_;
		const UninterpretedOption *option_;
	};

	static bool get_allow_unknown( const DescriptorPool *pool ) { return pool->allow_unknown_; }
	static bool get_is_placeholder( const Descriptor *message ) { return message->is_placeholder_; }

	const DescriptorPool *pool_;
	DescriptorPool::Tables *tables_;
	ErrorCollector *collector_;
	vector<OptionsToInterpret> options_to_interpret_;
	bool had_errors_;
	string filename_;
	FileDescriptor *file_;
	FileDescriptorTables *file_tables_;
	const FileDescriptor *missing_import_;
	string missing_symbol_;
	GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( DescriptorBuilder );
};

const FileDescriptor *DescriptorPool::BuildFile( const FileDescriptorProto &proto )
{
#line 2176 "google/protobuf/descriptor.cc"
	GOOGLE_CHECK( fallback_database_ == NULL )
		<< "Cannot call BuildFile on a DescriptorPool that uses a DescriptorDatabase.  "
		   "You must instead find a way to get your file into the underlying database.";
#line 2180 "google/protobuf/descriptor.cc"
	GOOGLE_CHECK( mutex_ == NULL );
	return DescriptorBuilder( this, tables_.get(), NULL ).BuildFile( proto );
}

const FileDescriptor *DescriptorPool::BuildFileCollectingErrors( const FileDescriptorProto &proto, ErrorCollector *collector )
{
#line 2187 "google/protobuf/descriptor.cc"
	GOOGLE_CHECK( fallback_database_ == NULL )
		<< "Cannot call BuildFile on a DescriptorPool that uses a DescriptorDatabase.  "
		   "You must instead find a way to get your file into the underlying database.";
#line 2191 "google/protobuf/descriptor.cc"
	GOOGLE_CHECK( mutex_ == NULL );
	return DescriptorBuilder( this, tables_.get(), collector ).BuildFile( proto );
}

const FileDescriptor *DescriptorPool::BuildFileFromDatabase( const FileDescriptorProto &proto ) const
{
	mutex_->AssertHeld();
	return DescriptorBuilder( this, tables_.get(), default_error_collector_ ).BuildFile( proto );
}

DescriptorBuilder::DescriptorBuilder( const DescriptorPool *pool, DescriptorPool::Tables *tables, ErrorCollector *collector ) :
	pool_( pool ), tables_( tables ), collector_( collector ), had_errors_( false ), missing_import_( NULL )
{
}

DescriptorBuilder::~DescriptorBuilder() {}

void DescriptorBuilder::AddError( const string &element, const Message &proto,
	ErrorCollector::ErrorLocation location, const string &message )
{
	if ( collector_ == NULL )
	{
		if ( !had_errors_ )
		{
#line 2222 "google/protobuf/descriptor.cc"
			GOOGLE_LOG( ERROR ) << "Invalid proto descriptor for file \"" << filename_ << "\":";
		}
#line 2225 "google/protobuf/descriptor.cc"
		GOOGLE_LOG( ERROR ) << "  " << element << ": " << message;
	}
	else
		collector_->AddError( filename_, element, &proto, location, message );
	had_errors_ = true;
}

void DescriptorBuilder::AddNotDefinedError( const string &element, const Message &proto,
	ErrorCollector::ErrorLocation location, const string &name )
{
	if ( missing_import_ == NULL )
		AddError( element, proto, location, "\"" + name + "\" is not defined." );
	else
		AddError( element, proto, location, "\"" + missing_symbol_ + "\" seems to be defined in \"" +
			missing_import_->name() + "\", which is not imported by \"" + filename_ +
			"\".  To use it here, please add the necessary import." );
}

bool DescriptorBuilder::IsInPackage( const FileDescriptor *file, const string &package )
{
	return HasPrefixString( file->package(), package ) &&
		( file->package().size() == package.size() || file->package()[package.size()] == '.' );
}

Symbol DescriptorBuilder::FindSymbolNotEnforcingDeps( const string &name )
{
	Symbol symbol;
	const DescriptorPool *pool = pool_;
	for ( ;; )
	{
		MutexLockMaybe lock( pool == pool_ ? NULL : pool->mutex_ );
		symbol = pool->tables_->FindSymbol( name );
		if ( !symbol.IsNull() )
			break;
		if ( pool->underlay_ == NULL )
			return kNullSymbol;
		pool = pool->underlay_;
	}
	return symbol;
}

Symbol DescriptorBuilder::FindSymbol( const string &name )
{
	Symbol symbol = FindSymbolNotEnforcingDeps( name );
	if ( !pool_->enforce_dependencies_ )
		return symbol;

	const FileDescriptor *source = symbol.GetFile();
	if ( source == file_ )
		return symbol;
	for ( int i = 0; i < file_->dependency_count(); ++i )
	{
		if ( file_->dependency( i ) == source )
			return symbol;
	}
	if ( symbol.type == Symbol::PACKAGE )
	{
		if ( IsInPackage( file_, name ) )
			return symbol;
		for ( int i = 0; i < file_->dependency_count(); ++i )
		{
			if ( file_->dependency( i ) != NULL && IsInPackage( file_->dependency( i ), name ) )
				return symbol;
		}
	}
	missing_import_ = source;
	missing_symbol_ = name;
	return kNullSymbol;
}

Symbol DescriptorBuilder::LookupSymbolNoPlaceholder( const string &name, const string &scope, ResolveMode resolve )
{
	missing_import_ = NULL;
	if ( name.size() > 0 && name[0] == '.' )
		return FindSymbol( name.substr( 1 ) );

	int dot = name.find_first_of( '.' );
	string first;
	if ( dot == string::npos )
		first = name;
	else
		first = name.substr( 0, dot );

	string current = scope;
	for ( ;; )
	{
		string::size_type pos = current.find_last_of( '.' );
		if ( pos == string::npos )
			return FindSymbol( name );
		current.erase( pos );
		string::size_type length = current.size();
		current.append( 1, '.' );
		current.append( first );
		Symbol symbol = FindSymbol( current );
		if ( !symbol.IsNull() )
		{
			if ( first.size() < name.size() )
			{
				if ( symbol.IsAggregate() )
				{
					current.append( name, first.size(), name.size() - first.size() );
					return FindSymbol( current );
				}
			}
			else if ( resolve == TYPES_ONLY && !symbol.IsType() )
			{
				// A value with the same name does not hide types in an outer scope.
			}
			else
				return symbol;
		}
		current.erase( length );
	}
}

Symbol DescriptorBuilder::LookupSymbol( const string &name, const string &scope,
	PlaceholderType placeholder, ResolveMode resolve )
{
	Symbol symbol = LookupSymbolNoPlaceholder( name, scope, resolve );
	if ( symbol.IsNull() && pool_->allow_unknown_ )
		symbol = NewPlaceholder( name, placeholder );
	return symbol;
}

Symbol DescriptorBuilder::NewPlaceholder( const string &name, PlaceholderType kind )
{
	if ( !ValidateQualifiedName( name ) )
		return kNullSymbol;

	const string *full_name;
	if ( name[0] == '.' )
		full_name = tables_->AllocateString( name.substr( 1 ) );
	else
		full_name = tables_->AllocateString( name );

	const string *local_name;
	const string *package;
	string::size_type dot = full_name->find_last_of( '.' );
	if ( dot != string::npos )
	{
		package = tables_->AllocateString( full_name->substr( 0, dot ) );
		local_name = tables_->AllocateString( full_name->substr( dot + 1 ) );
	}
	else
	{
		package = &kEmptyString;
		local_name = full_name;
	}

	FileDescriptor *file = tables_->Allocate<FileDescriptor>();
	memset( file, 0, sizeof( *file ) );
	file->name_ = tables_->AllocateString( *full_name + ".placeholder.proto" );
	file->package_ = package;
	file->pool_ = pool_;
	file->options_ = &FileOptions::default_instance();
	file->tables_ = &FileDescriptorTables::kEmpty;
	if ( kind == PLACEHOLDER_ENUM )
	{
		file->enum_type_count_ = 1;
		file->enum_types_ = tables_->AllocateArray<EnumDescriptor>( 1 );
		EnumDescriptor *type = file->enum_types_;
		memset( type, 0, sizeof( *type ) );
		type->full_name_ = full_name;
		type->name_ = local_name;
		type->file_ = file;
		type->options_ = &EnumOptions::default_instance();
		type->is_placeholder_ = true;
		type->is_unqualified_placeholder_ = name[0] != '.';

		type->value_count_ = 1;
		type->values_ = tables_->AllocateArray<EnumValueDescriptor>( 1 );
		EnumValueDescriptor *value = type->values_;
		memset( value, 0, sizeof( *value ) );
		value->name_ = tables_->AllocateString( "PLACEHOLDER_VALUE" );
		value->full_name_ = package->empty() ? value->name_ :
			tables_->AllocateString( *package + ".PLACEHOLDER_VALUE" );
		value->number_ = 0;
		value->type_ = type;
		value->options_ = &EnumValueOptions::default_instance();
		return Symbol( type );
	}
	else
	{
		file->message_type_count_ = 1;
		file->message_types_ = tables_->AllocateArray<Descriptor>( 1 );
		Descriptor *type = file->message_types_;
		memset( type, 0, sizeof( *type ) );
		type->full_name_ = full_name;
		type->name_ = local_name;
		type->file_ = file;
		type->options_ = &MessageOptions::default_instance();
		type->is_placeholder_ = true;
		type->is_unqualified_placeholder_ = name[0] != '.';
		if ( kind == PLACEHOLDER_EXTENDABLE_MESSAGE )
		{
			type->extension_range_count_ = 1;
			type->extension_ranges_ = tables_->AllocateArray<Descriptor::ExtensionRange>( 1 );
			type->extension_ranges_->start = 1;
			type->extension_ranges_->end = FieldDescriptor::kMaxNumber + 1;
		}
		return Symbol( type );
	}
}

const FileDescriptor *DescriptorBuilder::NewPlaceholderFile( const string &name )
{
	FileDescriptor *file = tables_->Allocate<FileDescriptor>();
	memset( file, 0, sizeof( *file ) );
	file->name_ = tables_->AllocateString( name );
	file->package_ = &kEmptyString;
	file->pool_ = pool_;
	file->options_ = &FileOptions::default_instance();
	file->tables_ = &FileDescriptorTables::kEmpty;
	return file;
}

bool DescriptorBuilder::AddSymbol( const string &full_name, const void *parent, const string &name,
	const Message &proto, Symbol symbol )
{
	if ( parent == NULL )
		parent = file_;
	if ( tables_->AddSymbol( full_name, symbol ) )
	{
		if ( !file_tables_->AddAliasUnderParent( parent, name, symbol ) )
		{
#line 2525 "google/protobuf/descriptor.cc"
			GOOGLE_LOG( DFATAL ) << "\"" << full_name << "\" not previously defined in symbols_by_name_, "
				"but was defined in symbols_by_parent_; this shouldn't be possible.";
			return false;
		}
		return true;
	}
	else
	{
		const FileDescriptor *other = tables_->FindSymbol( full_name ).GetFile();
		if ( other == file_ )
		{
			string::size_type dot = full_name.find_last_of( '.' );
			if ( dot == string::npos )
				AddError( full_name, proto, ErrorCollector::NAME, "\"" + full_name + "\" is already defined." );
			else
				AddError( full_name, proto, ErrorCollector::NAME, "\"" + full_name.substr( dot + 1 ) +
					"\" is already defined in \"" + full_name.substr( 0, dot ) + "\"." );
		}
		else
			AddError( full_name, proto, ErrorCollector::NAME, "\"" + full_name + "\" is already defined in file \"" +
				other->name() + "\"." );
		return false;
	}
}

void DescriptorBuilder::AddPackage( const string &name, const Message &proto, const FileDescriptor *file )
{
	if ( tables_->AddSymbol( name, Symbol( file ) ) )
	{
		string::size_type dot = name.find_last_of( '.' );
		if ( dot == string::npos )
			ValidateSymbolName( name, name, proto );
		else
		{
			const string *parent = tables_->AllocateString( name.substr( 0, dot ) );
			AddPackage( *parent, proto, file );
			ValidateSymbolName( name.substr( dot + 1 ), name, proto );
		}
	}
	else
	{
		Symbol symbol = tables_->FindSymbol( name );
		if ( symbol.type != Symbol::PACKAGE )
			AddError( name, proto, ErrorCollector::NAME, "\"" + name +
				"\" is already defined (as something other than a package) in file \"" + symbol.GetFile()->name() + "\"." );
	}
}

void DescriptorBuilder::ValidateSymbolName( const string &name, const string &full_name, const Message &proto )
{
	if ( name.empty() )
	{
		AddError( full_name, proto, ErrorCollector::NAME, "Missing name." );
	}
	else for ( int i = 0; i < name.size(); ++i )
	{
		if ( !( ( name[i] >= 'a' && name[i] <= 'z' ) || ( name[i] >= 'A' && name[i] <= 'Z' ) ||
			( name[i] >= '0' && name[i] <= '9' ) || name[i] == '_' ) )
			AddError( full_name, proto, ErrorCollector::NAME, "\"" + name + "\" is not a valid identifier." );
	}
}

bool DescriptorBuilder::ValidateQualifiedName( const string &name )
{
	bool dot = false;
	for ( int i = 0; i < name.size(); ++i )
	{
		if ( ( name[i] >= 'a' && name[i] <= 'z' ) || ( name[i] >= 'A' && name[i] <= 'Z' ) ||
			( name[i] >= '0' && name[i] <= '9' ) || name[i] == '_' )
			dot = false;
		else if ( name[i] == '.' )
		{
			if ( dot )
				return false;
			dot = true;
		}
		else
			return false;
	}
	return !name.empty() && !dot;
}

void DescriptorBuilder::AllocateOptions( const FileOptions &options, FileDescriptor *out )
{
	AllocateOptionsImpl( out->package() + ".dummy", out->name(), options, out );
}

using strings::Substitute;

const FileDescriptor *DescriptorBuilder::BuildFile( const FileDescriptorProto &proto )
{
	filename_ = proto.name();
	const FileDescriptor *existing = tables_->FindFile( filename_ );
	if ( existing != NULL )
	{
		FileDescriptorProto copy;
		existing->CopyTo( &copy );
		if ( copy.SerializeAsString() == proto.SerializeAsString() )
			return existing;
	}

	for ( int i = 0; i < tables_->pending_files_.size(); ++i )
	{
		if ( tables_->pending_files_[i] == proto.name() )
		{
			string message( "File recursively imports itself: " );
			for ( ; i < tables_->pending_files_.size(); ++i )
			{
				message.append( tables_->pending_files_[i] );
				message.append( " -> " );
			}
			message.append( proto.name() );
			AddError( proto.name(), proto, ErrorCollector::OTHER, message );
			return NULL;
		}
	}

	if ( pool_->fallback_database_ != NULL )
	{
		tables_->pending_files_.push_back( proto.name() );
		for ( int i = 0; i < proto.dependency_size(); ++i )
		{
			if ( tables_->FindFile( proto.dependency( i ) ) == NULL &&
				( pool_->underlay_ == NULL || pool_->underlay_->FindFileByName( proto.dependency( i ) ) == NULL ) )
				pool_->TryFindFileInFallbackDatabase( proto.dependency( i ) );
		}
		tables_->pending_files_.pop_back();
	}

	tables_->Checkpoint();
	FileDescriptor *out = tables_->Allocate<FileDescriptor>();
	file_ = out;
	file_tables_ = tables_->AllocateFileTables();
	file_->tables_ = file_tables_;

	if ( !proto.has_name() )
		AddError( "", proto, ErrorCollector::OTHER, "Missing field: FileDescriptorProto.name." );
	out->name_ = tables_->AllocateString( proto.name() );
	if ( proto.has_package() )
		out->package_ = tables_->AllocateString( proto.package() );
	else
		out->package_ = tables_->AllocateString( "" );
	out->pool_ = pool_;

	if ( !tables_->AddFile( out ) )
	{
		AddError( proto.name(), proto, ErrorCollector::OTHER, "A file with this name is already in the pool." );
		tables_->Rollback();
		return NULL;
	}
	if ( !out->package().empty() )
		AddPackage( out->package(), proto, out );

	std::set<string> imports;
	out->dependency_count_ = proto.dependency_size();
	out->dependencies_ = tables_->AllocateArray<const FileDescriptor *>( proto.dependency_size() );
	for ( int i = 0; i < proto.dependency_size(); ++i )
	{
		if ( !imports.insert( proto.dependency( i ) ).second )
			AddError( proto.name(), proto, ErrorCollector::OTHER, "Import \"" + proto.dependency( i ) + "\" was listed twice." );

		const FileDescriptor *dependency = tables_->FindFile( proto.dependency( i ) );
		if ( dependency == NULL && pool_->underlay_ != NULL )
			dependency = pool_->underlay_->FindFileByName( proto.dependency( i ) );
		if ( dependency == NULL )
		{
			if ( pool_->allow_unknown_ )
				dependency = NewPlaceholderFile( proto.dependency( i ) );
			else
			{
				string message;
				if ( pool_->fallback_database_ == NULL )
					message = "Import \"" + proto.dependency( i ) + "\" has not been loaded.";
				else
					message = "Import \"" + proto.dependency( i ) + "\" was not found or had errors.";
				AddError( proto.name(), proto, ErrorCollector::OTHER, message );
			}
		}
		out->dependencies_[i] = dependency;
	}

	out->message_type_count_ = proto.message_type_size();
	AllocateArray( proto.message_type_size(), &out->message_types_ );
	for ( int i = 0; i < proto.message_type_size(); ++i )
		BuildMessage( proto.message_type( i ), NULL, &out->message_types_[i] );

	out->enum_type_count_ = proto.enum_type_size();
	AllocateArray( proto.enum_type_size(), &out->enum_types_ );
	for ( int i = 0; i < proto.enum_type_size(); ++i )
		BuildEnum( proto.enum_type( i ), NULL, &out->enum_types_[i] );

	out->service_count_ = proto.service_size();
	AllocateArray( proto.service_size(), &out->services_ );
	for ( int i = 0; i < proto.service_size(); ++i )
		BuildService( proto.service( i ), NULL, &out->services_[i] );

	out->extension_count_ = proto.extension_size();
	AllocateArray( proto.extension_size(), &out->extensions_ );
	for ( int i = 0; i < proto.extension_size(); ++i )
		BuildExtension( proto.extension( i ), NULL, &out->extensions_[i] );

	if ( !proto.has_options() )
		out->options_ = NULL;
	else
		AllocateOptions( proto.options(), out );

	CrossLinkFile( out, proto );
	if ( !had_errors_ )
	{
		OptionInterpreter interpreter( this );
		for ( vector<OptionsToInterpret>::iterator it = options_to_interpret_.begin();
			it != options_to_interpret_.end(); ++it )
			interpreter.InterpretOptions( &*it );
		options_to_interpret_.clear();
	}
	if ( !had_errors_ )
		ValidateFileOptions( out, proto );
	if ( had_errors_ )
	{
		tables_->Rollback();
		return NULL;
	}
	tables_->Checkpoint();
	return out;
}

void DescriptorBuilder::BuildMessage( const DescriptorProto &proto, const Descriptor *parent, Descriptor *out )
{
	const string &scope = parent == NULL ? file_->package() : parent->full_name();
	string *full_name = tables_->AllocateString( scope );
	if ( !full_name->empty() )
		full_name->append( 1, '.' );
	full_name->append( proto.name() );
	ValidateSymbolName( proto.name(), *full_name, proto );
	out->name_ = tables_->AllocateString( proto.name() );
	out->full_name_ = full_name;
	out->file_ = file_;
	out->containing_type_ = parent;
	out->is_placeholder_ = false;
	out->is_unqualified_placeholder_ = false;

	out->field_count_ = proto.field_size();
	AllocateArray( proto.field_size(), &out->fields_ );
	for ( int i = 0; i < proto.field_size(); ++i )
		BuildField( proto.field( i ), out, &out->fields_[i] );

	out->nested_type_count_ = proto.nested_type_size();
	AllocateArray( proto.nested_type_size(), &out->nested_types_ );
	for ( int i = 0; i < proto.nested_type_size(); ++i )
		BuildMessage( proto.nested_type( i ), out, &out->nested_types_[i] );

	out->enum_type_count_ = proto.enum_type_size();
	AllocateArray( proto.enum_type_size(), &out->enum_types_ );
	for ( int i = 0; i < proto.enum_type_size(); ++i )
		BuildEnum( proto.enum_type( i ), out, &out->enum_types_[i] );

	out->extension_range_count_ = proto.extension_range_size();
	AllocateArray( proto.extension_range_size(), &out->extension_ranges_ );
	for ( int i = 0; i < proto.extension_range_size(); ++i )
		BuildExtensionRange( proto.extension_range( i ), out, &out->extension_ranges_[i] );

	out->extension_count_ = proto.extension_size();
	AllocateArray( proto.extension_size(), &out->extensions_ );
	for ( int i = 0; i < proto.extension_size(); ++i )
		BuildExtension( proto.extension( i ), out, &out->extensions_[i] );

	if ( !proto.has_options() )
		out->options_ = NULL;
	else
		AllocateOptions( proto.options(), out );

	AddSymbol( out->full_name(), parent, out->name(), proto, Symbol( out ) );
	for ( int i = 0; i < out->field_count(); ++i )
	{
		const FieldDescriptor *field = out->field( i );
		for ( int j = 0; j < out->extension_range_count(); ++j )
		{
			const Descriptor::ExtensionRange *range = out->extension_range( j );
			if ( range->start <= field->number() && field->number() < range->end )
				AddError( field->full_name(), proto.extension_range( j ), ErrorCollector::NUMBER,
					Substitute( "Extension range $0 to $1 includes field \"$2\" ($3).",
						range->start, range->end - 1, field->name(), field->number() ) );
		}
	}
	for ( int i = 0; i < out->extension_range_count(); ++i )
	{
		const Descriptor::ExtensionRange *a = out->extension_range( i );
		for ( int j = i + 1; j < out->extension_range_count(); ++j )
		{
			const Descriptor::ExtensionRange *b = out->extension_range( j );
			if ( a->end > b->start && b->end > a->start )
				AddError( out->full_name(), proto.extension_range( j ), ErrorCollector::NUMBER,
					Substitute( "Extension range $0 to $1 overlaps with already-defined range $2 to $3.",
						b->start, b->end - 1, a->start, a->end - 1 ) );
		}
	}
}

void DescriptorBuilder::BuildFieldOrExtension( const FieldDescriptorProto &proto, const Descriptor *parent,
	FieldDescriptor *out, bool extension )
{
	const string &scope = parent == NULL ? file_->package() : parent->full_name();
	string *full_name = tables_->AllocateString( scope );
	if ( !full_name->empty() )
		full_name->append( 1, '.' );
	full_name->append( proto.name() );
	ValidateSymbolName( proto.name(), *full_name, proto );
	out->name_ = tables_->AllocateString( proto.name() );
	out->full_name_ = full_name;
	out->file_ = file_;
	out->number_ = proto.number();
	out->is_extension_ = extension;
	string lower = proto.name();
	LowerString( &lower );
	if ( lower == proto.name() )
		out->lowercase_name_ = out->name_;
	else
		out->lowercase_name_ = tables_->AllocateString( lower );
	out->camelcase_name_ = tables_->AllocateString( ToCamelCase( proto.name() ) );

	out->type_ = static_cast<FieldDescriptor::Type>( internal::implicit_cast<int>( proto.type() ) );
	out->label_ = static_cast<FieldDescriptor::Label>( internal::implicit_cast<int>( proto.label() ) );
	out->containing_type_ = NULL;
	out->extension_scope_ = NULL;
	out->experimental_map_key_ = NULL;
	out->message_type_ = NULL;
	out->enum_type_ = NULL;
	out->has_default_value_ = proto.has_default_value();

	if ( proto.has_default_value() && out->is_repeated() )
		AddError( out->full_name(), proto, ErrorCollector::DEFAULT_VALUE, "Repeated fields can't have default values." );

	if ( proto.has_type() )
	{
		if ( proto.has_default_value() )
		{
			char *end = NULL;
			switch ( out->cpp_type() )
			{
			case FieldDescriptor::CPPTYPE_INT32:
				out->default_value_int32_ = strtol( proto.default_value().c_str(), &end, 0 );
				break;
			case FieldDescriptor::CPPTYPE_INT64:
				out->default_value_int64_ = strto64( proto.default_value().c_str(), &end, 0 );
				break;
			case FieldDescriptor::CPPTYPE_UINT32:
				out->default_value_uint32_ = strtoul( proto.default_value().c_str(), &end, 0 );
				break;
			case FieldDescriptor::CPPTYPE_UINT64:
				out->default_value_uint64_ = strtou64( proto.default_value().c_str(), &end, 0 );
				break;
			case FieldDescriptor::CPPTYPE_FLOAT:
				if ( proto.default_value() == "inf" )
					out->default_value_float_ = std::numeric_limits<float>::infinity();
				else if ( proto.default_value() == "-inf" )
					out->default_value_float_ = -std::numeric_limits<float>::infinity();
				else if ( proto.default_value() == "nan" )
					out->default_value_float_ = std::numeric_limits<float>::quiet_NaN();
				else
					out->default_value_float_ = NoLocaleStrtod( proto.default_value().c_str(), &end );
				break;
			case FieldDescriptor::CPPTYPE_DOUBLE:
				if ( proto.default_value() == "inf" )
					out->default_value_double_ = std::numeric_limits<double>::infinity();
				else if ( proto.default_value() == "-inf" )
					out->default_value_double_ = -std::numeric_limits<double>::infinity();
				else if ( proto.default_value() == "nan" )
					out->default_value_double_ = std::numeric_limits<double>::quiet_NaN();
				else
					out->default_value_double_ = NoLocaleStrtod( proto.default_value().c_str(), &end );
				break;
			case FieldDescriptor::CPPTYPE_BOOL:
				if ( proto.default_value() == "true" )
					out->default_value_bool_ = true;
				else if ( proto.default_value() == "false" )
					out->default_value_bool_ = false;
				else
					AddError( out->full_name(), proto, ErrorCollector::DEFAULT_VALUE, "Boolean default must be true or false." );
				break;
			case FieldDescriptor::CPPTYPE_ENUM:
				out->default_value_enum_ = NULL;
				break;
			case FieldDescriptor::CPPTYPE_STRING:
				if ( out->type() == FieldDescriptor::TYPE_BYTES )
					out->default_value_string_ = tables_->AllocateString( UnescapeCEscapeString( proto.default_value() ) );
				else
					out->default_value_string_ = tables_->AllocateString( proto.default_value() );
				break;
			case FieldDescriptor::CPPTYPE_MESSAGE:
				AddError( out->full_name(), proto, ErrorCollector::DEFAULT_VALUE, "Messages can't have default values." );
				out->has_default_value_ = false;
				break;
			}
			if ( end != NULL )
			{
				if ( proto.default_value().empty() || *end != '\0' )
					AddError( out->full_name(), proto, ErrorCollector::DEFAULT_VALUE, "Couldn't parse default value." );
			}
		}
		else
		{
			switch ( out->cpp_type() )
			{
			case FieldDescriptor::CPPTYPE_INT32:
				out->default_value_int32_ = 0;
				break;
			case FieldDescriptor::CPPTYPE_INT64:
				out->default_value_int64_ = 0;
				break;
			case FieldDescriptor::CPPTYPE_UINT32:
				out->default_value_uint32_ = 0;
				break;
			case FieldDescriptor::CPPTYPE_UINT64:
				out->default_value_uint64_ = 0;
				break;
			case FieldDescriptor::CPPTYPE_FLOAT:
				out->default_value_float_ = 0;
				break;
			case FieldDescriptor::CPPTYPE_DOUBLE:
				out->default_value_double_ = 0;
				break;
			case FieldDescriptor::CPPTYPE_BOOL:
				out->default_value_bool_ = false;
				break;
			case FieldDescriptor::CPPTYPE_ENUM:
				out->default_value_enum_ = NULL;
				break;
			case FieldDescriptor::CPPTYPE_STRING:
				out->default_value_string_ = &kEmptyString;
				break;
			case FieldDescriptor::CPPTYPE_MESSAGE:
				break;
			}
		}
	}

	if ( out->number() <= 0 )
		AddError( out->full_name(), proto, ErrorCollector::NUMBER, "Field numbers must be positive integers." );
	else if ( out->number() > FieldDescriptor::kMaxNumber )
		AddError( out->full_name(), proto, ErrorCollector::NUMBER,
			Substitute( "Field numbers cannot be greater than $0.", FieldDescriptor::kMaxNumber ) );
	else if ( out->number() >= FieldDescriptor::kFirstReservedNumber && out->number() <= FieldDescriptor::kLastReservedNumber )
		AddError( out->full_name(), proto, ErrorCollector::NUMBER,
			Substitute( "Field numbers $0 through $1 are reserved for the protocol buffer library implementation.",
				FieldDescriptor::kFirstReservedNumber, FieldDescriptor::kLastReservedNumber ) );

	if ( extension )
	{
		if ( !proto.has_extendee() )
			AddError( out->full_name(), proto, ErrorCollector::EXTENDEE, "FieldDescriptorProto.extendee not set for extension field." );
		out->extension_scope_ = parent;
	}
	else
	{
		if ( proto.has_extendee() )
			AddError( out->full_name(), proto, ErrorCollector::EXTENDEE, "FieldDescriptorProto.extendee set for non-extension field." );
		out->containing_type_ = parent;
	}

	if ( !proto.has_options() )
		out->options_ = NULL;
	else
		AllocateOptions( proto.options(), out );

	AddSymbol( out->full_name(), parent, out->name(), proto, Symbol( out ) );
}

void DescriptorBuilder::BuildExtensionRange( const DescriptorProto::ExtensionRange &proto, const Descriptor *parent,
	Descriptor::ExtensionRange *out )
{
	out->start = proto.start();
	out->end = proto.end();
	if ( out->start <= 0 )
		AddError( parent->full_name(), proto, ErrorCollector::NUMBER, "Extension numbers must be positive integers." );
	if ( out->end > FieldDescriptor::kMaxNumber + 1 )
		AddError( parent->full_name(), proto, ErrorCollector::NUMBER,
			Substitute( "Extension numbers cannot be greater than $0.", FieldDescriptor::kMaxNumber ) );
	if ( out->start >= out->end )
		AddError( parent->full_name(), proto, ErrorCollector::NUMBER, "Extension range end number must be greater than start number." );
}

void DescriptorBuilder::BuildEnum( const EnumDescriptorProto &proto, const Descriptor *parent, EnumDescriptor *out )
{
	const string &scope = parent == NULL ? file_->package() : parent->full_name();
	string *full_name = tables_->AllocateString( scope );
	if ( !full_name->empty() )
		full_name->append( 1, '.' );
	full_name->append( proto.name() );
	ValidateSymbolName( proto.name(), *full_name, proto );
	out->name_ = tables_->AllocateString( proto.name() );
	out->full_name_ = full_name;
	out->file_ = file_;
	out->containing_type_ = parent;
	out->is_placeholder_ = false;
	out->is_unqualified_placeholder_ = false;

	if ( proto.value_size() == 0 )
		AddError( out->full_name(), proto, ErrorCollector::NAME, "Enums must contain at least one value." );

	out->value_count_ = proto.value_size();
	AllocateArray( proto.value_size(), &out->values_ );
	for ( int i = 0; i < proto.value_size(); ++i )
		BuildEnumValue( proto.value( i ), out, &out->values_[i] );

	if ( !proto.has_options() )
		out->options_ = NULL;
	else
		AllocateOptions( proto.options(), out );

	AddSymbol( out->full_name(), parent, out->name(), proto, Symbol( out ) );
}

void DescriptorBuilder::BuildEnumValue( const EnumValueDescriptorProto &proto, const EnumDescriptor *parent,
	EnumValueDescriptor *out )
{
	out->name_ = tables_->AllocateString( proto.name() );
	out->number_ = proto.number();
	out->type_ = parent;
	string *full_name = tables_->AllocateString( *parent->full_name_ );
	full_name->resize( full_name->size() - parent->name_->size() );
	full_name->append( *out->name_ );
	out->full_name_ = full_name;
	ValidateSymbolName( proto.name(), *full_name, proto );

	if ( !proto.has_options() )
		out->options_ = NULL;
	else
		AllocateOptions( proto.options(), out );

	bool added = AddSymbol( out->full_name(), parent->containing_type(), out->name(), proto, Symbol( out ) );
	bool alias = file_tables_->AddAliasUnderParent( parent, out->name(), Symbol( out ) );
	if ( alias && !added )
	{
		string scope;
		if ( parent->containing_type() == NULL )
			scope = file_->package();
		else
			scope = parent->containing_type()->full_name();
		if ( scope.empty() )
			scope = "the global scope";
		else
			scope = "\"" + scope + "\"";
		AddError( out->full_name(), proto, ErrorCollector::NAME,
			"Note that enum values use C++ scoping rules, meaning that enum values are siblings of their type, "
			"not children of it.  Therefore, \"" + out->name() + "\" must be unique within " + scope +
			", not just within \"" + parent->name() + "\"." );
	}
	file_tables_->AddEnumValueByNumber( out );
}

void DescriptorBuilder::BuildService( const ServiceDescriptorProto &proto, const void *, ServiceDescriptor *out )
{
	string *full_name = tables_->AllocateString( file_->package() );
	if ( !full_name->empty() )
		full_name->append( 1, '.' );
	full_name->append( proto.name() );
	ValidateSymbolName( proto.name(), *full_name, proto );
	out->name_ = tables_->AllocateString( proto.name() );
	out->full_name_ = full_name;
	out->file_ = file_;

	out->method_count_ = proto.method_size();
	AllocateArray( proto.method_size(), &out->methods_ );
	for ( int i = 0; i < proto.method_size(); ++i )
		BuildMethod( proto.method( i ), out, &out->methods_[i] );

	if ( !proto.has_options() )
		out->options_ = NULL;
	else
		AllocateOptions( proto.options(), out );

	AddSymbol( out->full_name(), NULL, out->name(), proto, Symbol( out ) );
}

void DescriptorBuilder::BuildMethod( const MethodDescriptorProto &proto, const ServiceDescriptor *parent, MethodDescriptor *out )
{
	out->name_ = tables_->AllocateString( proto.name() );
	out->service_ = parent;
	string *full_name = tables_->AllocateString( parent->full_name() );
	full_name->append( 1, '.' );
	full_name->append( *out->name_ );
	out->full_name_ = full_name;
	ValidateSymbolName( proto.name(), *full_name, proto );
	out->input_type_ = NULL;
	out->output_type_ = NULL;

	if ( !proto.has_options() )
		out->options_ = NULL;
	else
		AllocateOptions( proto.options(), out );

	AddSymbol( out->full_name(), parent, out->name(), proto, Symbol( out ) );
}

void DescriptorBuilder::CrossLinkFile( FileDescriptor *out, const FileDescriptorProto &proto )
{
	if ( out->options_ == NULL )
		out->options_ = &FileOptions::default_instance();
	for ( int i = 0; i < out->message_type_count(); ++i )
		CrossLinkMessage( &out->message_types_[i], proto.message_type( i ) );
	for ( int i = 0; i < out->extension_count(); ++i )
		CrossLinkField( &out->extensions_[i], proto.extension( i ) );
	for ( int i = 0; i < out->enum_type_count(); ++i )
		CrossLinkEnum( &out->enum_types_[i], proto.enum_type( i ) );
	for ( int i = 0; i < out->service_count(); ++i )
		CrossLinkService( &out->services_[i], proto.service( i ) );
}

void DescriptorBuilder::CrossLinkMessage( Descriptor *out, const DescriptorProto &proto )
{
	if ( out->options_ == NULL )
		out->options_ = &MessageOptions::default_instance();
	for ( int i = 0; i < out->nested_type_count(); ++i )
		CrossLinkMessage( &out->nested_types_[i], proto.nested_type( i ) );
	for ( int i = 0; i < out->enum_type_count(); ++i )
		CrossLinkEnum( &out->enum_types_[i], proto.enum_type( i ) );
	for ( int i = 0; i < out->field_count(); ++i )
		CrossLinkField( &out->fields_[i], proto.field( i ) );
	for ( int i = 0; i < out->extension_count(); ++i )
		CrossLinkField( &out->extensions_[i], proto.extension( i ) );
}

void DescriptorBuilder::CrossLinkField( FieldDescriptor *out, const FieldDescriptorProto &proto )
{
	if ( out->options_ == NULL )
		out->options_ = &FieldOptions::default_instance();

	if ( proto.has_extendee() )
	{
		Symbol symbol = LookupSymbol( proto.extendee(), out->full_name(), PLACEHOLDER_EXTENDABLE_MESSAGE, ALL_SYMBOLS );
		if ( symbol.IsNull() )
		{
			AddNotDefinedError( out->full_name(), proto, ErrorCollector::EXTENDEE, proto.extendee() );
			return;
		}
		if ( symbol.type != Symbol::MESSAGE )
		{
			AddError( out->full_name(), proto, ErrorCollector::EXTENDEE, "\"" + proto.extendee() + "\" is not a message type." );
			return;
		}
		out->containing_type_ = symbol.message;
		if ( !out->containing_type()->IsExtensionNumber( out->number() ) )
			AddError( out->full_name(), proto, ErrorCollector::NUMBER,
				Substitute( "\"$0\" does not declare $1 as an extension number.", out->containing_type()->full_name(), out->number() ) );
	}

	if ( proto.has_type_name() )
	{
		bool expect_enum = proto.type() == FieldDescriptorProto::TYPE_ENUM || proto.has_default_value();
		Symbol symbol = LookupSymbol( proto.type_name(), out->full_name(),
			expect_enum ? PLACEHOLDER_ENUM : PLACEHOLDER_MESSAGE, TYPES_ONLY );
		if ( symbol.IsNull() )
		{
			AddNotDefinedError( out->full_name(), proto, ErrorCollector::TYPE, proto.type_name() );
			return;
		}
		if ( !proto.has_type() )
		{
			if ( symbol.type == Symbol::MESSAGE )
				out->type_ = FieldDescriptor::TYPE_MESSAGE;
			else if ( symbol.type == Symbol::ENUM )
				out->type_ = FieldDescriptor::TYPE_ENUM;
			else
			{
				AddError( out->full_name(), proto, ErrorCollector::TYPE, "\"" + proto.type_name() + "\" is not a type." );
				return;
			}
		}
		if ( out->cpp_type() == FieldDescriptor::CPPTYPE_MESSAGE )
		{
			if ( symbol.type != Symbol::MESSAGE )
			{
				AddError( out->full_name(), proto, ErrorCollector::TYPE, "\"" + proto.type_name() + "\" is not a message type." );
				return;
			}
			out->message_type_ = symbol.message;
			if ( out->has_default_value() )
				AddError( out->full_name(), proto, ErrorCollector::DEFAULT_VALUE, "Messages can't have default values." );
		}
		else if ( out->cpp_type() == FieldDescriptor::CPPTYPE_ENUM )
		{
			if ( symbol.type != Symbol::ENUM )
			{
				AddError( out->full_name(), proto, ErrorCollector::TYPE, "\"" + proto.type_name() + "\" is not an enum type." );
				return;
			}
			out->enum_type_ = symbol.enum_type;
			if ( out->enum_type()->is_placeholder_ )
				out->has_default_value_ = false;
			if ( out->has_default_value() )
			{
				Symbol value = LookupSymbolNoPlaceholder( proto.default_value(), out->enum_type()->full_name(), ALL_SYMBOLS );
				if ( value.type == Symbol::ENUM_VALUE && value.enum_value->type() == out->enum_type() )
					out->default_value_enum_ = value.enum_value;
				else
					AddError( out->full_name(), proto, ErrorCollector::DEFAULT_VALUE, "Enum type \"" +
						out->enum_type()->full_name() + "\" has no value named \"" + proto.default_value() + "\"." );
			}
			else if ( out->enum_type()->value_count() > 0 )
				out->default_value_enum_ = out->enum_type()->value( 0 );
		}
		else
			AddError( out->full_name(), proto, ErrorCollector::TYPE, "Field with primitive type has type_name." );
	}
	else if ( out->cpp_type() == FieldDescriptor::CPPTYPE_MESSAGE || out->cpp_type() == FieldDescriptor::CPPTYPE_ENUM )
		AddError( out->full_name(), proto, ErrorCollector::TYPE, "Field with message or enum type missing type_name." );

	if ( !file_tables_->AddFieldByNumber( out ) )
	{
		const FieldDescriptor *other = file_tables_->FindFieldByNumber( out->containing_type(), out->number() );
		if ( out->is_extension() )
			AddError( out->full_name(), proto, ErrorCollector::NUMBER,
				Substitute( "Extension number $0 has already been used in \"$1\" by extension \"$2\".",
					out->number(), out->containing_type()->full_name(), other->full_name() ) );
		else
			AddError( out->full_name(), proto, ErrorCollector::NUMBER,
				Substitute( "Field number $0 has already been used in \"$1\" by field \"$2\".",
					out->number(), out->containing_type()->full_name(), other->name() ) );
	}
	if ( out->is_extension() )
		tables_->AddExtension( out );
	file_tables_->AddFieldByStylizedNames( out );
}

void DescriptorBuilder::CrossLinkEnum( EnumDescriptor *out, const EnumDescriptorProto &proto )
{
	if ( out->options_ == NULL )
		out->options_ = &EnumOptions::default_instance();
	for ( int i = 0; i < out->value_count(); ++i )
		CrossLinkEnumValue( &out->values_[i], proto.value( i ) );
}

void DescriptorBuilder::CrossLinkEnumValue( EnumValueDescriptor *out, const EnumValueDescriptorProto &proto )
{
	if ( out->options_ == NULL )
		out->options_ = &EnumValueOptions::default_instance();
}

void DescriptorBuilder::CrossLinkService( ServiceDescriptor *out, const ServiceDescriptorProto &proto )
{
	if ( out->options_ == NULL )
		out->options_ = &ServiceOptions::default_instance();
	for ( int i = 0; i < out->method_count(); ++i )
		CrossLinkMethod( &out->methods_[i], proto.method( i ) );
}

void DescriptorBuilder::CrossLinkMethod( MethodDescriptor *out, const MethodDescriptorProto &proto )
{
	if ( out->options_ == NULL )
		out->options_ = &MethodOptions::default_instance();

	Symbol input = LookupSymbol( proto.input_type(), out->full_name(), PLACEHOLDER_MESSAGE, ALL_SYMBOLS );
	if ( input.IsNull() )
		AddNotDefinedError( out->full_name(), proto, ErrorCollector::INPUT_TYPE, proto.input_type() );
	else if ( input.type != Symbol::MESSAGE )
		AddError( out->full_name(), proto, ErrorCollector::INPUT_TYPE, "\"" + proto.input_type() + "\" is not a message type." );
	else
		out->input_type_ = input.message;

	Symbol output = LookupSymbol( proto.output_type(), out->full_name(), PLACEHOLDER_MESSAGE, ALL_SYMBOLS );
	if ( output.IsNull() )
		AddNotDefinedError( out->full_name(), proto, ErrorCollector::OUTPUT_TYPE, proto.output_type() );
	else if ( output.type != Symbol::MESSAGE )
		AddError( out->full_name(), proto, ErrorCollector::OUTPUT_TYPE, "\"" + proto.output_type() + "\" is not a message type." );
	else
		out->output_type_ = output.message;
}

static bool IsLite( const FileDescriptor *file )
{
	return file != NULL && &file->options() != NULL && &file->options() != &FileOptions::default_instance() &&
		file->options().optimize_for() == FileOptions::LITE_RUNTIME;
}

void DescriptorBuilder::ValidateFileOptions( FileDescriptor *out, const FileDescriptorProto &proto )
{
	for ( int i = 0; i < out->message_type_count(); ++i )
		ValidateMessageOptions( &out->message_types_[i], proto.message_type( i ) );
	for ( int i = 0; i < out->enum_type_count(); ++i )
		ValidateEnumOptions( &out->enum_types_[i], proto.enum_type( i ) );
	for ( int i = 0; i < out->service_count(); ++i )
		ValidateServiceOptions( &out->services_[i], proto.service( i ) );
	for ( int i = 0; i < out->extension_count(); ++i )
		ValidateFieldOptions( &out->extensions_[i], proto.extension( i ) );

	if ( !IsLite( out ) )
	{
		for ( int i = 0; i < out->dependency_count(); ++i )
		{
			if ( IsLite( out->dependency( i ) ) )
			{
				AddError( out->name(), proto, ErrorCollector::OTHER,
					"Files that do not use optimize_for = LITE_RUNTIME cannot import files which do use this option.  "
					"This file is not lite, but it imports \"" + out->dependency( i )->name() + "\" which is." );
				return;
			}
		}
	}
}

void DescriptorBuilder::ValidateMessageOptions( Descriptor *out, const DescriptorProto &proto )
{
	for ( int i = 0; i < out->field_count(); ++i )
		ValidateFieldOptions( &out->fields_[i], proto.field( i ) );
	for ( int i = 0; i < out->nested_type_count(); ++i )
		ValidateMessageOptions( &out->nested_types_[i], proto.nested_type( i ) );
	for ( int i = 0; i < out->enum_type_count(); ++i )
		ValidateEnumOptions( &out->enum_types_[i], proto.enum_type( i ) );
	for ( int i = 0; i < out->extension_count(); ++i )
		ValidateFieldOptions( &out->extensions_[i], proto.extension( i ) );
}

void DescriptorBuilder::ValidateFieldOptions( FieldDescriptor *out, const FieldDescriptorProto &proto )
{
	if ( out->options().has_experimental_map_key() )
		ValidateMapKey( out, proto );
	if ( out->options().packed() && !out->is_packable() )
		AddError( out->full_name(), proto, ErrorCollector::TYPE,
			"[packed = true] can only be specified for repeated primitive fields." );

	if ( out->containing_type_ != NULL && &out->containing_type()->options() != &MessageOptions::default_instance() &&
		out->containing_type()->options().message_set_wire_format() )
	{
		if ( out->is_extension() )
		{
			if ( !out->is_optional() || out->type() != FieldDescriptor::TYPE_MESSAGE )
				AddError( out->full_name(), proto, ErrorCollector::TYPE, "Extensions of MessageSets must be optional messages." );
		}
		else
			AddError( out->full_name(), proto, ErrorCollector::NAME, "MessageSets cannot have fields, only extensions." );
	}
	if ( IsLite( out->file() ) && out->containing_type_ != NULL && !IsLite( out->containing_type()->file() ) )
		AddError( out->full_name(), proto, ErrorCollector::EXTENDEE,
			"Extensions to non-lite types can only be declared in non-lite files.  "
			"Note that you cannot extend a non-lite type to contain a lite type, but the reverse is allowed." );
}

void DescriptorBuilder::ValidateEnumOptions( EnumDescriptor *out, const EnumDescriptorProto &proto )
{
	for ( int i = 0; i < out->value_count(); ++i )
		ValidateEnumValueOptions( &out->values_[i], proto.value( i ) );
}

void DescriptorBuilder::ValidateEnumValueOptions( EnumValueDescriptor *out, const EnumValueDescriptorProto &proto )
{
}

void DescriptorBuilder::ValidateServiceOptions( ServiceDescriptor *out, const ServiceDescriptorProto &proto )
{
	if ( IsLite( out->file() ) )
		AddError( out->full_name(), proto, ErrorCollector::NAME, "Files with optimize_for = LITE_RUNTIME cannot define services." );
	for ( int i = 0; i < out->method_count(); ++i )
		ValidateMethodOptions( &out->methods_[i], proto.method( i ) );
}

void DescriptorBuilder::ValidateMethodOptions( MethodDescriptor *out, const MethodDescriptorProto &proto )
{
}

void DescriptorBuilder::ValidateMapKey( FieldDescriptor *out, const FieldDescriptorProto &proto )
{
	if ( !out->is_repeated() )
	{
		AddError( out->full_name(), proto, ErrorCollector::TYPE, "map type is only allowed for repeated fields." );
		return;
	}
	if ( out->cpp_type() != FieldDescriptor::CPPTYPE_MESSAGE )
	{
		AddError( out->full_name(), proto, ErrorCollector::TYPE, "map type is only allowed for fields with a message type." );
		return;
	}
	const Descriptor *type = out->message_type();
	if ( type == NULL )
	{
		AddError( out->full_name(), proto, ErrorCollector::TYPE, "Could not find field type." );
		return;
	}
	const string &name = out->options().experimental_map_key();
	Symbol symbol = LookupSymbol( name, type->full_name() + "." + name, PLACEHOLDER_MESSAGE, ALL_SYMBOLS );
	if ( symbol.IsNull() || symbol.field->is_extension() )
	{
		AddError( out->full_name(), proto, ErrorCollector::TYPE,
			"Could not find field named \"" + name + "\" in type \"" + type->full_name() + "\"." );
		return;
	}
	const FieldDescriptor *key = symbol.field;
	if ( key->is_repeated() )
	{
		AddError( out->full_name(), proto, ErrorCollector::TYPE, "map_key must not name a repeated field." );
		return;
	}
	if ( key->cpp_type() == FieldDescriptor::CPPTYPE_MESSAGE )
	{
		AddError( out->full_name(), proto, ErrorCollector::TYPE, "map key must name a scalar or string field." );
		return;
	}
	out->experimental_map_key_ = key;
}

DescriptorBuilder::OptionInterpreter::OptionInterpreter( DescriptorBuilder *builder ) : builder_( builder )
{
#line 3796 "google/protobuf/descriptor.cc"
	GOOGLE_DCHECK( builder_ );
}

DescriptorBuilder::OptionInterpreter::~OptionInterpreter() {}

bool DescriptorBuilder::OptionInterpreter::InterpretOptions( OptionsToInterpret *item )
{
	Message *options = item->options;
	const Message *original = item->original;
	bool failed = false;
	options_ = item;

	const FieldDescriptor *uninterpreted_options_field = options->GetDescriptor()->FindFieldByName( "uninterpreted_option" );
#line 3816 "google/protobuf/descriptor.cc"
	GOOGLE_CHECK( uninterpreted_options_field != NULL ) << "No field named \"uninterpreted_option\" in the Options proto.";
	options->GetReflection()->ClearField( options, uninterpreted_options_field );

	const FieldDescriptor *original_uninterpreted_options_field = original->GetDescriptor()->FindFieldByName( "uninterpreted_option" );
#line 3824 "google/protobuf/descriptor.cc"
	GOOGLE_CHECK( original_uninterpreted_options_field != NULL ) << "No field named \"uninterpreted_option\" in the Options proto.";
	int count = original->GetReflection()->FieldSize( *original, original_uninterpreted_options_field );
	for ( int i = 0; i < count; ++i )
	{
		option_ = internal::down_cast<const UninterpretedOption *>(
			&original->GetReflection()->GetRepeatedMessage( *original, original_uninterpreted_options_field, i ) );
		if ( !InterpretSingleOption( options ) )
		{
			failed = true;
			break;
		}
	}

	option_ = NULL;
	options_ = NULL;
	if ( !failed )
	{
		string buf;
		options->AppendToString( &buf );
#line 3854 "google/protobuf/descriptor.cc"
		GOOGLE_CHECK( options->ParseFromString(buf) ) << "Protocol message serialized itself in invalid fashion.";
	}
	return !failed;
}

bool DescriptorBuilder::OptionInterpreter::InterpretSingleOption( Message *options )
{
	if ( option_->name_size() == 0 )
		return AddNameError( "Option must have a name." );
	if ( option_->name( 0 ).name_part() == "uninterpreted_option" )
		return AddNameError( "Option must not use reserved name \"uninterpreted_option\"." );

	const Descriptor *options_descriptor = NULL;
	Symbol symbol = builder_->FindSymbolNotEnforcingDeps( options->GetDescriptor()->full_name() );
	if ( !symbol.IsNull() && symbol.type == Symbol::MESSAGE )
		options_descriptor = symbol.message;
	else
		options_descriptor = options->GetDescriptor();
#line 3893 "google/protobuf/descriptor.cc"
	GOOGLE_CHECK( options_descriptor );

	const Descriptor *current = options_descriptor;
	const FieldDescriptor *field = NULL;
	vector<const FieldDescriptor *> path;
	string name = "";
	for ( int i = 0; i < option_->name_size(); ++i )
	{
		const string &part = option_->name( i ).name_part();
		if ( name.size() > 0 )
			name += ".";
		if ( option_->name( i ).is_extension() )
		{
			name += "(" + part + ")";
			Symbol extension = builder_->LookupSymbol( part, options_->scope, PLACEHOLDER_MESSAGE, ALL_SYMBOLS );
			if ( !extension.IsNull() && extension.type == Symbol::FIELD )
				field = extension.field;
		}
		else
		{
			name += part;
			field = current->FindFieldByName( part );
		}
		if ( field == NULL )
		{
			if ( get_allow_unknown( builder_->pool_ ) )
			{
				AddWithoutInterpreting( *option_, options );
				return true;
			}
			return AddNameError( "Option \"" + name + "\" unknown." );
		}
		if ( field->containing_type() != current )
		{
			if ( get_is_placeholder( field->containing_type() ) )
			{
				AddWithoutInterpreting( *option_, options );
				return true;
			}
			return AddNameError( "Option field \"" + name + "\" is not a field or extension of message \"" +
				current->name() + "\"." );
		}
		if ( field->is_repeated() )
			return AddNameError( "Option field \"" + name + "\" is repeated. Repeated options are not supported." );
		if ( i < option_->name_size() - 1 )
		{
			if ( field->cpp_type() != FieldDescriptor::CPPTYPE_MESSAGE )
				return AddNameError( "Option \"" + name + "\" is an atomic type, not a message." );
			path.push_back( field );
			current = field->message_type();
		}
		else if ( field->cpp_type() == FieldDescriptor::CPPTYPE_MESSAGE )
			return AddNameError( "Option field \"" + name + "\" cannot be of message type." );
	}

	if ( !ExamineIfOptionIsSet( path.begin(), path.end(), field, name, options->GetReflection()->GetUnknownFields( *options ) ) )
		return false;
	internal::scoped_ptr<UnknownFieldSet> value( new UnknownFieldSet );
	if ( !SetOptionValue( field, value.get() ) )
		return false;

	for ( vector<const FieldDescriptor *>::reverse_iterator it = path.rbegin(); it != path.rend(); ++it )
	{
		internal::scoped_ptr<UnknownFieldSet> parent( new UnknownFieldSet );
		switch ( ( *it )->type() )
		{
		case FieldDescriptor::TYPE_MESSAGE:
		{
			io::StringOutputStream stream( parent->AddLengthDelimited( ( *it )->number() ) );
			io::CodedOutputStream out( &stream );
			WireFormat::SerializeUnknownFields( *value, &out );
#line 4014 "google/protobuf/descriptor.cc"
			GOOGLE_CHECK( !out.HadError() ) << "Unexpected failure while serializing option submessage " << name << "\".";
			break;
		}
		case FieldDescriptor::TYPE_GROUP:
			parent->AddGroup( ( *it )->number() )->MergeFrom( *value );
			break;
		default:
#line 4027 "google/protobuf/descriptor.cc"
			GOOGLE_LOG( DFATAL ) << "Invalid wire type for CPPTYPE_MESSAGE: " << ( *it )->type();
			return false;
		}
		value.reset( parent.release() );
	}
	options->GetReflection()->MutableUnknownFields( options )->MergeFrom( *value );
	return true;
}

void DescriptorBuilder::OptionInterpreter::AddWithoutInterpreting( const UninterpretedOption &option, Message *options )
{
	const FieldDescriptor *field = options->GetDescriptor()->FindFieldByName( "uninterpreted_option" );
#line 4046 "google/protobuf/descriptor.cc"
	GOOGLE_CHECK( field != NULL );
	options->GetReflection()->AddMessage( options, field )->CopyFrom( option );
}

bool DescriptorBuilder::OptionInterpreter::ExamineIfOptionIsSet( FieldIterator it, FieldIterator end,
	const FieldDescriptor *field, const string &name, const UnknownFieldSet &unknown )
{
	if ( it == end )
	{
		for ( int i = 0; i < unknown.field_count(); ++i )
		{
			if ( unknown.field( i ).number() == field->number() )
				return AddNameError( "Option \"" + name + "\" was already set." );
		}
		return true;
	}

	for ( int i = 0; i < unknown.field_count(); ++i )
	{
		if ( unknown.field( i ).number() == ( *it )->number() )
		{
			const UnknownField &value = unknown.field( i );
			FieldDescriptor::Type type = ( *it )->type();
			switch ( type )
			{
			case FieldDescriptor::TYPE_MESSAGE:
				if ( value.type() == UnknownField::TYPE_LENGTH_DELIMITED )
				{
					UnknownFieldSet child;
					if ( child.ParseFromString( value.length_delimited() ) &&
						!ExamineIfOptionIsSet( it + 1, end, field, name, child ) )
						return false;
				}
				break;
			case FieldDescriptor::TYPE_GROUP:
				if ( value.type() == UnknownField::TYPE_GROUP )
				{
					if ( !ExamineIfOptionIsSet( it + 1, end, field, name, value.group() ) )
						return false;
				}
				break;
			default:
#line 4105 "google/protobuf/descriptor.cc"
				GOOGLE_LOG( DFATAL ) << "Invalid wire type for CPPTYPE_MESSAGE: " << type;
				return false;
			}
		}
	}
	return true;
}

bool DescriptorBuilder::OptionInterpreter::SetOptionValue( const FieldDescriptor *field, UnknownFieldSet *unknown )
{
	switch ( field->cpp_type() )
	{
	case FieldDescriptor::CPPTYPE_INT32:
		if ( option_->has_positive_int_value() )
		{
			if ( option_->positive_int_value() > kint32max )
				return AddValueError( "Value out of range for int32 option \"" + field->full_name() + "\"." );
			SetInt32( field->number(), option_->positive_int_value(), field->type(), unknown );
		}
		else if ( option_->has_negative_int_value() )
		{
			if ( option_->negative_int_value() < kint32min )
				return AddValueError( "Value out of range for int32 option \"" + field->full_name() + "\"." );
			SetInt32( field->number(), option_->negative_int_value(), field->type(), unknown );
		}
		else
			return AddValueError( "Value must be integer for int32 option \"" + field->full_name() + "\"." );
		break;
	case FieldDescriptor::CPPTYPE_INT64:
		if ( option_->has_positive_int_value() )
		{
			if ( option_->positive_int_value() > kint64max )
				return AddValueError( "Value out of range for int64 option \"" + field->full_name() + "\"." );
			SetInt64( field->number(), option_->positive_int_value(), field->type(), unknown );
		}
		else if ( option_->has_negative_int_value() )
		{
			SetInt64( field->number(), option_->negative_int_value(), field->type(), unknown );
		}
		else
			return AddValueError( "Value must be integer for int64 option \"" + field->full_name() + "\"." );
		break;
	case FieldDescriptor::CPPTYPE_UINT32:
		if ( option_->has_positive_int_value() )
		{
			if ( option_->positive_int_value() > kuint32max )
				return AddValueError( "Value out of range for uint32 option \"" + field->name() + "\"." );
			SetUInt32( field->number(), option_->positive_int_value(), field->type(), unknown );
		}
		else
			return AddValueError( "Value must be non-negative integer for uint32 option \"" + field->full_name() + "\"." );
		break;
	case FieldDescriptor::CPPTYPE_UINT64:
		if ( option_->has_positive_int_value() )
		{
			SetUInt64( field->number(), option_->positive_int_value(), field->type(), unknown );
		}
		else
			return AddValueError( "Value must be non-negative integer for uint64 option \"" + field->full_name() + "\"." );
		break;
	case FieldDescriptor::CPPTYPE_FLOAT:
	{
		float value;
		if ( option_->has_double_value() )
			value = option_->double_value();
		else if ( option_->has_positive_int_value() )
			value = option_->positive_int_value();
		else if ( option_->has_negative_int_value() )
			value = option_->negative_int_value();
		else
			return AddValueError( "Value must be number for float option \"" + field->full_name() + "\"." );
		unknown->AddFixed32( field->number(), WireFormatLite::EncodeFloat( value ) );
		break;
	}
	case FieldDescriptor::CPPTYPE_DOUBLE:
	{
		double value;
		if ( option_->has_double_value() )
			value = option_->double_value();
		else if ( option_->has_positive_int_value() )
			value = option_->positive_int_value();
		else if ( option_->has_negative_int_value() )
			value = option_->negative_int_value();
		else
			return AddValueError( "Value must be number for double option \"" + field->full_name() + "\"." );
		unknown->AddFixed64( field->number(), WireFormatLite::EncodeDouble( value ) );
		break;
	}
	case FieldDescriptor::CPPTYPE_BOOL:
	{
		if ( !option_->has_identifier_value() )
			return AddValueError( "Value must be identifier for boolean option \"" + field->full_name() + "\"." );
		uint64 value;
		if ( option_->identifier_value() == "true" )
			value = 1;
		else if ( option_->identifier_value() == "false" )
			value = 0;
		else
			return AddValueError( "Value must be \"true\" or \"false\" for boolean option \"" + field->full_name() + "\"." );
		unknown->AddVarint( field->number(), value );
		break;
	}
	case FieldDescriptor::CPPTYPE_ENUM:
	{
		if ( !option_->has_identifier_value() )
			return AddValueError( "Value must be identifier for enum-valued option \"" + field->full_name() + "\"." );
		const EnumDescriptor *type = field->enum_type();
		const string &name = option_->identifier_value();
		const EnumValueDescriptor *value = NULL;
		if ( type->file()->pool() != DescriptorPool::generated_pool() )
		{
			string full_name = type->full_name();
			full_name.resize( full_name.size() - type->name().size() );
			full_name += name;
			Symbol symbol = builder_->FindSymbolNotEnforcingDeps( full_name );
			if ( !symbol.IsNull() && symbol.type == Symbol::ENUM_VALUE )
			{
				if ( symbol.enum_value->type() != type )
					return AddValueError( "Enum type \"" + type->full_name() + "\" has no value named \"" + name +
						"\" for option \"" + field->full_name() + "\". This appears to be a value from a sibling type." );
				value = symbol.enum_value;
			}
		}
		else
			value = type->FindValueByName( name );

		if ( value == NULL )
			return AddValueError( "Enum type \"" + field->enum_type()->full_name() + "\" has no value named \"" + name +
				"\" for option \"" + field->full_name() + "\"." );
		unknown->AddVarint( field->number(), value->number() );
		break;
	}
	case FieldDescriptor::CPPTYPE_STRING:
		if ( !option_->has_string_value() )
			return AddValueError( "Value must be quoted string for string option \"" + field->full_name() + "\"." );
		unknown->AddLengthDelimited( field->number(), option_->string_value() );
		break;
	case FieldDescriptor::CPPTYPE_MESSAGE:
		return AddValueError( "Option \"" + field->full_name() +
			"\" is a message.  To set fields within it, use syntax like \"" + field->name() + ".foo = value\"." );
	}
	return true;
}

void DescriptorBuilder::OptionInterpreter::SetInt32( int number, int32 value,
	FieldDescriptor::Type type, UnknownFieldSet *unknown )
{
	switch ( type )
	{
	case FieldDescriptor::TYPE_INT32:
		unknown->AddVarint( number, value );
		break;
	case FieldDescriptor::TYPE_SFIXED32:
		unknown->AddFixed32( number, value );
		break;
	case FieldDescriptor::TYPE_SINT32:
		unknown->AddVarint( number, WireFormatLite::ZigZagEncode32( value ) );
		break;
	default:
#line 4339 "google/protobuf/descriptor.cc"
		GOOGLE_LOG( DFATAL ) << "Invalid wire type for CPPTYPE_INT32: " << type;
		break;
	}
}

void DescriptorBuilder::OptionInterpreter::SetInt64( int number, int64 value,
	FieldDescriptor::Type type, UnknownFieldSet *unknown )
{
	switch ( type )
	{
	case FieldDescriptor::TYPE_INT64:
		unknown->AddVarint( number, value );
		break;
	case FieldDescriptor::TYPE_SFIXED64:
		unknown->AddFixed64( number, value );
		break;
	case FieldDescriptor::TYPE_SINT64:
		unknown->AddVarint( number, WireFormatLite::ZigZagEncode64( value ) );
		break;
	default:
#line 4361 "google/protobuf/descriptor.cc"
		GOOGLE_LOG( DFATAL ) << "Invalid wire type for CPPTYPE_INT64: " << type;
		break;
	}
}

void DescriptorBuilder::OptionInterpreter::SetUInt32( int number, uint32 value,
	FieldDescriptor::Type type, UnknownFieldSet *unknown )
{
	switch ( type )
	{
	case FieldDescriptor::TYPE_UINT32:
		unknown->AddVarint( number, value );
		break;
	case FieldDescriptor::TYPE_FIXED32:
		unknown->AddFixed32( number, value );
		break;
	default:
#line 4378 "google/protobuf/descriptor.cc"
		GOOGLE_LOG( DFATAL ) << "Invalid wire type for CPPTYPE_UINT32: " << type;
		break;
	}
}

void DescriptorBuilder::OptionInterpreter::SetUInt64( int number, uint64 value,
	FieldDescriptor::Type type, UnknownFieldSet *unknown )
{
	switch ( type )
	{
	case FieldDescriptor::TYPE_UINT64:
		unknown->AddVarint( number, value );
		break;
	case FieldDescriptor::TYPE_FIXED64:
		unknown->AddFixed64( number, value );
		break;
	default:
#line 4395 "google/protobuf/descriptor.cc"
		GOOGLE_LOG( DFATAL ) << "Invalid wire type for CPPTYPE_UINT64: " << type;
		break;
	}
}

}
}
