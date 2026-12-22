#ifndef GOOGLE_PROTOBUF_DESCRIPTOR_H
#define GOOGLE_PROTOBUF_DESCRIPTOR_H

#include <google/protobuf/stubs/common.h>
#include <vector>

namespace google {
namespace protobuf {

class Descriptor;
class FieldDescriptor;
class EnumDescriptor;
class EnumValueDescriptor;
class ServiceDescriptor;
class MethodDescriptor;
class FileDescriptor;
class DescriptorPool;
class DescriptorDatabase;
class DescriptorBuilder;
class FileDescriptorTables;
class Message;
class DescriptorProto;
class FieldDescriptorProto;
class EnumDescriptorProto;
class EnumValueDescriptorProto;
class ServiceDescriptorProto;
class MethodDescriptorProto;
class FileDescriptorProto;
class MessageOptions;
class FieldOptions;
class EnumOptions;
class EnumValueOptions;
class ServiceOptions;
class MethodOptions;
class FileOptions;

class Descriptor
{
public:
	struct ExtensionRange
	{
		int start;
		int end;
	};

	const string &name() const;
	const string &full_name() const;
	int index() const;
	const FileDescriptor *file() const;
	const Descriptor *containing_type() const;
	const MessageOptions &options() const;
	void CopyTo( DescriptorProto * ) const;
	string DebugString() const;
	int field_count() const;
	const FieldDescriptor *field( int ) const;
	const FieldDescriptor *FindFieldByNumber( int ) const;
	const FieldDescriptor *FindFieldByName( const string & ) const;
	const FieldDescriptor *FindFieldByLowercaseName( const string & ) const;
	const FieldDescriptor *FindFieldByCamelcaseName( const string & ) const;
	int nested_type_count() const;
	const Descriptor *nested_type( int ) const;
	const Descriptor *FindNestedTypeByName( const string & ) const;
	int enum_type_count() const;
	const EnumDescriptor *enum_type( int ) const;
	const EnumDescriptor *FindEnumTypeByName( const string & ) const;
	const EnumValueDescriptor *FindEnumValueByName( const string & ) const;
	int extension_range_count() const;
	const ExtensionRange *extension_range( int ) const;
	bool IsExtensionNumber( int ) const;
	int extension_count() const;
	const FieldDescriptor *extension( int ) const;
	const FieldDescriptor *FindExtensionByName( const string & ) const;
	const FieldDescriptor *FindExtensionByLowercaseName( const string & ) const;
	const FieldDescriptor *FindExtensionByCamelcaseName( const string & ) const;
	void DebugString( int, string * ) const;

private:
	typedef MessageOptions OptionsType;
	Descriptor() {}
	friend class DescriptorBuilder;
	friend class FileDescriptorTables;
	friend class DescriptorPool;
	friend class FieldDescriptor;
	friend class EnumDescriptor;
	friend class EnumValueDescriptor;
	friend class ServiceDescriptor;
	friend class MethodDescriptor;
	friend class FileDescriptor;

	const string *name_;
	const string *full_name_;
	const FileDescriptor *file_;
	const Descriptor *containing_type_;
	const MessageOptions *options_;
	bool is_placeholder_;
	bool is_unqualified_placeholder_;
	int field_count_;
	FieldDescriptor *fields_;
	int nested_type_count_;
	Descriptor *nested_types_;
	int enum_type_count_;
	EnumDescriptor *enum_types_;
	int extension_range_count_;
	ExtensionRange *extension_ranges_;
	int extension_count_;
	FieldDescriptor *extensions_;
	GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( Descriptor );
};

class FieldDescriptor
{
public:
	enum Type
	{
		TYPE_DOUBLE = 1,
		TYPE_FLOAT = 2,
		TYPE_INT64 = 3,
		TYPE_UINT64 = 4,
		TYPE_INT32 = 5,
		TYPE_FIXED64 = 6,
		TYPE_FIXED32 = 7,
		TYPE_BOOL = 8,
		TYPE_STRING = 9,
		TYPE_GROUP = 10,
		TYPE_MESSAGE = 11,
		TYPE_BYTES = 12,
		TYPE_UINT32 = 13,
		TYPE_ENUM = 14,
		TYPE_SFIXED32 = 15,
		TYPE_SFIXED64 = 16,
		TYPE_SINT32 = 17,
		TYPE_SINT64 = 18,
		MAX_TYPE = 18
	};

