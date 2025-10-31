//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     memoryinputstream.h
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

#ifndef _CB_MEMORY_INPUT_STREAM_H_
 #define _CB_MEMORY_INPUT_STREAM_H_

#if (_USER_MODE_ || _CONSOLE || _WINDOWS || _WINDLL)
 #include <new.h>
#else
 #include <kclass/kbase.h>
#endif

#include "iinputstream.h"

namespace kstream {

template <class Type>
class MemoryInputStream : public IInputStream<Type>
{
  //
  // types
  //
  public:
  protected:
  private:

  //
  // methods
  //
  public:
   MemoryInputStream (ArrayType pVal, int size) 
    : IInputStream<Type> (),
      m_data (pVal), 
      m_size ((NULL == pVal) ? 0 : size), 
      m_position (0)
   {
   } // MemoryInputStream

   MemoryInputStream (const MemoryInputStream& right) 
    : IInputStream<Type> (right),
      m_data (right.m_data), m_size (right.m_size), m_position (right.m_position) 
   {
   } // MemoryInputStream
    
   virtual ~MemoryInputStream () 
   {
     m_data     = NULL;
     m_size     = 0;
     m_position = 0;
   } // ~MemoryInputStream

   MemoryInputStream& operator= (const MemoryInputStream& right)
   {
     if (this != &right)
     {
       this->~MemoryInputStream ();
       new (this) MemoryInputStream (right);
     }
     return *this;
   } // operator=

   virtual  int  read (ArrayType pVal, int size)
   {
     int result = 0;

     if (NULL != m_data && m_size > m_position)
     {
       if ((m_size - m_position) < size)
         size = m_size - m_position;

       for (result=0; result < size; ++result)
         pVal[result] = m_data[m_position++];
     }
     
     return result;
   } // read

   virtual  int  skip (int size)
   {
     int result = 0;

     if (NULL != m_data && m_size > m_position)
     {
       if ((m_size - m_position) < size)
         size = m_size - m_position;

       m_position += size;
       result      = size;
     }
     
     return result;
   } // read

   virtual  int  available () const
   {
     int result = 0;

     if (NULL != m_data && m_size > m_position)
       result = m_size - m_position;

     return result;
   } // available

  protected:
   MemoryInputStream () 
    : IInputStream<Type> (),
      m_data (NULL), m_size (0), m_position (0)
   {
   } // MemoryInputStream

  private:
  
  //
  // data
  //
  public:
  protected:
  private:
   ArrayType   m_data;
   int         m_size;
   int         m_position;
}; // MemoryInputStream

} // namespace kstream {

#endif // _CB_MEMORY_INPUT_STREAM_H_

