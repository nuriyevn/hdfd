//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     journal.cpp
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:13:33 2004
//  
// Revision History:
//  
////


#include "journal.h"

//#define _TEST_MODE_

#if (_USER_MODE_ || _CONSOLE || _WINDOWS) 
 using namespace tests; 
#else
 #include <kclass/klogging.h>
 using namespace kclass; 
#endif   

#ifndef _TEST_MODE_
#if (_USER_MODE_ || _CONSOLE || _WINDOWS) 
 #define WINDOW_SIZE_BY_BITS   (512*SIZE_OF_WORD)
#else 
 #define WINDOW_SIZE_BY_BITS   (64*1024*SIZE_OF_WORD)
#endif   
 //#define WINDOW_SIZE_BY_BITS   (1024*SIZE_OF_WORD)
 //#define DATA_SIZE_BY_BITS_THRESHOLD   (WINDOW_SIZE_BY_BITS / 2)
 #define DATA_SIZE_BY_BITS_THRESHOLD   (WINDOW_SIZE_BY_BITS)
#else
 #define WINDOW_SIZE_BY_BITS           (5242880 * SIZE_OF_WORD)
 #define DATA_SIZE_BY_BITS_THRESHOLD   (WINDOW_SIZE_BY_BITS)
#endif // _TEST_MODE_ 

#define CRYPT_JOURNAL_DATA

#define CRYPT_BUFFER(buffer, size)  crypt_buffer (reinterpret_cast <unsigned char*> (buffer), static_cast <size_t> (size))

Journal::Journal (PtrToJournalVolume& journalVolume, PtrToSafeVolume& safeVolume)
 : m_bitsTableSize (0),
   m_journalVolume (journalVolume),
   m_safeVolume (safeVolume),
   m_tableWindow (NULL),
   m_offsetWindowByBits (0),
   m_sizeWindowByBits (WINDOW_SIZE_BY_BITS),
   m_bytesPerSector (512)
{
  bool reset = true;

  m_offsetToBitsTable.QuadPart = 0;
  m_offsetToJournal.QuadPart   = 0;
  
  kassert (true == IsValidSPtr (m_journalVolume));
  kassert (true == IsValidSPtr (m_safeVolume));
  
  if (true == IsValidSPtr (m_safeVolume) && true == IsValidSPtr (m_journalVolume))
  {
    LARGE_INTEGER s_volSize = m_safeVolume->getVolumeSize ();
    LARGE_INTEGER j_volSize = m_journalVolume->getVolumeSize ();

    m_bytesPerSector             = m_journalVolume->getBytesPerSector ();
    m_journalSize                = s_volSize.QuadPart;
    
    kassert (0 != m_bytesPerSector);
    
    m_offsetToJournal.QuadPart   = m_bytesPerSector;

    m_offsetToBitsTable.QuadPart = s_volSize.QuadPart + m_offsetToJournal.QuadPart;
    m_bitsTableSize              = J_ROUND_TO_ALIGN (s_volSize.QuadPart / static_cast <unsigned __int64> (m_safeVolume->getBytesPerSector ()), SIZE_OF_WORD) / SIZE_OF_WORD;

    m_systemSize                 = m_offsetToBitsTable.QuadPart + J_ROUND_TO_ALIGN (m_bitsTableSize, m_bytesPerSector);

    if (m_systemSize <= static_cast <unsigned __int64> (j_volSize.QuadPart))
    {
      reset = false;
      initWindow ();
    }
  }  

  if (true == reset)
  {
    m_offsetToBitsTable.QuadPart = 0;
    m_offsetToJournal.QuadPart   = 0;
    m_bytesPerSector             = 0;
    m_journalSize                = 0;
    m_bitsTableSize              = 0;
  }
} // Journal

Journal::~Journal ()
{
  if (NULL != m_tableWindow)
    ExFreePool (m_tableWindow);
  m_tableWindow = NULL;
  
  m_journalVolume = PtrToJournalVolume (NULL);
  m_safeVolume    = PtrToSafeVolume (NULL);
} // ~Journal

