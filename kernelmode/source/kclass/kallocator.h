//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kallocator.h
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:14:57 2004
//  
// Revision History:
//  
////

#ifndef _KERNEL_MODE_ALLOCATOR_H_
 #define _KERNEL_MODE_ALLOCATOR_H_

namespace kclass {

template <class T> class alloc_new;
//******************************************************************//

template <class T>
class alloc_new
{
  public:
   static T* create (int count) 
   {
     T* object = NULL;
     
     if (1 == count)
       object = new T;

     return object;
   } // create

   static T* create (int count, const T& orig) 
   {
     T* object = NULL;
     
     if (1 == count)
       object = new T (orig);

     return object;
   } // create

   static void destroy (T* object)
   {
     if (NULL != object)
       delete object;
   } // destroy
}; // alloc_new

template <class T>
class alloc_newarray
{
  public:
   static T* create (int count) 
   {
     T* array = NULL;
     
     if (0 < count)
       array = new T [count];

     return array;
   } // create

   static void destroy (T* array)
   {
     if (NULL != array)
       delete[] array;
   } // destroy
}; // alloc_newarray

} //namespace kclass

template <class T, class tokenT>
class alloc_new_as_array
{
  public:
   static T* create (int count) 
   {
     return reinterpret_cast<T*> (new tokenT [count]);
   } // create

   static void destroy (T* object)
   {
     if (NULL != object)
       delete[] reinterpret_cast<tokenT*> (object);
   } // destroy
}; // alloc_new_as_array

#endif // _KERNEL_MODE_ALLOCATOR_H_