	enum CppType
	{
		CPPTYPE_INT32 = 1,
		CPPTYPE_INT64 = 2,
		CPPTYPE_UINT32 = 3,
		CPPTYPE_UINT64 = 4,
		CPPTYPE_DOUBLE = 5,
		CPPTYPE_FLOAT = 6,
		CPPTYPE_BOOL = 7,
		CPPTYPE_ENUM = 8,
		CPPTYPE_STRING = 9,
		CPPTYPE_MESSAGE = 10,
		MAX_CPPTYPE = 10
	};

	enum Label
	{
		LABEL_OPTIONAL = 1,
		LABEL_REQUIRED = 2,
		LABEL_REPEATED = 3,
		MAX_LABEL = 3
	};

	static const int kMaxNumber = ( 1 << 29 ) - 1;
	static const int kFirstReservedNumber = 19000;
	static const int kLastReservedNumber = 19999;

	const string &name() const;
	const string &full_name() const;
	const FileDescriptor *file() const;
	bool is_extension() const;
	int number() const;
	const string &lowercase_name() const;
	const string &camelcase_name() const;
	Type type() const;
	CppType cpp_type() const;
	Label label() const;
	bool is_required() const;
	bool is_optional() const;
	bool is_repeated() const;
	bool is_packable() const;
	int index() const;
	bool has_default_value() const;
	int32 default_value_int32() const;
	int64 default_value_int64() const;
	uint32 default_value_uint32() const;
	uint64 default_value_uint64() const;
	float default_value_float() const;
	double default_value_double() const;
	bool default_value_bool() const;
	const EnumValueDescriptor *default_value_enum() const;
	const string &default_value_string() const;
	const Descriptor *containing_type() const;
	const Descriptor *extension_scope() const;
	const Descriptor *message_type() const;
	const EnumDescriptor *enum_type() const;
	const FieldDescriptor *experimental_map_key() const;
	const FieldOptions &options() const;
	void CopyTo( FieldDescriptorProto * ) const;
	string DebugString() const;
	static CppType TypeToCppType( Type );
	static bool IsTypePackable( Type );
	void DebugString( int, string * ) const;
	string DefaultValueAsString( bool ) const;

private:
	typedef FieldOptions OptionsType;
	FieldDescriptor() {}
	friend class DescriptorBuilder;
	friend class FileDescriptorTables;
	friend class DescriptorPool;
	friend class Descriptor;
	friend class EnumDescriptor;
	friend class EnumValueDescriptor;
	friend class ServiceDescriptor;
	friend class MethodDescriptor;
	friend class FileDescriptor;

	const string *name_;
	const string *full_name_;
	const string *lowercase_name_;
	const string *camelcase_name_;
	const FileDescriptor *file_;
	int number_;
	Type type_;
	Label label_;
	bool is_extension_;
	const Descriptor *containing_type_;
	const Descriptor *extension_scope_;
	const Descriptor *message_type_;
	const EnumDescriptor *enum_type_;
	const FieldDescriptor *experimental_map_key_;
	const FieldOptions *options_;
	bool has_default_value_;
	union
	{
		int32 default_value_int32_;
		int64 default_value_int64_;
		uint32 default_value_uint32_;
		uint64 default_value_uint64_;
		float default_value_float_;
		double default_value_double_;
		bool default_value_bool_;
		const EnumValueDescriptor *default_value_enum_;
		const string *default_value_string_;
	};
	static const CppType kTypeToCppTypeMap[19];
	static const char *const kTypeToName[19];
	static const char *const kLabelToName[4];
	GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( FieldDescriptor );
};

class EnumDescriptor
{
public:
	const string &name() const;
	const string &full_name() const;
	int index() const;
	const FileDescriptor *file() const;
	int value_count() const;
	const EnumValueDescriptor *value( int ) const;
	const EnumValueDescriptor *FindValueByName( const string & ) const;
	const EnumValueDescriptor *FindValueByNumber( int ) const;
	const Descriptor *containing_type() const;
	const EnumOptions &options() const;
	void CopyTo( EnumDescriptorProto * ) const;
	string DebugString() const;
	void DebugString( int, string * ) const;

private:
	typedef EnumOptions OptionsType;
	EnumDescriptor() {}
	friend class DescriptorBuilder;
	friend class FileDescriptorTables;
	friend class DescriptorPool;
	friend class Descriptor;
	friend class FieldDescriptor;
	friend class EnumValueDescriptor;
	friend class ServiceDescriptor;
	friend class MethodDescriptor;
	friend class FileDescriptor;