bool Journal::isReady ()
{
  KLocker locker (&m_sync);
  
  bool result = (
                    NULL != m_tableWindow 
                 && true == IsValidSPtr (m_safeVolume) 
                 && true == IsValidSPtr (m_journalVolume) 
                 && 0    != m_bytesPerSector
                 && 0    != m_bitsTableSize
                 && 0    != m_journalSize
               );
  
  return result;
} // isReady

LARGE_INTEGER Journal::systemSize () const
{
  LARGE_INTEGER systemSize;

  systemSize.QuadPart = m_systemSize;

  return systemSize;
} // systemSize

LARGE_INTEGER Journal::size () const
{
  return m_safeVolume->getVolumeSize ();
} // size

LARGE_INTEGER Journal::freeSize () const
{
  return m_safeVolume->getVolumeSize ();
} // freeSize

bool Journal::continueJournal ()
{
  return true;
//DbgPrintMain (("\nJournal::continueJournal (): [0]\n"));
//  KLocker locker (&m_sync);
//  
//  bool result = (STATUS_SUCCESS == readWindow (m_tableWindow, m_offsetWindowByBits, m_sizeWindowByBits));
//  if (false == result)
//  {
//#if (!_USER_MODE_ && !_CONSOLE && !_WINDOWS)
//    if (true == IsValidSPtr (KLogger::Instance ()))
//      KLogger::Instance ()->log (Severe, "continueJournal () ERROR");
//#endif // (!_USER_MODE_ && !_CONSOLE && !_WINDOWS)
//  }
//
//DbgPrintMain (("\nJournal::continueJournal (): [x] => result = %d\n", result));      
//  return result;  
} // continueJournal

#define COMMIT_BLOCK_SIZE  (J_ROUND_TO_ALIGN_BELOW (32*1024, m_bytesPerSector))

bool Journal::commit ()
{
  KLocker locker (&m_sync);

DbgPrintMain (("\nJournal::commit (): [0]\n"));
  bool result = false;
  
  if (   
         true == IsValidSPtr (m_journalVolume) 
      && true == IsValidSPtr (m_safeVolume) 
      && 0 != m_bytesPerSector && 0 != m_bitsTableSize
     )
  {
    LARGE_INTEGER    diskOffset;
    LARGE_INTEGER    offsetToTableArea;
    unsigned __int64 tableSize = m_bitsTableSize;
    ULONG            blockSize = static_cast <ULONG> ((COMMIT_BLOCK_SIZE > tableSize) ? tableSize : COMMIT_BLOCK_SIZE);
    unsigned char*   buffer = new unsigned char [blockSize];
    
    offsetToTableArea.QuadPart = m_offsetToBitsTable.QuadPart;
    diskOffset.QuadPart        = 0;
    
    if (NULL != buffer)
    {
      do
      {
        ULONG resetLength = (tableSize > blockSize) ? blockSize : static_cast <ULONG> (tableSize);
        
        ULONG readLength = static_cast <ULONG> (J_ROUND_TO_ALIGN (resetLength, m_bytesPerSector));
        if (STATUS_SUCCESS == m_journalVolume->read (buffer, readLength, offsetToTableArea, NULL) && J_ROUND_TO_ALIGN (resetLength, m_bytesPerSector) == readLength)
        {
          result = commitBlock (m_safeVolume, m_journalVolume, diskOffset, buffer, resetLength, m_bytesPerSector);
        }  
        else
        {
          result = false;  
        }  
          
        tableSize                  -= readLength;
        offsetToTableArea.QuadPart += readLength;
        diskOffset.QuadPart        += (static_cast <unsigned __int64> (readLength)) * SIZE_OF_WORD * m_bytesPerSector;
      }
      while (0 != tableSize && true == result);  
      
      delete[] buffer;
    } // if (NULL != buffer)
  } // if (...)
  
  if (true == result)
  {
    result = rollback (); // clear journal table !!!
  }
  else
  {
#if (!_USER_MODE_ && !_CONSOLE && !_WINDOWS)  
    if (true == IsValidSPtr (KLogger::Instance ()))
      KLogger::Instance ()->log (Severe, "commit () ERROR");
#endif //(!_USER_MODE_ && !_CONSOLE && !_WINDOWS)      
  }  

DbgPrintMain (("\nJournal::commit (): [x] => result = %d\n", result));    
  return result;
} // commit

