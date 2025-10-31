//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     memoryoutputstream.h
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

#ifndef _CB_MEMORY_OUTPUT_STREAM_H_
 #define _CB_MEMORY_OUTPUT_STREAM_H_

#if (_USER_MODE_ || _CONSOLE || _WINDOWS || _WINDLL)
 #include <new.h>
#else
 #include <kclass/kbase.h>
#endif

#include "ioutputstream.h"

namespace kstream {

template <class Type>
class MemoryOutputStream : public IOutputStream<Type>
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
   MemoryOutputStream () 
    : IOutputStream<Type> (), 
      m_data (NULL), 
      m_size (0),
      m_position (0), 
      m_capacity (-1),
      m_erase (true) 
   {
   } // MemoryOutputStream

   explicit 
   MemoryOutputStream (int capacity) 
    : IOutputStream<Type> (), 
      m_data (NULL), 
      m_size (0),
      m_position (0), 
      m_capacity (capacity),
      m_erase (true)
   {
     if (0 < m_capacity)
     {
       m_data = new Type [m_capacity];
       if (NULL != m_data)
         m_size = m_capacity;
     }
   } // MemoryOutputStream

   MemoryOutputStream (ArrayType data, int size) 
    : IOutputStream<Type> (), 
      m_data (data), 
      m_size ((NULL == data) ? 0 : size),
      m_position (0), 
      m_capacity (size),
      m_erase (false)
   {
   } // MemoryOutputStream

   MemoryOutputStream (const MemoryOutputStream& right) 
    : IOutputStream<Type> (right),
      m_data (right.m_data), 
      m_size (right.m_size),
      m_position (right.m_position), 
      m_capacity (right.m_capacity),
      m_erase (right.m_erase)
   {
     if (true == m_erase && NULL != m_data)
     {
       m_data = new Type [m_size];
       if (NULL != m_data)
       {
         for (int i=0; i<m_size; ++i)
           m_data[i] = right.m_data[i];
       }
       else
       {
         m_size = 0;
       }
     }  
   } // MemoryOutputStream

   virtual ~MemoryOutputStream () 
   {
     if (true == m_erase)
     {
       if (NULL != m_data)
         delete[] m_data;
       m_data = NULL;
     }
     m_size     = 0;
     m_position = 0;
     m_capacity = 0;
     m_erase    = false;
   } // ~MemoryOutputStream

   MemoryOutputStream& operator= (const MemoryOutputStream& right)
   {
     if (this != &right)
     {
       this->~MemoryOutputStream ();
       new (this) MemoryOutputStream (right);
     }
     return *this;
   } // operator=

   virtual  int write (const ArrayType pVal, int size)
   {
     if (0 <= m_capacity && (size + m_position) > m_capacity)
       size = m_capacity - m_position;

     if (size > (m_size - m_position))
     {
       ArrayType data = new Type [m_position+size];
       if (NULL != data)
       {
         if (NULL != m_data)
         {
           for (int i=0; i<m_position; ++i)
             data[i] = m_data[i];
           delete m_data;
         }
         m_size = m_position + size;
         m_data = data;
       }
       else
       {
         size = m_size - m_position;
       }
     } // if (size > (m_size - m_position))

     if (NULL != m_data && 0 < size)
     {
       for (int i=0; i<size; ++i)
         m_data[m_position++] = pVal[i];
     }

     return size;
   } // write

   virtual  int size () const
   {
     return m_position;
   } // size

   virtual  int capacity () const 
   { 
     return m_capacity; 
   } // capacity
 
   int toArray (ArrayType pVal, int size)
   {
     if (NULL != m_data)
     {
       if (size > m_position)
         size = m_position;

       for (int i=0; i<size; ++i)
         pVal[i] = m_data[i];
     }
     else
     {
       size = 0;
     }

     return size;
   } // toArray

   const ArrayType get_array () const
   {
     return m_data;
   } // get_array

  protected:
  private:
  
  //
  // data
  //
  public:
  protected:
   ArrayType   m_data;
   int         m_size;       // current size of internal buffer
   int         m_position;   // index of first free element
   int         m_capacity;   // max size, if (0 > m_capacity) then unlimit size
   bool        m_erase;      // if buffer internal then m_erase = true else m_erase = false

  private:
}; // MemoryOutputStream

} // namespace kstream {

#endif // _CB_MEMORY_OUTPUT_STREAM_H_

