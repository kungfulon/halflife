#ifndef OBJECTLIST_H
#define OBJECTLIST_H
#ifdef _WIN32
#pragma once
#endif

#include "IObjectContainer.h"

class ObjectList : public IObjectContainer
{
public:
	ObjectList();
	virtual ~ObjectList();
	virtual void Init();
	virtual bool Add( void *newObject );
	virtual bool Remove( void *object );
	virtual void Clear( bool freeElementsMemory );
	virtual void *GetFirst();
	virtual void *GetNext();
	virtual int CountElements();
	virtual bool Contains( void *object );
	virtual bool IsEmpty();
	void *RemoveTail();
	void *RemoveHead();
	bool AddTail( void *newObject );
	bool AddHead( void *newObject );

	struct element_s
	{
		element_s *prev;
		element_s *next;
		void *object;
	};
	typedef element_s element_t;

protected:
	element_t *head;
	element_t *tail;
	element_t *current;
	int number;
};

#endif // OBJECTLIST_H