#define ROLLBACK_BLOCK_SIZE  (J_ROUND_TO_ALIGN_BELOW (32*1024, m_bytesPerSector))

bool Journal::rollback ()
{
DbgPrintMain (("\nJournal::rollback (): [0]\n"));
  KLocker locker (&m_sync);

#ifdef _DEBUG
#if (!_USER_MODE_ && !_CONSOLE && !_WINDOWS)  
  char  buf [512];
  
  if (true == IsValidSPtr (KLogger::Instance ()))
  {
    sprintf (
        buf, 
        "rollback (): sector = %d, table = %d, offset = %08x%08x, block = %d", 
        (ULONG) m_bytesPerSector, 
        (ULONG) m_bitsTableSize,
        m_offsetToBitsTable.HighPart, m_offsetToBitsTable.LowPart,
        static_cast <ULONG> ((ROLLBACK_BLOCK_SIZE > m_bitsTableSize) ? m_bitsTableSize : ROLLBACK_BLOCK_SIZE)
    );
    KLogger::Instance ()->log (Severe, buf);
  }
#endif // (!_USER_MODE_ && !_CONSOLE && !_WINDOWS)
#endif // _DEBUG

  bool result = false;
  if (true == IsValidSPtr (m_journalVolume) && 0 != m_bytesPerSector && 0 != m_bitsTableSize)
  {
    LARGE_INTEGER    offsetToTableArea;
    unsigned __int64 tableSize = J_ROUND_TO_ALIGN (m_bitsTableSize, m_bytesPerSector);
    ULONG            blockSize = static_cast <ULONG> ((ROLLBACK_BLOCK_SIZE > tableSize) ? tableSize : ROLLBACK_BLOCK_SIZE);
    unsigned char*   buffer    = new unsigned char [blockSize];
    
    offsetToTableArea.QuadPart = m_offsetToBitsTable.QuadPart;
    
    if (NULL != buffer)
    {
      memset (buffer, 0, blockSize);
      do
      {
        ULONG resetLength = (tableSize > blockSize) ? blockSize : static_cast <ULONG> (tableSize);
        
        ULONG writeLength = resetLength;
        if (STATUS_SUCCESS == m_journalVolume->write (buffer, writeLength, offsetToTableArea, NULL) && resetLength == writeLength)
          result = true;
        else
          result = false;  

//#ifdef _DEBUG
//#if (!_USER_MODE_ && !_CONSOLE && !_WINDOWS)  
//        if (true == IsValidSPtr (KLogger::Instance ()))
//        {
//          sprintf (
//              buf,
//              "rollback (): result = %d, reset = %d, write = %d, block = %d",
//              result,
//              (ULONG) resetLength,
//              writeLength,
//              blockSize
//          );
//          KLogger::Instance ()->log (Severe, buf);
//        }
//#endif // (!_USER_MODE_ && !_CONSOLE && !_WINDOWS)
//#endif // _DEBUG
      
        tableSize                  -= writeLength;
        offsetToTableArea.QuadPart += writeLength;
      }
      while (0 != tableSize && true == result);
      
      delete[] buffer;
      
      if (true == result)
        result = continueJournal ();
    } // if (NULL != buffer)
  } // if (true == IsValidSPtr (m_journalVolume) && 0 != m_bytesPerSector && 0 != m_bitsTableSize)
  
  if (false == result)
  {
#if (!_USER_MODE_ && !_CONSOLE && !_WINDOWS)  
    if (true == IsValidSPtr (KLogger::Instance ()))
      KLogger::Instance ()->log (Severe, "rollback () ERROR");
#endif //(!_USER_MODE_ && !_CONSOLE && !_WINDOWS)      
  }    
  
DbgPrintMain (("\nJournal::rollback (): [x] => result = %d\n", result));
  return result;
} // rollback

