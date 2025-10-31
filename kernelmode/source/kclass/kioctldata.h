//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kioctldata.h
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

#ifndef _KERNEL_MODE_IOCTL_DATA_H_
 #define _KERNEL_MODE_IOCTL_DATA_H_

namespace kclass {

class KIOCtlData;
//******************************************************************//

class KIOCtlData
{
  //
  // type definitions
  //
  public:
  protected:
  private:


  //
  // methods
  //
  public:

   KIOCtlData (void* inputBuffer, size_t inputBufferLength, void* outputBuffer, size_t outputBufferLength, unsigned long ioControlCode)
    : m_inputBuffer (inputBuffer),
      m_inputBufferLength (inputBufferLength), 
      m_outputBuffer (outputBuffer), 
      m_outputBufferLength (outputBufferLength),
      m_ioControlCode (ioControlCode)   
   {

   } // KIOCtlData

   virtual ~KIOCtlData () 
   {
   
   } // ~KIOCtlData

   virtual void* getInputBuffer ()
   {
     return m_inputBuffer;
   } // getInputBuffer

   virtual size_t getInputBufferLength ()
   {
     return m_inputBufferLength;
   } // getInputBufferLength

   virtual void* getOutputBuffer ()
   {
     return m_outputBuffer;
   } // getOutputBuffer

   virtual size_t getOutputBufferLength ()
   {
     return m_outputBufferLength;
   } // getOutputBufferLength

   virtual unsigned long getIOControlCode ()
   {
     return m_ioControlCode;
   } // getIOControlCode

  protected:
            KIOCtlData (const KIOCtlData& right);
            KIOCtlData& operator= (const KIOCtlData& right) { return *this; };
            KIOCtlData () {};
            
  private:
            
           
            
            
  //
  // data
  //
  public:
  protected:
   void*         m_inputBuffer;
   size_t        m_inputBufferLength;
   void*         m_outputBuffer;
   size_t        m_outputBufferLength;
   unsigned long m_ioControlCode;

  private:
}; // KIOCtlData

} // namespace kclass {

#endif // _KERNEL_MODE_IOCTL_DATA_H_



