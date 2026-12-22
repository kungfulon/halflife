#ifndef CEF_INCLUDE_CEF_RUNNABLE_H
#define CEF_INCLUDE_CEF_RUNNABLE_H

#include "include/cef_task.h"
#include "include/internal/cef_tuple.h"

template <class Function, class Params>
class CefRunnableFunction : public CefTask
{
public:
	CefRunnableFunction( Function function, const Params &params )
		: function_( function ), params_( params ) {}
	virtual ~CefRunnableFunction() {}
	virtual void Execute( CefThreadId threadId )
	{
		if ( function_ )
			DispatchToFunction( function_, params_ );
	}

private:
	Function function_;
	Params params_;
	IMPLEMENT_REFCOUNTING( CefRunnableFunction );
};

template <class Function, class A, class B, class C>
inline CefRefPtr<CefTask> NewCefRunnableFunction( Function function, const A &a, const B &b, const C &c )
{
	typedef Tuple3<A, B, C> Params;
	return new CefRunnableFunction<Function, Params>( function, MakeTuple( a, b, c ) );
}

#endif // CEF_INCLUDE_CEF_RUNNABLE_H