NTSTATUS  Journal::read (void* buffer, ULONG& numberOfBytesToRead, const LARGE_INTEGER& startingOffset, PIRP originalIrp)
{
  kassert (PASSIVE_LEVEL >= KeGetCurrentIrql());
  kassert (STATUS_INVALID_PARAMETER != is_parameters_valid (startingOffset.QuadPart, numberOfBytesToRead));

  if (STATUS_INVALID_PARAMETER == is_parameters_valid (startingOffset.QuadPart, numberOfBytesToRead))
    return STATUS_INVALID_PARAMETER;
  
  KLocker locker (&m_sync);

  BlockInfo          block;
  ULONG              size;
  NTSTATUS           status     = STATUS_INSUFFICIENT_RESOURCES;
  ULONG              readedSize = 0;
  unsigned char*     buf        = static_cast <unsigned char*> (buffer);
  LARGE_INTEGER      jvol_offset;
  
  
  block.m_presentInJournal    = false;
  block.m_diskOffset.QuadPart = startingOffset.QuadPart;
  block.m_size                = numberOfBytesToRead;
  
  do
  {
    status = queryBlockInfo (block);
    if (STATUS_SUCCESS == status)
    {
      if (false == block.m_presentInJournal)
      {
        size   = block.m_size;
        status = m_safeVolume->read (buf, size, block.m_diskOffset, originalIrp);
      }
      else
      {
        size   = block.m_size;
        status = m_journalVolume->read (buf, size, svol_offset_to_jvol_offset (block.m_diskOffset, jvol_offset), originalIrp);
        if (STATUS_SUCCESS == status)
          CRYPT_BUFFER (buf, size);
      }
      
      if (STATUS_SUCCESS == status)
      {
        readedSize += size;
        if (size != block.m_size)
          break;
        buf                         += size; 
        block.m_diskOffset.QuadPart += size;
        block.m_size                 = (numberOfBytesToRead - readedSize);
      } // if (STATUS_SUCCESS == status)
    } // if (STATUS_SUCCESS == status)
  }
  while (STATUS_SUCCESS == status && readedSize < numberOfBytesToRead);
  
  numberOfBytesToRead = readedSize;
  
  return status;    
} // read

NTSTATUS  Journal::write (void* buffer, ULONG& numberOfBytesToWrite, const LARGE_INTEGER& startingOffset, PIRP originalIrp)
{
  kassert (PASSIVE_LEVEL >= KeGetCurrentIrql());
  kassert (STATUS_INVALID_PARAMETER != is_parameters_valid (startingOffset.QuadPart, numberOfBytesToWrite));

  if (STATUS_INVALID_PARAMETER == is_parameters_valid (startingOffset.QuadPart, numberOfBytesToWrite))
    return STATUS_INVALID_PARAMETER;

  KLocker locker (&m_sync);
  
  NTSTATUS status = m_journalVolume->write (CRYPT_BUFFER (buffer, numberOfBytesToWrite), numberOfBytesToWrite, svol_offset_to_jvol_offset (startingOffset), originalIrp);
  if (STATUS_SUCCESS == status)
  {
    if (false == markMovedSectors (startingOffset, numberOfBytesToWrite))
    {
      status = STATUS_INSUFFICIENT_RESOURCES;
      numberOfBytesToWrite = 0;
    }
  } // if (STATUS_SUCCESS == j_status)
  
  return status;
} // write

//
// protected methods not sync
//
           
NTSTATUS Journal::queryBlockInfo (BlockInfo& block)
{
  unsigned __int64 startIndex = block.m_diskOffset.QuadPart;
  unsigned __int64 maskSize   = block.m_size;
  
  kassert ((startIndex + maskSize) <= m_journalSize);
  if ((startIndex + maskSize) <= m_journalSize)
  {
    startIndex = startIndex / m_bytesPerSector;
    maskSize   = maskSize   / m_bytesPerSector; 

    return queryBlockInfo (block, maskSize, startIndex);
  }
  
  return STATUS_INVALID_PARAMETER;
  
} // queryBlockInfo

