//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     journal.h
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:13:34 2004
//  
// Revision History:
//  
////

#ifndef _KERNEL_MODE_UD_JOURNAL_H_
 #define _KERNEL_MODE_UD_JOURNAL_H_

#if (_USER_MODE_ || _CONSOLE || _WINDOWS)
 #include "tests.h"
 
 #include "commonclasses/ccriticalsection/ccriticalsection.h"
 #include "commonclasses/clocker/clocker.h"
 
 #include "ijournal.h"
 #include "journalsupport.h"
 #include "tests/journal_volume.h"
 #include "tests/safevolume.h"

 #include <kclass/kstreams.h>
 
 using namespace kstream;
 using namespace tests;
#else
 #include <kclass/kbase.h>
 #include <kclass/ksyncobjects.h>

 #include "ijournal.h"
 #include "journalsupport.h"

 #include "journal_volume.h"
 #include "safevolume.h"

 using namespace kclass;
#endif //(_USER_MODE_ || _CONSOLE || _WINDOWS)

class Journal;
//******************************************************************//

class Journal : public IJournal
{
  //
  // type definitions
  //
  public:
   typedef s_ptr<Journal>                 PtrToJournal;
   typedef s_ptr<journal_volume>          PtrToJournalVolume;
   typedef s_ptr<SafeVolume>              PtrToSafeVolume;
   typedef JournalSupport::BlockInfo      BlockInfo;

#if (_USER_MODE_ || _CONSOLE || _WINDOWS)
   typedef CLocker                        KLocker;
#endif   
   
  //
  // methods
  //
  public:
                     Journal (PtrToJournalVolume& journalVolume, PtrToSafeVolume& safeVolume);
   virtual          ~Journal ();
   
           bool      isReady ();
           
           LARGE_INTEGER systemSize () const;
   
           LARGE_INTEGER size () const;
           LARGE_INTEGER freeSize () const;
           
           bool      continueJournal ();
           bool      commit ();
           bool      rollback ();
           
           NTSTATUS  read (void* buffer, ULONG& numberOfBytesToRead, const LARGE_INTEGER& startingOffset, PIRP originalIrp);
           NTSTATUS  write (void* buffer, ULONG& numberOfBytesToWrite, const LARGE_INTEGER& startingOffset, PIRP originalIrp);
   
  protected:
           NTSTATUS  queryBlockInfo (BlockInfo& block);
           
           bool      markMovedSectors (const LARGE_INTEGER& volumeByteOffset, ULONG numberOfBytes);
           bool      unmarkMovedSectors (const LARGE_INTEGER& volumeByteOffset, ULONG numberOfBytes);

           NTSTATUS  queryBlockInfo (BlockInfo& block, unsigned __int64 maskSize, unsigned __int64 startIndex);
           bool      markUsedBlock (unsigned __int64 maskSize, unsigned __int64 startIndex);
           bool      markFreeBlock (unsigned __int64 maskSize, unsigned __int64 startIndex);
           
           void      initWindow ();
           NTSTATUS  readWindow (unsigned char* tableWindow, unsigned __int64 offsetWindowByBits, unsigned __int64 sizeWindowByBits);
           NTSTATUS  writeWindow (unsigned char* tableWindow, unsigned __int64 offsetWindowByBits, unsigned __int64 sizeWindowByBits);
           bool      writePartOfWindow (unsigned __int64 tableOffsetByBits, unsigned __int64 sizeByBits);
           
           NTSTATUS  windowValidation (unsigned __int64 offsetByBits, unsigned __int64 sizeByBits);
           unsigned char* crypt_buffer (unsigned char* buffer, size_t size);

           LARGE_INTEGER& svol_offset_to_jvol_offset (const LARGE_INTEGER& svol_offset, LARGE_INTEGER& result_offset)
           {
             result_offset.QuadPart = m_offsetToJournal.QuadPart + svol_offset.QuadPart;
             return result_offset;
           } // svol_offset_to_jvol_offset

           LARGE_INTEGER svol_offset_to_jvol_offset (const LARGE_INTEGER& svol_offset)
           {
             LARGE_INTEGER result_offset;
             return svol_offset_to_jvol_offset (svol_offset, result_offset);
           } // svol_offset_to_jvol_offset

           bool is_data_aligned (unsigned __int64 value)
           {
             return (value == J_ROUND_TO_ALIGN (value, m_bytesPerSector));
           } // is_data_aligned

           NTSTATUS is_parameters_valid (unsigned __int64 offset, unsigned __int64 size)
           {
             if (
                    false == is_data_aligned (offset)
                 || false == is_data_aligned (size)
                )
               return STATUS_INVALID_PARAMETER;

             return STATUS_SUCCESS;
           } // is_parameters_valid
           
  private:
           bool      commitBlock (PtrToSafeVolume& safeVolume, PtrToJournalVolume& journalVolume, LARGE_INTEGER diskOffset, unsigned char* table, unsigned __int64 tableSize, unsigned __int64 bytesPerSector);
   static  NTSTATUS  queryBlockInfo (BlockInfo& block, unsigned __int64 offsetTableByBits, unsigned char* table, unsigned __int64 tableSize, unsigned __int64 bytesPerSector); // for commit only !!!

   Journal (const Journal& right) {};
   Journal& operator= (const Journal& right) { return *this; };

  private:
  //
  // data
  //
  public:
  protected:
   unsigned __int64   m_systemSize;

   LARGE_INTEGER      m_offsetToJournal;
   unsigned __int64   m_journalSize;

   LARGE_INTEGER      m_offsetToBitsTable;
   unsigned __int64   m_bitsTableSize;     // aligned to sector size

   PtrToJournalVolume m_journalVolume;
   PtrToSafeVolume    m_safeVolume;

   unsigned char*     m_tableWindow;
   unsigned __int64   m_offsetWindowByBits;
   unsigned __int64   m_sizeWindowByBits;

   unsigned __int64   m_bytesPerSector;
   
#if (_USER_MODE_ || _CONSOLE || _WINDOWS)
   mutable CCriticalSection m_sync;
#else
   mutable KMutex     m_sync;
#endif   

  private:
}; // Journal

#endif // _KERNEL_MODE_UD_JOURNAL_H_


