#include <stdio.h>
#include "minmax.h"
#include <steam/steamtypes.h>
#include "ObjectList.h"
#if defined( SWDS ) || defined( HW_ENGINE )
#include "../engine/mem.h"
#else
#include "../HLTV/common/mem.h"
#include <stdlib.h>
#define Mem_Free free
#endif

ObjectList::ObjectList()
{
	head = tail = current = NULL;
	number = 0;
}

ObjectList::~ObjectList()
{
	Clear( false );
}

bool ObjectList::AddHead( void *newObject )
{
	element_t *newElement = (element_t *)Mem_ZeroMalloc( sizeof( element_t ) );
	if ( !newElement ) return false;
	newElement->object = newObject;
	if ( head )
	{
		newElement->next = head;
		head->prev = newElement;
	}
	head = newElement;
	if ( !tail ) tail = newElement;
	++number;
	return true;
}

void *ObjectList::RemoveHead()
{
	void *retObj = NULL;
	if ( head )
	{
		element_t *newHead = head->next;
		retObj = head->object;
		if ( newHead ) newHead->prev = NULL;
		if ( head == tail ) tail = NULL;
		Mem_Free( head );
		--number;
		head = newHead;
	}
	return retObj;
}

bool ObjectList::AddTail( void *newObject )
{
	element_t *newElement = (element_t *)Mem_ZeroMalloc( sizeof( element_t ) );
	if ( !newElement ) return false;
	newElement->object = newObject;
	if ( tail )
	{
		newElement->prev = tail;
		tail->next = newElement;
	}
	tail = newElement;
	if ( !head ) head = newElement;
	++number;
	return true;
}

void *ObjectList::RemoveTail()
{
	void *retObj = NULL;
	if ( tail )
	{
		element_t *newTail = tail->prev;
		retObj = tail->object;
		if ( newTail ) newTail->next = NULL;
		if ( tail == head ) head = NULL;
		Mem_Free( tail );
		--number;
		tail = newTail;
	}
	return retObj;
}

bool ObjectList::IsEmpty() { return head == NULL; }

int ObjectList::CountElements() { return number; }

bool ObjectList::Contains( void *object )
{
	element_t *e;
	for ( e = head; e; e = e->next )
	{
		if ( e->object == object )
		{
			current = e;
			return true;
		}
	}
	return false;
}

void ObjectList::Clear( bool freeElementsMemory )
{
	element_t *e, *ne;
	for ( e = head; e; e = ne )
	{
		ne = e->next;
		if ( freeElementsMemory && e->object ) Mem_Free( e->object );
		Mem_Free( e );
	}
	head = tail = current = NULL;
	number = 0;
}

bool ObjectList::Remove( void *object )
{
	element_t *e = head;
	while ( e && e->object != object ) e = e->next;
	if ( !e ) return false;
	if ( e->prev ) e->prev->next = e->next;
	if ( e->next ) e->next->prev = e->prev;
	if ( head == e ) head = e->next;
	if ( tail == e ) tail = e->prev;
	if ( current == e ) current = e->next;
	Mem_Free( e );
	--number;
	return true;
}

void ObjectList::Init()
{
	head = tail = current = NULL;
	number = 0;
}

void *ObjectList::GetFirst()
{
	current = head ? head->next : NULL;
	return head ? head->object : NULL;
}

void *ObjectList::GetNext()
{
	if ( !current ) return NULL;
	void *retObj = current->object;
	current = current->next;
	return retObj;
}

bool ObjectList::Add( void *newObject )
{
	return AddTail( newObject );
}