bool Journal::markMovedSectors (const LARGE_INTEGER& volumeByteOffset, ULONG numberOfBytes)
{
//DbgPrintMain (("\nJournal::markMovedSectors (): [0] offset = %I64d, bytes = %u\n", volumeByteOffset.QuadPart, numberOfBytes));
  unsigned __int64 startIndex = volumeByteOffset.QuadPart;
  unsigned __int64 maskSize   = numberOfBytes;
  
  kassert ((startIndex + maskSize) <= m_journalSize);
  if ((startIndex + maskSize) <= m_journalSize)
  {
    startIndex = startIndex / m_bytesPerSector;
    maskSize   = maskSize   / m_bytesPerSector; 
//DbgPrintMain (("\nJournal::markMovedSectors (): [x] startIndex = %I64d, maskSize = %I64d\n", startIndex, maskSize));
    return markUsedBlock (maskSize, startIndex);
  }
  
  return false;
} // markMovedSectors

bool Journal::unmarkMovedSectors (const LARGE_INTEGER& volumeByteOffset, ULONG numberOfBytes)
{
//DbgPrintMain (("\nJournal::unmarkMovedSectors (): [0]\n"));
  unsigned __int64 startIndex = volumeByteOffset.QuadPart;
  unsigned __int64 maskSize   = numberOfBytes;
  
  kassert ((startIndex + maskSize) <= m_journalSize);
  if ((startIndex + maskSize) <= m_journalSize)
  {  
    startIndex = startIndex / m_bytesPerSector;
    maskSize   = maskSize   / m_bytesPerSector;
//DbgPrintMain (("\nJournal::unmarkMovedSectors (): [x] startIndex = %I64d, maskSize = %I64d\n", startIndex, maskSize));
    return markFreeBlock (maskSize, startIndex);
  }
  
  return false;
} // markUsedBlock

NTSTATUS Journal::queryBlockInfo (BlockInfo& block, unsigned __int64 maskSize, unsigned __int64 startIndex)
{
  NTSTATUS status = STATUS_INSUFFICIENT_RESOURCES;
  
  kassert (true == IsValidSPtr (m_journalVolume));
  if (false == IsValidSPtr (m_journalVolume))
    return status;
    
  kassert (NULL != m_tableWindow);
  if (NULL == m_tableWindow)
    return status;  
    
  if (STATUS_SUCCESS == (status = windowValidation (startIndex, maskSize)))
    status = JournalSupport::queryBlockInfo (block, maskSize, startIndex - m_offsetWindowByBits, m_tableWindow, (m_sizeWindowByBits / SIZE_OF_WORD), m_bytesPerSector);
  
  return status;    
} // queryBlockInfo

bool Journal::markUsedBlock (unsigned __int64 maskSize, unsigned __int64 startIndex)
{
  kassert (true == IsValidSPtr (m_journalVolume));
  if (false == IsValidSPtr (m_journalVolume))
    return false;
    
  kassert (NULL != m_tableWindow);
  if (NULL == m_tableWindow)
    return false;
  
  if (STATUS_SUCCESS != windowValidation (startIndex, maskSize))
    return false;

//DbgPrint ("\nJournal::markUsedBlock (): offs = %I64d, size = %I64d, start = %I64d (%I64d), maskSize = %I64d\n", m_offsetWindowByBits, m_sizeWindowByBits, startIndex, startIndex - m_offsetWindowByBits, maskSize);    
  JournalSupport::markUsedBlock (m_tableWindow, maskSize, startIndex - m_offsetWindowByBits);
  
  return writePartOfWindow (startIndex, maskSize);
} // markUsedBlock

