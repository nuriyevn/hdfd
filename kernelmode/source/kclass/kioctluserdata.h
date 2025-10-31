//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kioctluserdata.h
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:14:58 2004
//  
// Revision History:
//  
////

#ifndef _KERNEL_MODE_IOCTL_USER_DATA_H_
 #define _KERNEL_MODE_IOCTL_USER_DATA_H_

#include "kioctldata.h"
#include "kstreams.h"

using namespace kstream;

namespace kclass {

class KIOCtlUserData;
//******************************************************************//

class KIOCtlUserData : public KIOCtlData
{
  //
  // type definitions
  //
  public:
   typedef MemoryOutputStream<unsigned char>   ByteOutputStream;
   typedef MemoryInputStream<unsigned char>    ByteInputStream;

  protected:
  private:


  //
  // methods
  //
  public:

   KIOCtlUserData (void* outputBuffer, size_t outputBufferLength, unsigned long ioControlCode)
    : KIOCtlData (NULL, 0, outputBuffer, outputBufferLength, ioControlCode),
      m_byteInputStream (static_cast <ByteInputStream::ArrayType> (outputBuffer), static_cast <int> (outputBufferLength)),
      m_byteOutputStream (),
      m_objectInputStream (m_byteInputStream),
      m_objectOutputStream (m_byteOutputStream),
      m_resultInfo (0),
      m_allocInputBuffer (true)
   {

   } // KIOCtlUserData

   KIOCtlUserData (void* inputBuffer, size_t inputBufferLength, void* outputBuffer, size_t outputBufferLength, unsigned long ioControlCode)
    : KIOCtlData (inputBuffer, inputBufferLength, outputBuffer, outputBufferLength, ioControlCode),
      m_byteInputStream (static_cast <ByteInputStream::ArrayType> (outputBuffer), static_cast <int> (outputBufferLength)),
      m_byteOutputStream (static_cast <ByteOutputStream::ArrayType> (inputBuffer), static_cast <int> (inputBufferLength)),
      m_objectInputStream (m_byteInputStream),
      m_objectOutputStream (m_byteOutputStream),
      m_resultInfo (0),
      m_allocInputBuffer (false)
   {

   } // KIOCtlUserData

   virtual ~KIOCtlUserData () 
   {
     if (true == m_allocInputBuffer && NULL != m_inputBuffer)
       delete[] reinterpret_cast <ByteInputStream::ArrayType> (m_inputBuffer);
     m_inputBuffer       = NULL;
     m_inputBufferLength = 0;
   } // ~KIOCtlUserData

   virtual void* getInputBuffer ()
   {
     if (true == m_allocInputBuffer && NULL == m_inputBuffer)
     {
       m_inputBufferLength = m_objectOutputStream.size ();
       if (0 != m_inputBufferLength)
       {
         m_inputBuffer = new ByteInputStream::TokenType [m_inputBufferLength];
         if (NULL != m_inputBuffer)
           m_objectOutputStream.toArray (static_cast <ByteInputStream::ArrayType> (m_inputBuffer), static_cast <int> (m_inputBufferLength));
       }
     }

     return KIOCtlData::getInputBuffer ();
   } // getInputBuffer

   virtual size_t getInputBufferLength ()
   {
     if (true == m_allocInputBuffer && NULL == m_inputBuffer)
     {
       m_inputBufferLength = m_objectOutputStream.size ();
       if (0 != m_inputBufferLength)
       {
         m_inputBuffer = new ByteInputStream::TokenType [m_inputBufferLength];
         if (NULL != m_inputBuffer)
           m_objectOutputStream.toArray (static_cast <ByteInputStream::ArrayType> (m_inputBuffer), static_cast <int> (m_inputBufferLength));
       }
     }

     return KIOCtlData::getInputBufferLength ();
   } // getInputBufferLength

   ObjectInputStream& getObjectInputStream ()
   {
     return m_objectInputStream;
   } // getObjectInputStream

   ObjectOutputStream& getObjectOutputStream ()
   {
     return m_objectOutputStream;
   } // getObjectOutputStream

   ByteInputStream& getByteInputStream ()
   {
     return m_byteInputStream;
   } // getByteInputStream

   ByteOutputStream& getByteOutputStream ()
   {
     return m_byteOutputStream;
   } // getByteOutputStream

   unsigned long getResultInfo () const
   {
     return m_resultInfo;
   } // getResultInfo

   void setResultInfo (unsigned long resultInfo)
   {
     m_resultInfo = resultInfo;
   } // getResultInfo

  protected:
            KIOCtlUserData (const KIOCtlUserData& right);
            KIOCtlUserData& operator= (const KIOCtlUserData& right) { return *this; };

  private:
           
            
            
  //
  // data
  //
  public:
  protected:
   ByteInputStream    m_byteInputStream;
   ByteOutputStream   m_byteOutputStream;
   ObjectInputStream  m_objectInputStream;
   ObjectOutputStream m_objectOutputStream;
   unsigned long      m_resultInfo;
   bool               m_allocInputBuffer;

  private:
}; // KIOCtlUserData

} // namespace kclass {

#endif // _KERNEL_MODE_IOCTL_USER_DATA_H_



