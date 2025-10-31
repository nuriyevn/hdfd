//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     journalsupport.h
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:13:35 2004
//  
// Revision History:
//  
////

#ifndef _KERNEL_MODE_JOURNAL_SUPPORT_H_
 #define _KERNEL_MODE_JOURNAL_SUPPORT_H_

#if (_USER_MODE_ || _CONSOLE || _WINDOWS)
 #include "tests.h"
 
 using namespace tests;
#else
 #include <kclass/kbase.h>

 using namespace kclass;
#endif //(_USER_MODE_ || _CONSOLE || _WINDOWS)

class JournalSupport;
//******************************************************************//

class JournalSupport
{
  //
  // type definitions
  //
  public:
  #define SIZE_OF_WORD          8
  #define VALUE_OF_WORD         0xff
  #define MASK_OF_WORD          0x80

  // type = size_t
  #define J_ROUND_TO_ALIGN_BELOW(size, align)    \
         ((size) & ~(align - 1))
         
  #define J_ROUND_TO_ALIGN(size, align)    \
         (((size) + align - 1) & ~(align - 1))

  #define J_ROUND_TO_ALIGN_ABOVE(size, align)    \
         (((size) + align) & ~(align - 1))

   struct BlockInfo
   {
     BlockInfo ()
       : m_size (0),
         m_presentInJournal (false)
     {
       m_diskOffset.QuadPart = 0;
     } // BlockInfo
     
     LARGE_INTEGER   m_diskOffset;
     ULONG           m_size;
     bool            m_presentInJournal;
   }; // BlockInfo

  protected:
  private:


  //
  // methods
  //
  public:
   static  NTSTATUS  queryBlockInfo (BlockInfo& block, unsigned __int64 maskSize, unsigned __int64 startIndex, unsigned char* table, unsigned __int64 tableSize, unsigned __int64 bytesPerSector);
   static  unsigned __int64 getBlockSize (unsigned char* maskArray, unsigned __int64 maskSize, unsigned __int64 startIndex, bool& presentInJournal);
   static  void      markUsedBlock (unsigned char* maskArray, unsigned __int64 maskSize, unsigned __int64 startIndex);
   static  void      markFreeBlock (unsigned char* maskArray, unsigned __int64 maskSize, unsigned __int64 startIndex);

  protected:
  private:
            JournalSupport () {};
           ~JournalSupport () {};
            JournalSupport (const JournalSupport& right);
            JournalSupport& operator= (const JournalSupport& /*right*/) { return *this; };
            
  //
  // data
  //
  public:
  protected:
  private:
}; // JournalSupport


#endif // _KERNEL_MODE_JOURNAL_SUPPORT_H_



