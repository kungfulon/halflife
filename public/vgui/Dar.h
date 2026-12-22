#ifndef VGUI_DAR_H
#define VGUI_DAR_H
#ifdef _WIN32
#pragma once
#endif

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

namespace vgui2
{
	template< class T >
	class Dar
	{
	public:
		Dar() : _count( 0 ), _capacity( 0 ), _data( NULL ) {}
		Dar( int arg1 );
		~Dar() { delete [] _data; }
		void EnsureCapacity( int arg1 );
		void SetCount( int arg1 );
		int GetCount();
		int AddElement( T arg1 );
		void MoveElementToEnd( T arg1 );
		int FindElement( T arg1 );
		bool HasElement( T arg1 );
		int PutElement( T arg1 );
		void InsertElementAt( T arg1, int arg2 );
		void SetElementAt( T arg1, int arg2 );
		void RemoveElementAt( int arg1 );
		void RemoveElementsBefore( int arg1 );
		void RemoveElement( T arg1 );
		void RemoveAll();
		T operator[]( int arg1 );
		void * GetBaseData();
		void CopyFrom( Dar<T> & arg1 );

	protected:
		int _count;
		int _capacity;
		T * _data;
	};
	template< class T >
	inline void Dar<T>::RemoveAll()
	{
		_count = 0;
	}

	template< class T >
	inline void Dar<T>::EnsureCapacity( int wantedCapacity )
	{
		if ( wantedCapacity <= _capacity )
		{
			return;
		}
		int newCapacity = _capacity;
		if ( !newCapacity )
		{
			newCapacity = 1;
		}
		while ( newCapacity < wantedCapacity )
		{
			newCapacity *= 2;
		}
		T *newData = new T[newCapacity];
		if ( !newData )
		{
			exit( 0 );
			return;
		}
		memset( newData, 0, sizeof( T ) * newCapacity );
		_capacity = newCapacity;
		for ( int i = 0; i < _count; i++ )
		{
			newData[i] = _data[i];
		}
		delete [] _data;
		_data = newData;
	}

	template< class T >
	inline int Dar<T>::GetCount()
	{
		return _count;
	}

	template< class T >
	inline int Dar<T>::AddElement( T elem )
	{
		EnsureCapacity( _count + 1 );
		_data[_count] = elem;
		return _count++;
	}

	template< class T >
	inline int Dar<T>::FindElement( T elem )
	{
		for ( int i = 0; i < _count; i++ )
		{
			if ( _data[i] == elem )
			{
				return i;
			}
		}
		return -1;
	}

	template< class T >
	inline bool Dar<T>::HasElement( T elem )
	{
		if ( FindElement( elem ) >= 0 ) return true;
		return false;
	}

	template< class T >
	inline int Dar<T>::PutElement( T elem )
	{
		int index = FindElement( elem );
		if ( index < 0 ) return AddElement( elem );
		return index;
	}

	template< class T >
	inline void Dar<T>::RemoveElementAt( int index )
	{
		if ( index < 0 || index >= _count )
		{
			return;
		}
		for ( int i = index; i < _count - 1; i++ )
		{
			_data[i] = _data[i + 1];
		}
		_count--;
	}

	template< class T >
	inline void Dar<T>::RemoveElement( T elem )
	{
		for ( int i = 0; i < _count; i++ )
		{
			if ( _data[i] == elem )
			{
				RemoveElementAt( i );
				break;
			}
		}
	}

	template< class T >
	inline T Dar<T>::operator[]( int index )
	{
		if ( index < 0 || index >= _count )
		{
			return 0;
		}
		return _data[index];
	}

#ifdef VGUI2_LIB
	template< class T >
	inline void Dar<T>::SetCount( int count )
	{
		if ( count < 0 || count > _capacity )
			return;
		_count = count;
	}

	template< class T >
	inline void Dar<T>::MoveElementToEnd( T elem )
	{
		if ( _data[_count - 1] == elem )
			return;
		for ( int i = _count - 2; i >= 0; --i )
		{
			if ( _data[i] == elem )
			{
				memmove( &_data[i], &_data[i + 1], sizeof( T ) * ( _count - ( i + 1 ) ) );
				_data[_count - 1] = elem;
				return;
			}
		}
	}

	template< class T >
	inline void Dar<T>::InsertElementAt( T elem, int index )
	{
		if ( index < 0 || index > _count )
			return;
		if ( index == _count || _count == 0 )
			AddElement( elem );
		else
		{
			AddElement( elem );
			for ( int i = _count - 1; i > index; --i )
				_data[i] = _data[i - 1];
			_data[index] = elem;
		}
	}

	template< class T >
	inline void Dar<T>::SetElementAt( T elem, int index )
	{
		if ( index < 0 || index >= _capacity )
			return;

		if ( index >= _count )
		{
			for ( int i = _count; i < index; i++ )
				_data[i] = 0;
			SetCount( index + 1 );
		}
		_data[index] = elem;
	}
#endif
}

#endif // VGUI_DAR_H