	const string *name_;
	const string *full_name_;
	const FileDescriptor *file_;
	const Descriptor *containing_type_;
	const EnumOptions *options_;
	bool is_placeholder_;
	bool is_unqualified_placeholder_;
	int value_count_;
	EnumValueDescriptor *values_;
	GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( EnumDescriptor );
};

class EnumValueDescriptor
{
public:
	const string &name() const;
	int index() const;
	int number() const;
	const string &full_name() const;
	const EnumDescriptor *type() const;
	const EnumValueOptions &options() const;
	void CopyTo( EnumValueDescriptorProto * ) const;
	string DebugString() const;
	void DebugString( int, string * ) const;

private:
	typedef EnumValueOptions OptionsType;
	EnumValueDescriptor() {}
	friend class DescriptorBuilder;
	friend class FileDescriptorTables;
	friend class DescriptorPool;
	friend class Descriptor;
	friend class FieldDescriptor;
	friend class EnumDescriptor;
	friend class ServiceDescriptor;
	friend class MethodDescriptor;
	friend class FileDescriptor;

	const string *name_;
	const string *full_name_;
	int number_;
	const EnumDescriptor *type_;
	const EnumValueOptions *options_;
	GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( EnumValueDescriptor );
};

class ServiceDescriptor
{
public:
	const string &name() const;
	const string &full_name() const;
	int index() const;
	const FileDescriptor *file() const;
	const ServiceOptions &options() const;
	int method_count() const;
	const MethodDescriptor *method( int ) const;
	const MethodDescriptor *FindMethodByName( const string & ) const;
	void CopyTo( ServiceDescriptorProto * ) const;
	string DebugString() const;
	void DebugString( string * ) const;

private:
	typedef ServiceOptions OptionsType;
	ServiceDescriptor() {}
	friend class DescriptorBuilder;
	friend class FileDescriptorTables;
	friend class DescriptorPool;
	friend class Descriptor;
	friend class FieldDescriptor;
	friend class EnumDescriptor;
	friend class EnumValueDescriptor;
	friend class MethodDescriptor;
	friend class FileDescriptor;

	const string *name_;
	const string *full_name_;
	const FileDescriptor *file_;
	const ServiceOptions *options_;
	int method_count_;
	MethodDescriptor *methods_;
	GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( ServiceDescriptor );
};

class MethodDescriptor
{
public:
	const string &name() const;
	const string &full_name() const;
	int index() const;
	const ServiceDescriptor *service() const;
	const Descriptor *input_type() const;
	const Descriptor *output_type() const;
	const MethodOptions &options() const;
	void CopyTo( MethodDescriptorProto * ) const;
	string DebugString() const;
	void DebugString( int, string * ) const;

private:
	typedef MethodOptions OptionsType;
	MethodDescriptor() {}
	friend class DescriptorBuilder;
	friend class FileDescriptorTables;
	friend class DescriptorPool;
	friend class Descriptor;
	friend class FieldDescriptor;
	friend class EnumDescriptor;
	friend class EnumValueDescriptor;
	friend class ServiceDescriptor;
	friend class FileDescriptor;

