//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  Rumyantsev Serge
//  
// Module Name:
//  
//     kcallback.h
//  
// Abstract:
//    
// Author:
//  
//  MaximE from http://www.rsdn.ru/Forum/Default.aspx?mid=1661731&flat=0   
//  
// Revision History:
//  
////

#ifndef _cb_swdev_kclass_callback_h_
 #define _cb_swdev_kclass_callback_h_

namespace kclass {

namespace callback {

template<class R>
struct callback
{
     typedef R result_type;

     //R(*fn)(void*);
     void* fn;
     void* data;
};

template<class R>
R invoke(callback<R> const& cb) 
{ 
    // return cb.fn(cb.data);
    return reinterpret_cast<R(*)(void*)> (cb.fn) (cb.data); 
}

template<class R, class P>
R invoke(callback<R> const& cb, P caller_context) 
{ 
    return reinterpret_cast<R(*)(void*, P)> (cb.fn) (cb.data, caller_context); 
}

template<class R>
callback<R> make_callback(R(*fn)(void*), void* data)
{
     callback<R> cb = { fn, data };
     return cb;
}

template<class T, class R, R(T::*mem_fn)()>
callback<R> make_callback(T* that)
{
     struct trampoline
     {
         static R thunk(void* data) { return ((T*)data->*mem_fn)(); }
     };

     callback<R> cb = { &trampoline::thunk, that };
     return cb;
}

template<class T, class P, class R, R(T::*mem_fn)(P)>
callback<R> make_callback(T* that)
{
     struct trampoline
     {
         static R thunk(void* data, P caller_context) { return ((T*)data->*mem_fn)(caller_context); }
     };

     callback<R> cb = { &trampoline::thunk, that };
     return cb;
}

//void foo(void*) { printf("%s\n", __PRETTY_FUNCTION__); }
//
//struct S
//{
//     void bar() { printf("%s\n", __PRETTY_FUNCTION__); }
//};
//
//int main()
//{
//     S s;
//     callback<void>
//           cb1 = make_callback(foo, 0)
//         , cb2 = make_callback<S, void, &S::bar>(&s) // неудобный синтаксис
//         ;
//     invoke(cb1);
//     invoke(cb2);
//}

} // namespace callback {

} // namespace kclass {

#endif // _cb_swdev_kclass_callback_h_