bool Journal::markFreeBlock (unsigned __int64 maskSize, unsigned __int64 startIndex)
{
  kassert (true == IsValidSPtr (m_journalVolume));
  if (false == IsValidSPtr (m_journalVolume))
    return false;
    
  kassert (NULL != m_tableWindow);
  if (NULL == m_tableWindow)
    return false;
    
  if (STATUS_SUCCESS != windowValidation (startIndex, maskSize))
    return false;
    
  JournalSupport::markFreeBlock (m_tableWindow, maskSize, startIndex - m_offsetWindowByBits);
  
  return writePartOfWindow (startIndex, maskSize);
} // markFreeBlock

void Journal::initWindow ()
{
  if (0 != m_bytesPerSector)
  {
    m_offsetWindowByBits = 0;
    m_sizeWindowByBits   = 0; // m_bitsTableSize > (WINDOW_SIZE_BY_BITS / SIZE_OF_WORD) ? WINDOW_SIZE_BY_BITS : (m_bitsTableSize * SIZE_OF_WORD);
    m_tableWindow        = static_cast <unsigned char*> (::ExAllocatePool (NonPagedPoolCacheAligned, WINDOW_SIZE_BY_BITS / SIZE_OF_WORD)); // static_cast <size_t> (m_sizeWindowByBits / SIZE_OF_WORD
    kassert (NULL != m_tableWindow);
    if (NULL != m_tableWindow)
      memset (m_tableWindow, 0, WINDOW_SIZE_BY_BITS / SIZE_OF_WORD); // static_cast <size_t> (m_sizeWindowByBits / SIZE_OF_WORD)
//    else
//      m_sizeWindowByBits = 0;  
  }
} // initWindow

NTSTATUS Journal::readWindow (unsigned char* tableWindow, unsigned __int64 offsetWindowByBits, unsigned __int64 sizeWindowByBits)
{
  NTSTATUS status = STATUS_INSUFFICIENT_RESOURCES;
  
  if (true == IsValidSPtr (m_journalVolume) && 0 != m_bytesPerSector && 0 != sizeWindowByBits && NULL != tableWindow)
  { 
    LARGE_INTEGER offset;
    ULONG         length;
    
    offset.QuadPart = m_offsetToBitsTable.QuadPart + offsetWindowByBits / SIZE_OF_WORD;
    length          = static_cast <ULONG> (J_ROUND_TO_ALIGN (sizeWindowByBits / SIZE_OF_WORD, m_bytesPerSector));
    if (STATUS_SUCCESS == (status = m_journalVolume->read (tableWindow, length, offset, NULL)))
      status = (J_ROUND_TO_ALIGN ((sizeWindowByBits / SIZE_OF_WORD), m_bytesPerSector) == length) ? STATUS_SUCCESS : STATUS_INSUFFICIENT_RESOURCES;
  }
  
  return status;
} // readWindow

NTSTATUS Journal::writeWindow (unsigned char* tableWindow, unsigned __int64 offsetWindowByBits, unsigned __int64 sizeWindowByBits)
{
  NTSTATUS status = STATUS_INSUFFICIENT_RESOURCES;
  
  if (true == IsValidSPtr (m_journalVolume) && 0 != m_bytesPerSector && 0 != sizeWindowByBits && NULL != tableWindow)
  { 
    LARGE_INTEGER offset;
    ULONG         length;
    
    offset.QuadPart = J_ROUND_TO_ALIGN_BELOW (m_offsetToBitsTable.QuadPart + offsetWindowByBits / SIZE_OF_WORD, m_bytesPerSector);
    length          = static_cast <ULONG> (J_ROUND_TO_ALIGN (sizeWindowByBits / SIZE_OF_WORD, m_bytesPerSector));
    if (STATUS_SUCCESS == (status = m_journalVolume->write (tableWindow, length, offset, NULL)))
      status = (J_ROUND_TO_ALIGN (sizeWindowByBits / SIZE_OF_WORD, m_bytesPerSector) == length) ? STATUS_SUCCESS : STATUS_INSUFFICIENT_RESOURCES;
  }
  
  return status;
} // writeWindow

