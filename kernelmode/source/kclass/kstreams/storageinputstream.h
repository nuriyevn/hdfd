//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     storageinputstream.h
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

#ifndef _CB_STORAGE_INPUT_STREAM_H_
 #define _CB_STORAGE_INPUT_STREAM_H_

#if (_USER_MODE_ || _CONSOLE || _WINDOWS || _WINDLL)
 #include <new.h>
#else
 #include <kclass/kbase.h>
#endif

#include "iinputstream.h"

namespace kstream {

template <class Type, template <class> class Storage>
class StorageInputStream : public IInputStream<Type>
{
  //
  // types
  //
  public:
   typedef Storage<TokenType>  StorageType;

  protected:
  private:

  //
  // methods
  //
  public:
   StorageInputStream () 
    : IInputStream<Type> () 
   {
   } // StorageInputStream

   StorageInputStream (ArrayType pVal, int size) 
    : IInputStream<Type> () 
   {
     m_storage.push_tail (pVal, size);
   } // StorageInputStream

   StorageInputStream (const StorageType& storage) 
    : IInputStream<Type> (),
      m_storage (storage)
   {
   } // StorageInputStream
   
   StorageInputStream (const StorageInputStream& right) 
    : IInputStream<Type> (right),
      m_storage (right.m_storage)
   {
   } // StorageInputStream
    
   virtual ~StorageInputStream () 
   {
     m_storage.erase ();
   } // ~StorageInputStream

   StorageInputStream& operator= (const StorageInputStream& right)
   {
     if (this != &right)
     {
       this->~StorageInputStream ();
       new (this) StorageInputStream (right);
     }
     return *this;
   } // operator=

   virtual  int  read (ArrayType pVal, int size)
   {
     return m_storage.pop_head (pVal, size);
   } // read

   virtual  int  skip (int size)
   { 
     return m_storage.skip (size); 
   };

   virtual  int  available () const
   {
     return m_storage.size ();
   } // available

  protected:
  private:
  
  //
  // data
  //
  public:
  protected:
   StorageType m_storage;

  private:
}; // StorageInputStream

} // namespace kstream {

#endif // _CB_STORAGE_INPUT_STREAM_H_