	const string *name_;
	const string *full_name_;
	const ServiceDescriptor *service_;
	const Descriptor *input_type_;
	const Descriptor *output_type_;
	const MethodOptions *options_;
	GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( MethodDescriptor );
};

class FileDescriptor
{
public:
	const string &name() const;
	const string &package() const;
	const DescriptorPool *pool() const;
	int dependency_count() const;
	const FileDescriptor *dependency( int ) const;
	int message_type_count() const;
	const Descriptor *message_type( int ) const;
	int enum_type_count() const;
	const EnumDescriptor *enum_type( int ) const;
	int service_count() const;
	const ServiceDescriptor *service( int ) const;
	int extension_count() const;
	const FieldDescriptor *extension( int ) const;
	const FileOptions &options() const;
	const Descriptor *FindMessageTypeByName( const string & ) const;
	const EnumDescriptor *FindEnumTypeByName( const string & ) const;
	const EnumValueDescriptor *FindEnumValueByName( const string & ) const;
	const ServiceDescriptor *FindServiceByName( const string & ) const;
	const FieldDescriptor *FindExtensionByName( const string & ) const;
	const FieldDescriptor *FindExtensionByLowercaseName( const string & ) const;
	const FieldDescriptor *FindExtensionByCamelcaseName( const string & ) const;
	void CopyTo( FileDescriptorProto * ) const;
	string DebugString() const;

private:
	typedef FileOptions OptionsType;
	FileDescriptor() {}
	friend class DescriptorBuilder;
	friend class FileDescriptorTables;
	friend class DescriptorPool;
	friend class Descriptor;
	friend class FieldDescriptor;
	friend class EnumDescriptor;
	friend class EnumValueDescriptor;
	friend class ServiceDescriptor;
	friend class MethodDescriptor;

	const string *name_;
	const string *package_;
	const DescriptorPool *pool_;
	int dependency_count_;
	const FileDescriptor **dependencies_;
	int message_type_count_;
	Descriptor *message_types_;
	int enum_type_count_;
	EnumDescriptor *enum_types_;
	int service_count_;
	ServiceDescriptor *services_;
	int extension_count_;
	FieldDescriptor *extensions_;
	const FileOptions *options_;
	const FileDescriptorTables *tables_;
	GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( FileDescriptor );
};

class DescriptorPool
{
public:
	class Tables;
	class ErrorCollector
	{
	public:
		enum ErrorLocation
		{
			NAME, NUMBER, TYPE, EXTENDEE, DEFAULT_VALUE, INPUT_TYPE, OUTPUT_TYPE,
			OPTION_NAME, OPTION_VALUE, OTHER
		};
		virtual ~ErrorCollector();
		virtual void AddError( const string &filename, const string &element, const Message *descriptor,
			ErrorLocation location, const string &message ) = 0;
	};

	DescriptorPool();
	DescriptorPool( DescriptorDatabase *, ErrorCollector * );
	~DescriptorPool();
	static const DescriptorPool *generated_pool();
	const FileDescriptor *FindFileByName( const string & ) const;
	const FileDescriptor *FindFileContainingSymbol( const string & ) const;
	const Descriptor *FindMessageTypeByName( const string & ) const;
	const FieldDescriptor *FindFieldByName( const string & ) const;
	const FieldDescriptor *FindExtensionByName( const string & ) const;
	const EnumDescriptor *FindEnumTypeByName( const string & ) const;
	const EnumValueDescriptor *FindEnumValueByName( const string & ) const;
	const ServiceDescriptor *FindServiceByName( const string & ) const;
	const MethodDescriptor *FindMethodByName( const string & ) const;
	const FieldDescriptor *FindExtensionByNumber( const Descriptor *, int ) const;
	void FindAllExtensions( const Descriptor *, std::vector<const FieldDescriptor *> * ) const;
	const FileDescriptor *BuildFile( const FileDescriptorProto & );
	const FileDescriptor *BuildFileCollectingErrors( const FileDescriptorProto &, ErrorCollector * );
	void AllowUnknownDependencies();
	DescriptorPool( const DescriptorPool * );
	static void InternalAddGeneratedFile( const void *, int );
	static DescriptorPool *internal_generated_pool();
	void InternalDontEnforceDependencies();
	void internal_set_underlay( const DescriptorPool * );
	bool InternalIsFileLoaded( const string & ) const;
	bool TryFindFileInFallbackDatabase( const string & ) const;
	bool TryFindSymbolInFallbackDatabase( const string & ) const;
	bool TryFindExtensionInFallbackDatabase( const Descriptor *, int ) const;
	const FileDescriptor *BuildFileFromDatabase( const FileDescriptorProto & ) const;

private:
	friend class DescriptorBuilder;
	friend class FileDescriptorTables;
	friend class Descriptor;
	friend class FieldDescriptor;
	friend class EnumDescriptor;
	friend class EnumValueDescriptor;
	friend class ServiceDescriptor;
	friend class MethodDescriptor;
	friend class FileDescriptor;