bool Journal::writePartOfWindow (unsigned __int64 tableOffsetByBits, unsigned __int64 sizeByBits)
{
#ifndef _TEST_MODE_
  return (STATUS_SUCCESS == writeWindow (m_tableWindow, m_offsetWindowByBits, m_sizeWindowByBits));
//  
////DbgPrintMain (("\nJournal::writePartOfWindow (): [0]\n"));
//  LARGE_INTEGER diskOffset;
//  
//  diskOffset.QuadPart = tableOffsetByBits;
//  diskOffset.QuadPart = diskOffset.QuadPart/(SIZE_OF_WORD);                              // offset to start byte
//  diskOffset.QuadPart = J_ROUND_TO_ALIGN_BELOW (diskOffset.QuadPart, m_bytesPerSector);  // offset to start byte align to sector size
//  diskOffset.QuadPart = diskOffset.QuadPart + m_offsetToBitsTable.QuadPart;
//
//  tableOffsetByBits -= m_offsetWindowByBits;
//  tableOffsetByBits  = tableOffsetByBits/(SIZE_OF_WORD);                                 // offset to start byte
//  tableOffsetByBits  = J_ROUND_TO_ALIGN_BELOW (tableOffsetByBits, m_bytesPerSector);     // offset to start byte align to sector size
//  
//  sizeByBits = 1 + sizeByBits/(SIZE_OF_WORD);
//  sizeByBits = J_ROUND_TO_ALIGN (sizeByBits, m_bytesPerSector);
//
////DbgPrintMain (("\nJournal::saveTable (): [1] offset = %I64d, size = %I64d\n", offset, size));
//  
//  bool          result    = false;
//  ULONG         writeSize = static_cast <ULONG> (sizeByBits);
//  
//  if (STATUS_SUCCESS == m_journalVolume->write (m_tableWindow + tableOffsetByBits, writeSize, diskOffset, NULL))
//    result = (writeSize == sizeByBits);
////DbgPrintMain (("\nJournal::saveTable (): [x] => writeSize = %08x\n", writeSize));    
//
//  return result;  
#else
  return true;
#endif // _TEST_MODE_  
} // writePartOfWindow

NTSTATUS Journal::windowValidation (unsigned __int64 offsetByBits, unsigned __int64 sizeByBits)
{
  NTSTATUS status = STATUS_INSUFFICIENT_RESOURCES;
  
  if (
         offsetByBits < m_offsetWindowByBits 
      || (offsetByBits + sizeByBits) > (m_offsetWindowByBits + m_sizeWindowByBits)
     )
  {
    if (sizeByBits <= DATA_SIZE_BY_BITS_THRESHOLD)
    {
      unsigned __int64 newOffset     = J_ROUND_TO_ALIGN_BELOW (offsetByBits / SIZE_OF_WORD, m_bytesPerSector) * SIZE_OF_WORD;
      unsigned __int64 newSizeByBits = (m_bitsTableSize - newOffset / SIZE_OF_WORD) > (WINDOW_SIZE_BY_BITS / SIZE_OF_WORD) ? WINDOW_SIZE_BY_BITS : ((m_bitsTableSize - newOffset / SIZE_OF_WORD) * SIZE_OF_WORD);
      
      memset (m_tableWindow, 0, WINDOW_SIZE_BY_BITS / SIZE_OF_WORD);
      if (STATUS_SUCCESS == (status = readWindow (m_tableWindow, newOffset, newSizeByBits)))
      {
        m_offsetWindowByBits = newOffset;
        m_sizeWindowByBits   = newSizeByBits;
      }
      else
      {
        m_offsetWindowByBits = 0;
        m_sizeWindowByBits   = 0;
      }
      
//      unsigned char*   tableWindow   = static_cast <unsigned char*> (::ExAllocatePool (NonPagedPoolCacheAligned, static_cast <size_t> (J_ROUND_TO_ALIGN ((newSizeByBits / SIZE_OF_WORD), m_bytesPerSector))));
////DbgPrint ("\nJournal::windowValidation (): offs = %I64d, size = %I64d, new_offs = %I64d, new_size = %I64d\n", m_offsetWindowByBits, m_sizeWindowByBits, newOffset, newSizeByBits);
//      if (NULL != tableWindow)
//      {
//        if (STATUS_SUCCESS == (status = readWindow (tableWindow, newOffset, newSizeByBits)))
//        {
//          ExFreePool (m_tableWindow);
//          m_offsetWindowByBits = newOffset;
//          m_sizeWindowByBits   = newSizeByBits;
//          m_tableWindow        = tableWindow;
//        }
//        else
//        {
//          ExFreePool (tableWindow);
//        }
//      }
    }
  }   
  else
  {
    status = STATUS_SUCCESS;
  }
  
  return status;
} // windowValidation


