#ifndef CEF_INCLUDE_INTERNAL_CEF_TUPLE_H
#define CEF_INCLUDE_INTERNAL_CEF_TUPLE_H

template <class T> struct TupleTraits
{
	typedef const T &ParamType;
};

template <class A, class B, class C> struct Tuple3
{
	Tuple3() {}
	Tuple3( typename TupleTraits<A>::ParamType a, typename TupleTraits<B>::ParamType b,
		typename TupleTraits<C>::ParamType c ) : a( a ), b( b ), c( c ) {}

	A a;
	B b;
	C c;
};

template <class A, class B, class C>
inline Tuple3<A, B, C> MakeTuple( const A &a, const B &b, const C &c )
{
	return Tuple3<A, B, C>( a, b, c );
}

template <class F, class A, class B, class C>
inline void DispatchToFunction( F function, const Tuple3<A, B, C> &params )
{
	function( params.a, params.b, params.c );
}

#endif // CEF_INCLUDE_INTERNAL_CEF_TUPLE_H
