#ifndef GOOGLE_PROTOBUF_DESCRIPTOR_DATABASE_H
#define GOOGLE_PROTOBUF_DESCRIPTOR_DATABASE_H

#include <google/protobuf/stubs/common.h>
#include <map>
#include <vector>

namespace google {
namespace protobuf {

class DescriptorPool;
class FileDescriptorProto;
class DescriptorProto;
class FieldDescriptorProto;

class DescriptorDatabase
{
public:
	DescriptorDatabase() {}
	virtual ~DescriptorDatabase();
	virtual bool FindFileByName( const string &name, FileDescriptorProto *output ) = 0;
	virtual bool FindFileContainingSymbol( const string &symbol, FileDescriptorProto *output ) = 0;
	virtual bool FindFileContainingExtension( const string &extendee, int number, FileDescriptorProto *output ) = 0;
	virtual bool FindAllExtensionNumbers( const string &extendee, std::vector<int> *output ) { return false; }

private:
	GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( DescriptorDatabase );
};

class SimpleDescriptorDatabase : public DescriptorDatabase
{
public:
	SimpleDescriptorDatabase();
	virtual ~SimpleDescriptorDatabase();

	bool Add( const FileDescriptorProto &file );
	bool AddAndOwn( const FileDescriptorProto *file );
	virtual bool FindFileByName( const string &name, FileDescriptorProto *output );
	virtual bool FindFileContainingSymbol( const string &symbol, FileDescriptorProto *output );
	virtual bool FindFileContainingExtension( const string &extendee, int number, FileDescriptorProto *output );
	virtual bool FindAllExtensionNumbers( const string &extendee, std::vector<int> *output );

private:
	template<class Value>
	class DescriptorIndex
	{
	public:
		bool AddFile( const FileDescriptorProto &file, Value value );
		Value FindFile( const string &name );
		Value FindSymbol( const string &name );
		Value FindExtension( const string &extendee, int number );
		bool FindAllExtensionNumbers( const string &extendee, std::vector<int> *output );

	private:
		typedef std::map<string, Value> SymbolMap;
		typedef std::map<std::pair<string, int>, Value> ExtensionMap;

		bool AddSymbol( const string &name, Value value );
		bool AddNestedExtensions( const DescriptorProto &message, Value value );
		bool AddExtension( const FieldDescriptorProto &field, Value value );
		bool ValidateSymbolName( const string &name );
		bool IsSubSymbol( const string &parent, const string &child );
		typename SymbolMap::iterator FindLastLessOrEqual( const string &name );

		SymbolMap files_;
		SymbolMap symbols_;
		ExtensionMap extensions_;
	};

	bool MaybeCopy( const FileDescriptorProto *file, FileDescriptorProto *output );
	DescriptorIndex<const FileDescriptorProto *> index_;
	std::vector<const FileDescriptorProto *> files_;

	friend class EncodedDescriptorDatabase;
	GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( SimpleDescriptorDatabase );
};

class EncodedDescriptorDatabase : public DescriptorDatabase
{
public:
	EncodedDescriptorDatabase();
	virtual ~EncodedDescriptorDatabase();

	bool Add( const void *data, int size );
	bool AddCopy( const void *data, int size );
	bool FindNameOfFileContainingSymbol( const string &symbol, string *name );
	virtual bool FindFileByName( const string &name, FileDescriptorProto *output );
	virtual bool FindFileContainingSymbol( const string &symbol, FileDescriptorProto *output );
	virtual bool FindFileContainingExtension( const string &extendee, int number, FileDescriptorProto *output );
	virtual bool FindAllExtensionNumbers( const string &extendee, std::vector<int> *output );

private:
	typedef std::pair<const void *, int> EncodedFile;
	bool MaybeParse( EncodedFile file, FileDescriptorProto *output );
	SimpleDescriptorDatabase::DescriptorIndex<EncodedFile> index_;
	std::vector<void *> allocations_;
	GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( EncodedDescriptorDatabase );
};

class DescriptorPoolDatabase : public DescriptorDatabase
{
public:
	explicit DescriptorPoolDatabase( const DescriptorPool &pool );
	virtual ~DescriptorPoolDatabase();
	virtual bool FindFileByName( const string &name, FileDescriptorProto *output );
	virtual bool FindFileContainingSymbol( const string &symbol, FileDescriptorProto *output );
	virtual bool FindFileContainingExtension( const string &extendee, int number, FileDescriptorProto *output );
	virtual bool FindAllExtensionNumbers( const string &extendee, std::vector<int> *output );

private:
	const DescriptorPool &pool_;
	GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( DescriptorPoolDatabase );
};

class MergedDescriptorDatabase : public DescriptorDatabase
{
public:
	MergedDescriptorDatabase( DescriptorDatabase *first, DescriptorDatabase *second );
	explicit MergedDescriptorDatabase( const std::vector<DescriptorDatabase *> &sources );
	virtual ~MergedDescriptorDatabase();
	virtual bool FindFileByName( const string &name, FileDescriptorProto *output );
	virtual bool FindFileContainingSymbol( const string &symbol, FileDescriptorProto *output );
	virtual bool FindFileContainingExtension( const string &extendee, int number, FileDescriptorProto *output );
	virtual bool FindAllExtensionNumbers( const string &extendee, std::vector<int> *output );

private:
	std::vector<DescriptorDatabase *> sources_;
	GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( MergedDescriptorDatabase );
};

}
}
#endif
