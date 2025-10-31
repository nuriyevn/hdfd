//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     storageoutputstream.h
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:15:02 2004
//  
// Revision History:
//  
////

#ifndef _CB_STORAGE_OUTPUT_STREAM_H_
 #define _CB_STORAGE_OUTPUT_STREAM_H_

#if (_USER_MODE_ || _CONSOLE || _WINDOWS || _WINDLL)
 #include <new.h>
#else
 #include <kclass/kbase.h>
#endif

#include "ioutputstream.h"

namespace kstream {

template <class Type, template <class> class Storage>
class StorageOutputStream : public IOutputStream<Type>
{
  //
  // types
  //
  public:
   typedef Storage<TokenType>   StorageType;

  protected:
  private:

  //
  // methods
  //
  public:
   StorageOutputStream () 
    : IOutputStream<Type> (), 
      m_capacity (-1) 
   {
   } // StorageOutputStream

   explicit 
   StorageOutputStream (int capacity) 
    : IOutputStream<Type> (), 
      m_capacity (capacity)
   {
   } // StorageOutputStream

   StorageOutputStream (const StorageOutputStream& right) 
    : IOutputStream<Type> (right),
      m_storage (right.m_storage),
      m_capacity (right.m_capacity)
   {
   } // StorageOutputStream

   virtual ~StorageOutputStream () 
   {
     m_storage.erase ();
     m_capacity = 0;
   } // ~StorageOutputStream

   StorageOutputStream& operator= (const StorageOutputStream& right)
   {
     if (this != &right)
     {
       this->~StorageOutputStream ();
       new (this) StorageOutputStream (right);
     }
     return *this;
   } // operator=

   virtual  int write (ArrayType pVal, int size)
   {
     if (0 <= m_capacity && (size + m_storage.size ()) > m_capacity)
       size = m_capacity - m_storage.size ();

     if (0 < size)
       size = m_storage.push_tail (pVal, size);

     return size;
   } // write

   virtual  int size () const
   {
     return m_storage.size ();
   } // size

   virtual  int capacity () const 
   { 
     return m_capacity; 
   } // capacity
 
   virtual int toArray (ArrayType pVal, int size)
   {
     return m_storage.peek_head (pVal, size);
   } // toArray

  protected:
  private:
  
  //
  // data
  //
  public:
  protected:
   StorageType m_storage;
   int         m_capacity;

  private:
}; // StorageOutputStream

} // namespace kstream {

#endif // _CB_STORAGE_OUTPUT_STREAM_H_