	internal::Mutex *mutex_;
	DescriptorDatabase *fallback_database_;
	ErrorCollector *default_error_collector_;
	const DescriptorPool *underlay_;
	internal::scoped_ptr<Tables> tables_;
	bool enforce_dependencies_;
	bool allow_unknown_;
	GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( DescriptorPool );
};

inline const string &Descriptor::name() const
{
	return *name_;
}

inline const string &Descriptor::full_name() const
{
	return *full_name_;
}

inline const FileDescriptor *Descriptor::file() const
{
	return file_;
}

inline const Descriptor *Descriptor::containing_type() const
{
	return containing_type_;
}

inline int Descriptor::field_count() const
{
	return field_count_;
}

inline int Descriptor::nested_type_count() const
{
	return nested_type_count_;
}

inline int Descriptor::enum_type_count() const
{
	return enum_type_count_;
}

inline const FieldDescriptor *Descriptor::field( int index ) const
{
	return &fields_[index];
}

inline const Descriptor *Descriptor::nested_type( int index ) const
{
	return &nested_types_[index];
}

inline const EnumDescriptor *Descriptor::enum_type( int index ) const
{
	return &enum_types_[index];
}

inline int Descriptor::extension_range_count() const
{
	return extension_range_count_;
}

inline int Descriptor::extension_count() const
{
	return extension_count_;
}

inline const Descriptor::ExtensionRange *Descriptor::extension_range( int index ) const
{
	return &extension_ranges_[index];
}

inline const FieldDescriptor *Descriptor::extension( int index ) const
{
	return &extensions_[index];
}

inline const MessageOptions &Descriptor::options() const
{
	return *options_;
}

inline const string &FieldDescriptor::name() const
{
	return *name_;
}

inline const string &FieldDescriptor::full_name() const
{
	return *full_name_;
}

inline const string &FieldDescriptor::lowercase_name() const
{
	return *lowercase_name_;
}

inline const string &FieldDescriptor::camelcase_name() const
{
	return *camelcase_name_;
}

inline const FileDescriptor *FieldDescriptor::file() const
{
	return file_;
}

inline int FieldDescriptor::number() const
{
	return number_;
}

inline bool FieldDescriptor::is_extension() const
{
	return is_extension_;
}

inline FieldDescriptor::Type FieldDescriptor::type() const
{
	return type_;
}

inline FieldDescriptor::Label FieldDescriptor::label() const
{
	return label_;
}

inline const Descriptor *FieldDescriptor::containing_type() const
{
	return containing_type_;
}

inline int FieldDescriptor::index() const
{
	if ( !is_extension_ )
		return this - containing_type_->fields_;
	if ( extension_scope_ )
		return this - extension_scope_->extensions_;
	return this - file_->extensions_;
}

inline const Descriptor *FieldDescriptor::extension_scope() const
{
	return extension_scope_;
}

inline const Descriptor *FieldDescriptor::message_type() const
{
	return message_type_;
}

inline const EnumDescriptor *FieldDescriptor::enum_type() const
{
	return enum_type_;
}

inline const FieldDescriptor *FieldDescriptor::experimental_map_key() const
{
	return experimental_map_key_;
}

inline const FieldOptions &FieldDescriptor::options() const
{
	return *options_;
}

inline bool FieldDescriptor::has_default_value() const
{
	return has_default_value_;
}

inline int32 FieldDescriptor::default_value_int32() const
{
	return default_value_int32_;
}

inline int64 FieldDescriptor::default_value_int64() const
{
	return default_value_int64_;
}

inline uint32 FieldDescriptor::default_value_uint32() const
{
	return default_value_uint32_;
}

inline uint64 FieldDescriptor::default_value_uint64() const
{
	return default_value_uint64_;
}

inline float FieldDescriptor::default_value_float() const
{
	return default_value_float_;
}

inline double FieldDescriptor::default_value_double() const
{
	return default_value_double_;
}

inline bool FieldDescriptor::default_value_bool() const
{
	return default_value_bool_;
}

inline const EnumValueDescriptor *FieldDescriptor::default_value_enum() const
{
	return default_value_enum_;
}

inline const string &FieldDescriptor::default_value_string() const
{
	return *default_value_string_;
}

inline const string &EnumDescriptor::name() const
{
	return *name_;
}

inline const string &EnumDescriptor::full_name() const
{
	return *full_name_;
}

inline const FileDescriptor *EnumDescriptor::file() const
{
	return file_;
}

inline const Descriptor *EnumDescriptor::containing_type() const
{
	return containing_type_;
}

inline int EnumDescriptor::value_count() const
{
	return value_count_;
}

inline const EnumValueDescriptor *EnumDescriptor::value( int index ) const
{
	return &values_[index];
}

inline const EnumOptions &EnumDescriptor::options() const
{
	return *options_;
}

inline const string &EnumValueDescriptor::name() const
{
	return *name_;
}

inline const string &EnumValueDescriptor::full_name() const
{
	return *full_name_;
}

inline int EnumValueDescriptor::number() const
{
	return number_;
}

inline const EnumDescriptor *EnumValueDescriptor::type() const
{
	return type_;
}

inline const EnumValueOptions &EnumValueDescriptor::options() const
{
	return *options_;
}

inline const string &ServiceDescriptor::name() const
{
	return *name_;
}

inline const string &ServiceDescriptor::full_name() const
{
	return *full_name_;
}

inline const FileDescriptor *ServiceDescriptor::file() const
{
	return file_;
}

inline int ServiceDescriptor::method_count() const
{
	return method_count_;
}

inline const MethodDescriptor *ServiceDescriptor::method( int index ) const
{
	return &methods_[index];
}

inline const ServiceOptions &ServiceDescriptor::options() const
{
	return *options_;
}

inline const string &MethodDescriptor::name() const
{
	return *name_;
}

inline const string &MethodDescriptor::full_name() const
{
	return *full_name_;
}

inline const ServiceDescriptor *MethodDescriptor::service() const
{
	return service_;
}

inline const Descriptor *MethodDescriptor::input_type() const
{
	return input_type_;
}

inline const Descriptor *MethodDescriptor::output_type() const
{
	return output_type_;
}

inline const MethodOptions &MethodDescriptor::options() const
{
	return *options_;
}

inline const string &FileDescriptor::name() const
{
	return *name_;
}

inline const string &FileDescriptor::package() const
{
	return *package_;
}

inline const DescriptorPool *FileDescriptor::pool() const
{
	return pool_;
}

inline int FileDescriptor::dependency_count() const
{
	return dependency_count_;
}

inline int FileDescriptor::message_type_count() const
{
	return message_type_count_;
}

inline int FileDescriptor::enum_type_count() const
{
	return enum_type_count_;
}

inline int FileDescriptor::service_count() const
{
	return service_count_;
}

inline int FileDescriptor::extension_count() const
{
	return extension_count_;
}

inline const FileOptions &FileDescriptor::options() const
{
	return *options_;
}

inline const Descriptor *FileDescriptor::message_type( int index ) const
{
	return &message_types_[index];
}

inline const EnumDescriptor *FileDescriptor::enum_type( int index ) const
{
	return &enum_types_[index];
}

inline const ServiceDescriptor *FileDescriptor::service( int index ) const
{
	return &services_[index];
}

inline const FieldDescriptor *FileDescriptor::extension( int index ) const
{
	return &extensions_[index];
}

inline bool FieldDescriptor::is_required() const
{
	return label() == LABEL_REQUIRED;
}

inline bool FieldDescriptor::is_optional() const
{
	return label() == LABEL_OPTIONAL;
}

inline bool FieldDescriptor::is_repeated() const
{
	return label() == LABEL_REPEATED;
}

inline bool FieldDescriptor::is_packable() const
{
	return is_repeated() && IsTypePackable( type() );
}

inline FieldDescriptor::CppType FieldDescriptor::cpp_type() const
{
	return kTypeToCppTypeMap[type_];
}

inline FieldDescriptor::CppType FieldDescriptor::TypeToCppType( Type type )
{
	return kTypeToCppTypeMap[type];
}

inline bool FieldDescriptor::IsTypePackable( Type type )
{
	return type != TYPE_STRING && type != TYPE_GROUP && type != TYPE_MESSAGE && type != TYPE_BYTES;
}

inline const FileDescriptor *FileDescriptor::dependency( int index ) const
{
	return dependencies_[index];
}

}
}
#endif
