//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kioctlkerneldata.h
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

#ifndef _KERNEL_MODE_IOCTL_KERNEL_DATA_H_
 #define _KERNEL_MODE_IOCTL_KERNEL_DATA_H_

#include "kbase.h"
#include "kioctldata.h"
#include "kstreams.h"

using namespace kstream;

namespace kclass {

class KIOCtlKernelData;
//******************************************************************//

class KIOCtlKernelData : public KIOCtlData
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

   KIOCtlKernelData (void* inputBuffer, size_t inputBufferLength, void* outputBuffer, size_t outputBufferLength, unsigned long ioControlCode, PIRP irp)
    : KIOCtlData (inputBuffer, inputBufferLength, outputBuffer, outputBufferLength, ioControlCode),
      m_irp (irp),
      m_byteInputStream (static_cast <ByteInputStream::ArrayType> (inputBuffer), static_cast <int> (inputBufferLength)),
      m_byteOutputStream (static_cast <ByteOutputStream::ArrayType> (outputBuffer), static_cast <int> (outputBufferLength)),
      m_objectInputStream (m_byteInputStream),
      m_objectOutputStream (m_byteOutputStream)
   {

   } // KIOCtlKernelData

   virtual ~KIOCtlKernelData () 
   {
   
   } // ~KIOCtlKernelData

   PIRP getIrp ()
   {
     return m_irp;
   } // getIrp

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

  protected:
            KIOCtlKernelData (const KIOCtlKernelData& right);
            KIOCtlKernelData& operator= (const KIOCtlKernelData& right) { return *this; };

  private:
           
            
            
  //
  // data
  //
  public:
  protected:
   PIRP               m_irp;
   ByteInputStream    m_byteInputStream;
   ByteOutputStream   m_byteOutputStream;
   ObjectInputStream  m_objectInputStream;
   ObjectOutputStream m_objectOutputStream;

  private:
}; // KIOCtlKernelData

} // namespace kclass {

#endif // _KERNEL_MODE_IOCTL_KERNEL_DATA_H_