//
// private methods
//

bool Journal::commitBlock (PtrToSafeVolume& safeVolume, PtrToJournalVolume& journalVolume, LARGE_INTEGER diskOffset, unsigned char* table, unsigned __int64 tableSize, unsigned __int64 bytesPerSector)
{
  bool             result    = false;
  BlockInfo        block;
  ULONG            blockSize = 64*1024;
  unsigned char*   buffer    = new unsigned char [blockSize];
  unsigned __int64 diskSize  = tableSize * SIZE_OF_WORD * bytesPerSector;
  unsigned __int64 offsetTableByBits = J_ROUND_TO_ALIGN_BELOW  (diskOffset.QuadPart, bytesPerSector) / bytesPerSector;
  LARGE_INTEGER    jvol_offset;
  
  if (NULL != buffer)
  {
    do
    {
      ULONG commitSize = static_cast <ULONG> ((diskSize > blockSize) ? blockSize : diskSize);
      
      block.m_presentInJournal    = false;
      block.m_diskOffset.QuadPart = diskOffset.QuadPart;
      block.m_size                = commitSize;
      
      if (STATUS_SUCCESS != queryBlockInfo (block, offsetTableByBits, table, tableSize, bytesPerSector))
      {
        result = false;
      }
      else
      {
        result = true;
        if (true == block.m_presentInJournal)
        {
          ULONG ioLength = block.m_size;
          
          if (STATUS_SUCCESS == journalVolume->read (buffer, ioLength, svol_offset_to_jvol_offset (block.m_diskOffset, jvol_offset), NULL) && block.m_size == ioLength)
          {
            if (STATUS_SUCCESS != safeVolume->write (CRYPT_BUFFER (buffer, ioLength), ioLength, block.m_diskOffset, NULL) && block.m_size == ioLength)
              result = false;
          }  
          else
          {
            result = false;  
          }  
        }
      }  
      
      diskSize            -= block.m_size;
      diskOffset.QuadPart += block.m_size;
    }
    while (0 != diskSize && true == result);
    
    delete[] buffer;
  }
  
  return result;
} // commitBlock

NTSTATUS Journal::queryBlockInfo (BlockInfo& block, unsigned __int64 offsetTableByBits, unsigned char* table, unsigned __int64 tableSize, unsigned __int64 bytesPerSector)
{
  unsigned __int64 startIndex    = J_ROUND_TO_ALIGN_BELOW (block.m_diskOffset.QuadPart, bytesPerSector);
  unsigned __int64 maskSize      = J_ROUND_TO_ALIGN (block.m_size, bytesPerSector);
  unsigned __int64 bitsTableSize = tableSize * SIZE_OF_WORD;
  
  startIndex = (startIndex / bytesPerSector) - offsetTableByBits;
  maskSize   = maskSize / bytesPerSector; 

  kassert ((startIndex + maskSize) <= bitsTableSize);
  if ((startIndex + maskSize) <= bitsTableSize)
    return JournalSupport::queryBlockInfo (block, maskSize, startIndex, table, tableSize, bytesPerSector);
  
  return STATUS_INVALID_PARAMETER;
} // queryBlockInfo

unsigned char* Journal::crypt_buffer (unsigned char* buffer, size_t size)
{
#ifdef CRYPT_JOURNAL_DATA
    for (size_t i = 0; i < size; ++i)
    {
        buffer [i] ^= 0x55;
    }
#endif // CRYPT_JOURNAL_DATA
    
    return buffer;
} // crypt_buffer