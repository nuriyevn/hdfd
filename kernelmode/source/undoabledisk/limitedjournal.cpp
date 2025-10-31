//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     limitedjournal.cpp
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


#include "limitedjournal.h"

#if (_USER_MODE_ || _CONSOLE || _WINDOWS) 
 using namespace tests; 
#else
 #include <kclass/klogging.h>
 using namespace kclass; 
#endif   

#define WINDOW_SIZE_BY_BITS         (64*1024*SIZE_OF_WORD)
#define DATA_SIZE_BY_BITS_THRESHOLD (WINDOW_SIZE_BY_BITS) //  / 2

#define SIZE_OF_ADDRESS_WORD        (sizeof (ULONG))
#define SIZE_OF_CLUSTER_BY_SECTORS  (SIZE_OF_ADDRESS_WORD * SIZE_OF_WORD)

LimitedJournal::LimitedJournal (PtrToJournalVolume& journalVolume, PtrToSafeVolume& safeVolume, unsigned __int64 systemSize)
 : 
#if (!_USER_MODE_ && !_CONSOLE && !_WINDOWS) 
   m_logger (KLogger::Instance ()),
#endif   
   m_systemSize (0),
   m_journalVolume (journalVolume),
   m_safeVolume (safeVolume),
   m_bytesPerSector (512),
   m_bitsTableSize (0),
   m_addrTableSize (0),
   m_clusterSize (0),
   m_journalSize (0),
   m_tableWindow (NULL),
   m_offsetWindowByBits (0),
   m_sizeWindowByBits (0),
   m_addrWindow (NULL),
   m_offsetAddrWindowByCluster (0),
   m_sizeAddrWindowByCluster (0),
   m_indexOfFreeCluster (0),
   m_controlAreaSize (0)
{
  bool reset = true;

  m_safeVolumeSize.QuadPart      = 0;
  m_offsetToControlArea.QuadPart = 0;
  m_offsetToJournal.QuadPart     = 0;
  m_offsetToBitsTable.QuadPart   = 0;
  m_offsetToAddrTable.QuadPart   = 0;

  kassert (true == IsValidSPtr (m_journalVolume));
  kassert (true == IsValidSPtr (m_safeVolume));
  
  if (
         true == IsValidSPtr (m_safeVolume) 
      && true == IsValidSPtr (m_journalVolume)
     )
  {
    LARGE_INTEGER s_volSize = m_safeVolume->getVolumeSize ();
    LARGE_INTEGER j_volSize = m_journalVolume->getVolumeSize ();
    
    m_safeVolumeSize = s_volSize;

    m_bytesPerSector    = m_journalVolume->getBytesPerSector ();
    kassert (0 != m_bytesPerSector);  

    m_clusterSize       = SIZE_OF_CLUSTER_BY_SECTORS * static_cast <unsigned __int64> (m_safeVolume->getBytesPerSector ());
    //m_bitsTableSize     = s_volSize.QuadPart / (m_safeVolume->getBytesPerSector () * SIZE_OF_WORD);
    m_bitsTableSize     = J_ROUND_TO_ALIGN ((J_ROUND_TO_ALIGN (s_volSize.QuadPart / static_cast <unsigned __int64> (m_safeVolume->getBytesPerSector ()), static_cast <unsigned __int64> (SIZE_OF_WORD)) / static_cast <unsigned __int64> (SIZE_OF_WORD)), static_cast <unsigned __int64> (SIZE_OF_ADDRESS_WORD));
    m_addrTableSize     = m_bitsTableSize;
    m_controlAreaSize   = m_bytesPerSector;

    if ((m_controlAreaSize + m_bitsTableSize + m_addrTableSize + m_clusterSize) <= systemSize)
    {
      m_journalSize                  = J_ROUND_TO_ALIGN_BELOW ((systemSize - m_bitsTableSize - m_addrTableSize - m_controlAreaSize), m_clusterSize);
      m_systemSize                   = (
                                          J_ROUND_TO_ALIGN (m_controlAreaSize, m_bytesPerSector)
                                        + J_ROUND_TO_ALIGN (m_journalSize, m_bytesPerSector) 
                                        + J_ROUND_TO_ALIGN (m_bitsTableSize, m_bytesPerSector) 
                                        + J_ROUND_TO_ALIGN (m_addrTableSize, m_bytesPerSector)
                                       );

      m_offsetToControlArea.QuadPart = 0;
      m_offsetToJournal.QuadPart     = J_ROUND_TO_ALIGN (m_controlAreaSize, m_bytesPerSector);
      m_offsetToBitsTable.QuadPart   = (
                                          m_offsetToJournal.QuadPart
                                        + J_ROUND_TO_ALIGN (m_journalSize, m_bytesPerSector) 
                                       );
      m_offsetToAddrTable.QuadPart   = (
                                          m_offsetToBitsTable.QuadPart 
                                        + J_ROUND_TO_ALIGN (m_bitsTableSize, m_bytesPerSector)
                                       );
      
      if (m_systemSize <= static_cast <unsigned __int64> (j_volSize.QuadPart))
      {
        initTableWindow ();
        initAddrWindow ();
        reset = false;
#if (!_USER_MODE_ && !_CONSOLE && !_WINDOWS)        
        if (true == IsValidSPtr (m_logger))
        {
          char buf [256];
        
          sprintf (buf, "LimitedJournal (): journal size = %I64u", m_journalSize);
          m_logger->log (Severe, buf);
        
          sprintf (buf, "LimitedJournal (): bits table size = %I64u", m_bitsTableSize);
          m_logger->log (Severe, buf);
        
          sprintf (buf, "LimitedJournal (): address table size = %I64u", m_addrTableSize);
          m_logger->log (Severe, buf);
        } // if (true == IsValidSPtr (m_logger))
#endif // (!_USER_MODE_ && !_CONSOLE && !_WINDOWS)
      } // if (m_systemSize <= j_volSize.QuadPart)
    } // if ((m_controlAreaSize + m_bitsTableSize + m_addrTableSize + m_clusterSize) <= systemSize)
  } // if (...)

  if (true == reset)
  {
    m_systemSize      = 0;
    m_bytesPerSector  = 0;
    m_controlAreaSize = 0;
    m_clusterSize     = 0;
    m_bitsTableSize   = 0;
    m_addrTableSize   = 0;
  } // if (true == reset)
} // Journal

LimitedJournal::~LimitedJournal ()
{
  if (NULL != m_tableWindow)
    ExFreePool (m_tableWindow);
  m_tableWindow = NULL;

  if (NULL != m_addrWindow)
    ExFreePool (m_addrWindow);
  m_addrWindow = NULL; 

  m_journalVolume = PtrToJournalVolume (NULL);
  m_safeVolume    = PtrToSafeVolume (NULL);
} // ~LimitedJournal

bool LimitedJournal::isReady ()
{
  WriteLocker locker (&m_sync);
  
  bool result = (
                    NULL != m_tableWindow 
                 && NULL != m_addrWindow
                 && true == IsValidSPtr (m_safeVolume) 
                 && true == IsValidSPtr (m_journalVolume) 
                 && 0 != m_bytesPerSector
                 && 0 != m_systemSize
                 && 0 != m_controlAreaSize
                 && 0 != m_clusterSize
                 && 0 != m_bitsTableSize
                 && 0 != m_addrTableSize
                );
  
  return result;
} // isReady

LARGE_INTEGER LimitedJournal::systemSize () const
{
  LARGE_INTEGER systemSize;

  systemSize.QuadPart = m_systemSize;

  return systemSize;
} // systemSize

LARGE_INTEGER LimitedJournal::size () const
{
  LARGE_INTEGER systemSize;
  systemSize.QuadPart = m_journalSize;
  return systemSize;
} // size

LARGE_INTEGER LimitedJournal::freeSize () const
{
  LARGE_INTEGER systemSize;
  systemSize.QuadPart = m_journalSize - m_indexOfFreeCluster * m_clusterSize;
  return systemSize;
} // freeSize

bool LimitedJournal::continueJournal ()
{
  kassert (PASSIVE_LEVEL >= KeGetCurrentIrql());
  
  return continueJournal (true);
} // continueJournal

bool LimitedJournal::commit ()
{
  kassert (PASSIVE_LEVEL >= KeGetCurrentIrql());
  
  WriteLocker locker (&m_sync);

DbgPrintMain (("\nLimitedJournal::commit (): [0]\n"));
  bool result = false;
  
  if (   
         true == IsValidSPtr (m_journalVolume) 
      && true == IsValidSPtr (m_safeVolume) 
      && 0 != m_bytesPerSector 
      && 0 != m_bitsTableSize
      && true == continueJournal (false)
     )
  {
    BlockInfo          block;
    ULONG              size;
    NTSTATUS           status     = STATUS_INSUFFICIENT_RESOURCES;
    unsigned char*     buf        = new unsigned char [SIZE_OF_CLUSTER_BY_SECTORS * static_cast <size_t> (m_bytesPerSector)];
    
    if (NULL != buf)
    {
      block.m_presentInJournal    = false;
      block.m_diskOffset.QuadPart = 0;
      block.m_size                = SIZE_OF_CLUSTER_BY_SECTORS * static_cast <size_t> (m_bytesPerSector);

      do
      {
        BlockInfo resultBlock = block;
        status = queryReadBlockInfo (resultBlock);
        if (STATUS_SUCCESS == status)
        {
//DbgPrintMain (("\nLimitedJournal::commit (): [2] offset = %I64d, size = %u, inJournal = %u\n", block.m_diskOffset.QuadPart, resultBlock.m_size, resultBlock.m_presentInJournal));
          block.m_size = resultBlock.m_size;
          size         = resultBlock.m_size;
          
          if (true == resultBlock.m_presentInJournal)
          {
            status = m_journalVolume->read (buf, size, resultBlock.m_diskOffset, NULL);
            if (STATUS_SUCCESS == status)
              status = m_safeVolume->write (buf, size, block.m_diskOffset, NULL);
          }  
          
          if (STATUS_SUCCESS == status)
          {
            if (size != block.m_size)
            {
              status = STATUS_INSUFFICIENT_RESOURCES;
              break;
            }  
            block.m_diskOffset.QuadPart += size;
            block.m_size                 = SIZE_OF_CLUSTER_BY_SECTORS * static_cast <size_t> (m_bytesPerSector);
            if (block.m_size > (m_safeVolumeSize.QuadPart - block.m_diskOffset.QuadPart))
              block.m_size = static_cast <ULONG> (m_safeVolumeSize.QuadPart - block.m_diskOffset.QuadPart);
          } // if (STATUS_SUCCESS == status)
        } // if (STATUS_SUCCESS == status)
      }
      while (STATUS_SUCCESS == status && block.m_diskOffset.QuadPart < m_safeVolumeSize.QuadPart);
//DbgPrintMain (("\nLimitedJournal::commit (): [3] offset = %I64d\n", block.m_diskOffset.QuadPart));            
      if (STATUS_SUCCESS == status)
        result = true;
    
      delete[] buf;
    } // if (NULL != buf)
  } // if (...)

  if (true == result)
  {
    result = rollback (); // clear journal table !!!
  }
  else
  {
#if (!_USER_MODE_ && !_CONSOLE && !_WINDOWS)   
    if (true == IsValidSPtr (m_logger))
      m_logger->log (Severe, "commit () ERROR");
#endif      
  }  
                                
DbgPrintMain (("\nLimitedJournal::commit (): [x] => result = %d\n", result));    
  return result;
} // commit

#define ROLLBACK_BLOCK_SIZE  (J_ROUND_TO_ALIGN_BELOW (32*1024, m_bytesPerSector))

bool LimitedJournal::rollback ()
{
  kassert (PASSIVE_LEVEL >= KeGetCurrentIrql());
  
DbgPrintMain (("\nLimitedJournal::rollback (): [0]\n"));
  WriteLocker locker (&m_sync);

  bool result = false;
  if (
         true == IsValidSPtr (m_journalVolume) 
      && 0 != m_bytesPerSector 
      && 0 != m_bitsTableSize
     )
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
        ULONG resetLength = static_cast <ULONG> ((tableSize > blockSize) ? blockSize : tableSize);
        
        ULONG writeLength = resetLength;
        if (STATUS_SUCCESS == m_journalVolume->write (buffer, writeLength, offsetToTableArea, NULL) && resetLength == writeLength)
          result = true;
        else
          result = false;  
      
        tableSize                  -= writeLength;
        offsetToTableArea.QuadPart += writeLength;
      }
      while (0 != tableSize && true == result);
      
      delete[] buffer;
      
      if (true == result)
      {
        m_indexOfFreeCluster = 0;
        m_state.m_indexOfFreeCluster = m_indexOfFreeCluster;
        if (STATUS_SUCCESS == writeState (m_state, static_cast <ULONG> (m_controlAreaSize), m_offsetToControlArea, m_bytesPerSector))
          result = continueJournal (false);
        else
          result = false;
      }
    } // if (NULL != buffer)
  } // if (true == IsValidSPtr (m_journalVolume) && 0 != m_bytesPerSector && 0 != m_tableSize)
  
  if (false == result)
  {
#if (!_USER_MODE_ && !_CONSOLE && !_WINDOWS)   
    if (true == IsValidSPtr (m_logger))
      m_logger->log (Severe, "rollback () ERROR");
#endif      
  }    
  
DbgPrintMain (("\nLimitedJournal::rollback (): [x] => result = %d\n", result));
  return result;
} // rollback

NTSTATUS LimitedJournal::read (void* buffer, ULONG& numberOfBytesToRead, const LARGE_INTEGER& startingOffset, PIRP originalIrp)
{
  kassert (PASSIVE_LEVEL >= KeGetCurrentIrql());
  kassert (STATUS_INVALID_PARAMETER != is_parameters_valid (startingOffset.QuadPart, numberOfBytesToRead));

  if (STATUS_INVALID_PARAMETER == is_parameters_valid (startingOffset.QuadPart, numberOfBytesToRead))
    return STATUS_INVALID_PARAMETER;
  
  WriteLocker locker (&m_sync); // ReadLocker

  BlockInfo          block;
  ULONG              size;
  NTSTATUS           status   = STATUS_INSUFFICIENT_RESOURCES;
  ULONG              readSize = 0;
  unsigned char*     buf      = static_cast <unsigned char*> (buffer);
  
  originalIrp = NULL;
  
  block.m_presentInJournal    = false;
  block.m_diskOffset.QuadPart = startingOffset.QuadPart;
  block.m_size                = numberOfBytesToRead;
  
  do
  {
    BlockInfo resultBlock = block;
    status = queryReadBlockInfo (resultBlock);
    if (STATUS_SUCCESS == status)
    {
      block.m_size = resultBlock.m_size;
      size         = resultBlock.m_size;
      
      if (false == resultBlock.m_presentInJournal)
        status = m_safeVolume->read (buf, size, resultBlock.m_diskOffset, originalIrp);
      else
        status = m_journalVolume->read (buf, size, resultBlock.m_diskOffset, originalIrp);
      
      if (STATUS_SUCCESS == status)
      {
        readSize += size;
        if (size != block.m_size)
          break;
        buf                         += size; 
        block.m_diskOffset.QuadPart += size;
        block.m_size                 = (numberOfBytesToRead - readSize);
      } // if (STATUS_SUCCESS == status)
    } // if (STATUS_SUCCESS == status)
  }
  while (STATUS_SUCCESS == status && readSize < numberOfBytesToRead);
  
  kassert (numberOfBytesToRead == readSize);
  numberOfBytesToRead = readSize;
//DbgPrintMain (("\nread () [x]: status = %08x, numberOfBytesToRead = %u", status, numberOfBytesToRead));
  
  return status;    
} // read

NTSTATUS LimitedJournal::write (void* buffer, ULONG& numberOfBytesToWrite, const LARGE_INTEGER& startingOffset, PIRP originalIrp)
{
  kassert (PASSIVE_LEVEL >= KeGetCurrentIrql());
  kassert (STATUS_INVALID_PARAMETER != is_parameters_valid (startingOffset.QuadPart, numberOfBytesToWrite));

  if (STATUS_INVALID_PARAMETER == is_parameters_valid (startingOffset.QuadPart, numberOfBytesToWrite))
    return STATUS_INVALID_PARAMETER;
  
  WriteLocker locker (&m_sync);

  BlockInfo          block;
  ULONG              size;
  NTSTATUS           status     = STATUS_INSUFFICIENT_RESOURCES;
  ULONG              wroteSize  = 0;
  unsigned char*     buf        = static_cast <unsigned char*> (buffer);
  
  originalIrp = NULL;
  
  block.m_presentInJournal    = false;
  block.m_diskOffset.QuadPart = startingOffset.QuadPart;
  block.m_size                = numberOfBytesToWrite;
  
  do
  {
    BlockInfo resultBlock = block;
    status = queryWriteBlockInfo (resultBlock);
    if (STATUS_SUCCESS == status)
    {
      block.m_size = resultBlock.m_size;
      size         = resultBlock.m_size;

      status = m_journalVolume->write (buf, size, resultBlock.m_diskOffset, originalIrp);
      
      if (STATUS_SUCCESS == status)
      {
        if (false == markMovedBlock (block, resultBlock, size))
        {
//DbgPrintMain (("\nLimitedJournal::write (): markMovedBlock ERROR\n"));        
          status = STATUS_INSUFFICIENT_RESOURCES;
          break;
        }

        wroteSize += size;
        if (size != block.m_size)
          break;
        buf                         += size; 
        block.m_diskOffset.QuadPart += size;
        block.m_size                 = (numberOfBytesToWrite - wroteSize);
      } // if (STATUS_SUCCESS == status)
    } // if (STATUS_SUCCESS == status)
  }
  while (STATUS_SUCCESS == status && wroteSize < numberOfBytesToWrite);
  
  kassert (numberOfBytesToWrite == wroteSize);
  numberOfBytesToWrite = wroteSize;
//DbgPrintMain (("\nwrite () [x]: status = %08x, numberOfBytesToWrite = %u", status, numberOfBytesToWrite));  
  return status;    
} // write

//
// protected methods not sync
//
bool LimitedJournal::continueJournal (bool checkState)
{
DbgPrintMain (("\nLimitedJournal::continueJournal (): [0]\n"));
  WriteLocker locker (&m_sync);
  
  m_offsetWindowByBits        = 0;
  m_offsetAddrWindowByCluster = 0;
  
  bool result = true;
  
  if (true == checkState)
    result = result && (STATUS_SUCCESS == readState (m_state, static_cast <ULONG> (m_controlAreaSize), m_offsetToControlArea, m_bytesPerSector));
  else  
    readState (m_state, static_cast <ULONG> (m_controlAreaSize), m_offsetToControlArea, m_bytesPerSector);
      
  m_indexOfFreeCluster = m_state.m_indexOfFreeCluster;  
  
  //bool result = (
  //                  STATUS_SUCCESS == readWindow (m_offsetToBitsTable, m_tableWindow, m_offsetWindowByBits, m_sizeWindowByBits)
  //               && STATUS_SUCCESS == readWindow (m_offsetToAddrTable, reinterpret_cast <unsigned char*> (m_addrWindow), m_offsetAddrWindowByCluster * SIZE_OF_CLUSTER_BY_SECTORS, m_sizeAddrWindowByCluster * SIZE_OF_CLUSTER_BY_SECTORS)
  //              );
  //
  //if (true == result)              
  //{
  //  if (true == checkState)
  //    result = result && (STATUS_SUCCESS == readState (m_state, static_cast <ULONG> (m_controlAreaSize), m_offsetToControlArea, m_bytesPerSector));
  //  else  
  //    readState (m_state, static_cast <ULONG> (m_controlAreaSize), m_offsetToControlArea, m_bytesPerSector);
  //    
  //  m_indexOfFreeCluster = m_state.m_indexOfFreeCluster;
  //} // if (true == result)              
                
  if (false == result)
  {
#if (!_USER_MODE_ && !_CONSOLE && !_WINDOWS)   
    if (true == IsValidSPtr (m_logger))
      m_logger->log (Severe, "continueJournal () ERROR");
#endif      
  }

DbgPrintMain (("\nLimitedJournal::continueJournal (): [x] => result = %d\n", result));      
  return result;  
} // continueJournal


NTSTATUS LimitedJournal::queryReadBlockInfo (BlockInfo& block)
{
//DbgPrintMain (("\n\n\nqueryReadBlockInfo () [0]: offset = %I64d, size = %u", block.m_diskOffset.QuadPart, block.m_size));
  NTSTATUS         status     = STATUS_INVALID_PARAMETER;
  unsigned __int64 offset     = J_ROUND_TO_ALIGN_BELOW (block.m_diskOffset.QuadPart, m_bytesPerSector);
  unsigned __int64 size       = J_ROUND_TO_ALIGN (block.m_size, m_bytesPerSector);
//  BlockInfo        blockSave  = block;
  unsigned __int64 clusterOffset = -1;
  
  block.m_presentInJournal = false;
  
  kassert ((offset + size) <= static_cast <unsigned __int64> (m_safeVolumeSize.QuadPart));
  if ((offset + size) <= static_cast <unsigned __int64> (m_safeVolumeSize.QuadPart))
  {
    //
    // change query size below cluster size
    //
    unsigned __int64 maxSize = J_ROUND_TO_ALIGN_ABOVE (offset, m_clusterSize) - offset;
//DbgPrintMain (("\nqueryReadBlockInfo () [1]: maxSize = %I64d, m_clusterSize = %I64d", maxSize, m_clusterSize));
    size = (size > maxSize) ? maxSize : size;
    
    unsigned __int64 offsetByBits = offset / m_bytesPerSector;
    unsigned __int64 sizeByBits   = size / m_bytesPerSector; 
    
//DbgPrintMain (("\nqueryReadBlockInfo () [1]: start = %I64d, sizeByBits = %I64d", offsetByBits, sizeByBits));
    if (STATUS_SUCCESS == (status = validationWindows (offsetByBits, sizeByBits)))
    {
//DbgPrintMain (("\nqueryReadBlockInfo () [2]"));
      status = JournalSupport::queryBlockInfo (block, sizeByBits, offsetByBits - m_offsetWindowByBits, m_tableWindow, m_sizeWindowByBits / SIZE_OF_WORD, m_bytesPerSector);
      if (STATUS_SUCCESS == status && true == block.m_presentInJournal)
      {
        unsigned __int64 startCluster   = (offset / m_clusterSize);
        /*unsigned __int64 */clusterOffset  = m_addrWindow [startCluster - m_offsetAddrWindowByCluster] * m_clusterSize;

        block.m_diskOffset.QuadPart     = m_offsetToJournal.QuadPart + (clusterOffset + offset % m_clusterSize);
//DbgPrintMain (("\nqueryReadBlockInfo () [3]"));
      }
    } // if (STATUS_SUCCESS == (status = validationWindows (offsetByBits, sizeByBits)))
    else
    {
//DbgPrintMain (("\nqueryReadBlockInfo () [2e]: status = %08x", status));    
    }
  }

//  kassert ((true == block.m_presentInJournal) || (blockSave.m_diskOffset.QuadPart == block.m_diskOffset.QuadPart && blockSave.m_size == block.m_size));
//DbgPrintMain (("\nqueryReadBlockInfo () [x]: offset = %I64d, size = %u, cluster = %I64d, status = %08x, inJournal = %u", block.m_diskOffset.QuadPart, block.m_size, clusterOffset / m_clusterSize, status, block.m_presentInJournal));
  return status;
} // queryReadBlockInfo

NTSTATUS LimitedJournal::queryWriteBlockInfo (BlockInfo& block)
{
//DbgPrintMain (("\n\n\nqueryWriteBlockInfo () [0]: offset = %I64d, size = %u", block.m_diskOffset.QuadPart, block.m_size));
  NTSTATUS         status     = STATUS_INVALID_PARAMETER;
  unsigned __int64 offset     = J_ROUND_TO_ALIGN_BELOW (block.m_diskOffset.QuadPart, m_bytesPerSector);
  unsigned __int64 size       = J_ROUND_TO_ALIGN (block.m_size, m_bytesPerSector);
  ULONG            clusterIndex = -1;
  
  kassert ((offset + size) <= static_cast <unsigned __int64> (m_safeVolumeSize.QuadPart));
  if ((offset + size) <= static_cast <unsigned __int64> (m_safeVolumeSize.QuadPart))
  {
    //
    // change query size below cluster size
    //
    unsigned __int64 maxSize = J_ROUND_TO_ALIGN_ABOVE (offset, m_clusterSize) - offset;
    size = (size > maxSize) ? maxSize : size;

    block.m_size = static_cast <ULONG> (size);
    
    unsigned __int64 offsetByBits = offset / m_bytesPerSector;
    unsigned __int64 sizeByBits   = size / m_bytesPerSector; 

    if (STATUS_SUCCESS == (status = validationWindows (offsetByBits, sizeByBits)))
    {
      ULONG index        = static_cast <ULONG> ((offsetByBits / SIZE_OF_CLUSTER_BY_SECTORS) - m_offsetAddrWindowByCluster);
      if (0 == (reinterpret_cast <ULONG*> (m_tableWindow)) [index])
      { // new cluster
        if (m_journalSize > (m_indexOfFreeCluster * m_clusterSize))
        {
          clusterIndex = m_indexOfFreeCluster;
        }
        else
        {
          status = STATUS_INSUFFICIENT_RESOURCES;
        }
      }
      else
      { // existing cluster
        clusterIndex = m_addrWindow [index];
      }

      block.m_diskOffset.QuadPart = (m_offsetToJournal.QuadPart + clusterIndex * m_clusterSize) + offset % m_clusterSize;
    } // if (STATUS_SUCCESS == (status = validationWindows (offsetByBits, sizeByBits)))
  } // if ((offset + size) <= (m_bitsTableSize * SIZE_OF_WORD * m_bytesPerSector))
//DbgPrintMain (("\nqueryWriteBlockInfo () [x]: offset = %I64d, size = %u, clusterIndex = %u, status = %08x", block.m_diskOffset.QuadPart, block.m_size, clusterIndex, status));
  return status;
} // queryWriteBlockInfo

bool LimitedJournal::markMovedBlock (const BlockInfo& block, const BlockInfo& journalBlock, ULONG realSize)
{
  unsigned __int64 offset = J_ROUND_TO_ALIGN_BELOW (block.m_diskOffset.QuadPart, m_bytesPerSector);
  unsigned __int64 size   = J_ROUND_TO_ALIGN (realSize, m_bytesPerSector);
  
  kassert ((offset + size) <= static_cast <unsigned __int64> (m_safeVolumeSize.QuadPart));
  if ((offset + size) <= static_cast <unsigned __int64> (m_safeVolumeSize.QuadPart))
  {
    unsigned __int64 offsetByBits = offset / m_bytesPerSector;
    unsigned __int64 sizeByBits   = size / m_bytesPerSector; 

    JournalSupport::markUsedBlock (m_tableWindow, sizeByBits, offsetByBits - m_offsetWindowByBits);
    //if (true == writePartOfWindow (m_offsetToBitsTable, m_tableWindow, m_offsetWindowByBits, offsetByBits, sizeByBits))
    if (true == (STATUS_SUCCESS == writeWindow (m_offsetToBitsTable, m_tableWindow, m_offsetWindowByBits, m_sizeWindowByBits)))
    {
      ULONG index           = static_cast <ULONG> ((offsetByBits / SIZE_OF_CLUSTER_BY_SECTORS) - m_offsetAddrWindowByCluster);
      ULONG clusterIndex    = m_addrWindow [index];
      ULONG clusterIndexNew = static_cast <ULONG> (J_ROUND_TO_ALIGN_BELOW ((journalBlock.m_diskOffset.QuadPart - m_offsetToJournal.QuadPart), SIZE_OF_CLUSTER_BY_SECTORS * m_bytesPerSector) / (SIZE_OF_CLUSTER_BY_SECTORS * m_bytesPerSector));
      if (clusterIndex != clusterIndexNew)
      {
        m_addrWindow [index] = clusterIndexNew;
        //if (false == writePartOfWindow (m_offsetToAddrTable, reinterpret_cast <unsigned char*> (m_addrWindow), m_offsetAddrWindowByCluster * SIZE_OF_CLUSTER_BY_SECTORS, offsetByBits, sizeByBits))
        if (false == (STATUS_SUCCESS == writeWindow (m_offsetToAddrTable, reinterpret_cast <unsigned char*> (m_addrWindow), m_offsetAddrWindowByCluster * SIZE_OF_CLUSTER_BY_SECTORS, m_sizeAddrWindowByCluster * SIZE_OF_CLUSTER_BY_SECTORS)))
        {
#pragma message (__WARNING__ "_fixup_ markMovedBlock () BUGCHECK ???")            
          return false;
        }
      }

      if (clusterIndexNew >= m_indexOfFreeCluster)
      {
//DbgPrintMain (("\nmarkMovedBlock () [0]: clusterIndexNew = %u, m_indexOfFreeCluster = %u", clusterIndexNew, m_indexOfFreeCluster));      
        ++m_indexOfFreeCluster;

        m_state.m_indexOfFreeCluster = m_indexOfFreeCluster;
        if (STATUS_SUCCESS != writeState (m_state, static_cast <ULONG> (m_controlAreaSize), m_offsetToControlArea, m_bytesPerSector))
        {
#pragma message (__WARNING__ "_fixup_ queryWriteBlockInfo () BUGCHECK ????")
          --m_indexOfFreeCluster;
          m_state.m_indexOfFreeCluster = m_indexOfFreeCluster;
          return false;
        }
      }
      return true;
    }
  }
  
  return false;
} // markMovedBlock

NTSTATUS LimitedJournal::validationWindows (unsigned __int64 offsetByBits, unsigned __int64 sizeByBits)
{
  NTSTATUS status = STATUS_INSUFFICIENT_RESOURCES;

  if (STATUS_SUCCESS == (status = validationTableWindow (offsetByBits, sizeByBits)))
    status = validationAddrWindow ();

  return status;
} // validationWindows

// m_offsetToBitsTable
// m_offsetWindowByBits
// m_tableWindow
bool LimitedJournal::writePartOfWindow (const LARGE_INTEGER& diskOffsetToTable, unsigned char* window, unsigned __int64 offsetWindowByBits, unsigned __int64 tableOffsetByBits, unsigned __int64 sizeByBits)
{
//DbgPrintMain (("\nJournal::writePartOfWindow (): [0]\n"));
  LARGE_INTEGER diskOffset;
  
  diskOffset.QuadPart = tableOffsetByBits;
  diskOffset.QuadPart = diskOffset.QuadPart/(SIZE_OF_WORD);                              // offset to start byte
  diskOffset.QuadPart = J_ROUND_TO_ALIGN_BELOW (diskOffset.QuadPart, m_bytesPerSector);  // offset to start byte align to sector size
  diskOffset.QuadPart = diskOffset.QuadPart + diskOffsetToTable.QuadPart;

  tableOffsetByBits -= offsetWindowByBits;
  tableOffsetByBits  = tableOffsetByBits/(SIZE_OF_WORD);                                 // offset to start byte
  tableOffsetByBits  = J_ROUND_TO_ALIGN_BELOW (tableOffsetByBits, m_bytesPerSector);     // offset to start byte align to sector size
  
  sizeByBits = 1 + sizeByBits/(SIZE_OF_WORD);
  sizeByBits = J_ROUND_TO_ALIGN (sizeByBits, m_bytesPerSector);

//DbgPrintMain (("\nJournal::saveTable (): [1] offset = %I64d, size = %I64d\n", offset, size));
  
  bool          result    = false;
  ULONG         writeSize = static_cast <ULONG> (sizeByBits);
  
  if (STATUS_SUCCESS == m_journalVolume->write (window + tableOffsetByBits, writeSize, diskOffset, NULL))
    result = (writeSize == sizeByBits);
//DbgPrintMain (("\nJournal::saveTable (): [x] => writeSize = %08x\n", writeSize));    

  return result;  
} // writePartOfWindow

//
// bits table window
//

void LimitedJournal::initTableWindow ()
{
  if (0 != m_bytesPerSector)
  {
    m_offsetWindowByBits = 0;
    m_sizeWindowByBits   = 0; // m_bitsTableSize > (WINDOW_SIZE_BY_BITS / SIZE_OF_WORD) ? WINDOW_SIZE_BY_BITS : (m_bitsTableSize * SIZE_OF_WORD);
    m_tableWindow        = static_cast <unsigned char*> (::ExAllocatePool (NonPagedPoolCacheAligned, WINDOW_SIZE_BY_BITS / SIZE_OF_WORD)); // static_cast <size_t> (J_ROUND_TO_ALIGN ((m_sizeWindowByBits / SIZE_OF_WORD), m_bytesPerSector))
    kassert (NULL != m_tableWindow);
    if (NULL != m_tableWindow)
      memset (m_tableWindow, 0, WINDOW_SIZE_BY_BITS / SIZE_OF_WORD); // static_cast <size_t> (J_ROUND_TO_ALIGN ((m_sizeWindowByBits / SIZE_OF_WORD), m_bytesPerSector))
//    else
//      m_sizeWindowByBits = 0;
  }
} // initTableWindow

NTSTATUS LimitedJournal::readWindow (LARGE_INTEGER& diskOffset, unsigned char* tableWindow, unsigned __int64 offsetWindowByBits, unsigned __int64 sizeWindowByBits)
{
  NTSTATUS status = STATUS_INSUFFICIENT_RESOURCES;
  
  if (
         true == IsValidSPtr (m_journalVolume) 
      && 0 != m_bytesPerSector 
      && 0 != sizeWindowByBits 
      && NULL != tableWindow
     )
  { 
    LARGE_INTEGER offset;
    ULONG         length;
    
    offset.QuadPart = J_ROUND_TO_ALIGN_BELOW (diskOffset.QuadPart + offsetWindowByBits / SIZE_OF_WORD, m_bytesPerSector);
    length          = static_cast <ULONG> (J_ROUND_TO_ALIGN (sizeWindowByBits / SIZE_OF_WORD, m_bytesPerSector));
    if (STATUS_SUCCESS == (status = m_journalVolume->read (tableWindow, length, offset, NULL)))
      status = (J_ROUND_TO_ALIGN (sizeWindowByBits / SIZE_OF_WORD, m_bytesPerSector) == length) ? STATUS_SUCCESS : STATUS_INSUFFICIENT_RESOURCES;
  }
  
  return status;
} // readWindow

NTSTATUS LimitedJournal::writeWindow (LARGE_INTEGER& diskOffset, unsigned char* tableWindow, unsigned __int64 offsetWindowByBits, unsigned __int64 sizeWindowByBits)
{
  NTSTATUS status = STATUS_INSUFFICIENT_RESOURCES;
  
  if (
         true == IsValidSPtr (m_journalVolume) 
      && 0 != m_bytesPerSector 
      && 0 != sizeWindowByBits 
      && NULL != tableWindow
     )
  { 
    LARGE_INTEGER offset;
    ULONG         length;
    
    offset.QuadPart = J_ROUND_TO_ALIGN_BELOW (diskOffset.QuadPart + offsetWindowByBits / SIZE_OF_WORD, m_bytesPerSector);
    length          = static_cast <ULONG> (J_ROUND_TO_ALIGN (sizeWindowByBits / SIZE_OF_WORD, m_bytesPerSector));
    if (STATUS_SUCCESS == (status = m_journalVolume->write (tableWindow, length, offset, NULL)))
      status = (J_ROUND_TO_ALIGN (sizeWindowByBits / SIZE_OF_WORD, m_bytesPerSector) == length) ? STATUS_SUCCESS : STATUS_INSUFFICIENT_RESOURCES;
  }
  
  return status;
} // writeWindow


NTSTATUS LimitedJournal::validationTableWindow (unsigned __int64 offsetByBits, unsigned __int64 sizeByBits)
{
  NTSTATUS status = STATUS_INSUFFICIENT_RESOURCES;
  
  if (
         offsetByBits < m_offsetWindowByBits 
      || (offsetByBits + sizeByBits) > (m_offsetWindowByBits + m_sizeWindowByBits) // >=
     )
  {
    if (sizeByBits <= DATA_SIZE_BY_BITS_THRESHOLD)
    {
      unsigned __int64 newOffset     = J_ROUND_TO_ALIGN_BELOW (offsetByBits / SIZE_OF_WORD, m_bytesPerSector) * SIZE_OF_WORD;
      unsigned __int64 newSizeByBits = (m_bitsTableSize - newOffset / SIZE_OF_WORD) > (WINDOW_SIZE_BY_BITS / SIZE_OF_WORD) ? WINDOW_SIZE_BY_BITS : ((m_bitsTableSize - newOffset / SIZE_OF_WORD) * SIZE_OF_WORD);
      //unsigned char*   tableWindow   = static_cast <unsigned char*> (::ExAllocatePool (NonPagedPoolCacheAligned, static_cast <size_t> (J_ROUND_TO_ALIGN ((newSizeByBits / SIZE_OF_WORD), m_bytesPerSector))));
      
      memset (m_tableWindow, 0, WINDOW_SIZE_BY_BITS / SIZE_OF_WORD);
      if (STATUS_SUCCESS == (status = readWindow (m_offsetToBitsTable, m_tableWindow, newOffset, newSizeByBits)))
      {
        m_offsetWindowByBits = newOffset;
        m_sizeWindowByBits   = newSizeByBits;
      }
      else
      {
        m_offsetWindowByBits = 0;
        m_sizeWindowByBits   = 0;
      }
      
//DbgPrint ("\nJournal::windowValidation (): offs = %I64d, size = %I64d, new_offs = %I64d, new_size = %I64d\n", m_offsetWindowByBits, m_sizeWindowByBits, newOffset, newSizeByBits);
      //if (NULL != tableWindow)
      //{
      //  if (STATUS_SUCCESS == (status = readWindow (m_offsetToBitsTable, tableWindow, newOffset, newSizeByBits)))
      //  {
      //    if (NULL != m_tableWindow)
      //      ExFreePool (m_tableWindow);
      //    m_offsetWindowByBits = newOffset;
      //    m_sizeWindowByBits   = newSizeByBits;
      //    m_tableWindow        = tableWindow;
      //  }
      //  else
      //  {
      //    ExFreePool (tableWindow);
      //  }
      //}
    }
  }   
  else
  {
    status = STATUS_SUCCESS;
  }
  
  return status;
} // validationTableWindow

//
// addr window
//

void LimitedJournal::initAddrWindow ()
{
  if (0 != m_bytesPerSector)
  {
    m_offsetAddrWindowByCluster = 0;
    m_sizeAddrWindowByCluster   = 0; // m_addrTableSize > (WINDOW_SIZE_BY_BITS / SIZE_OF_WORD) ? (WINDOW_SIZE_BY_BITS / SIZE_OF_WORD / SIZE_OF_ADDRESS_WORD): (m_addrTableSize / SIZE_OF_ADDRESS_WORD);
    m_addrWindow                = static_cast <ULONG*> (::ExAllocatePool (NonPagedPoolCacheAligned, (WINDOW_SIZE_BY_BITS / SIZE_OF_WORD))); // static_cast <size_t> (J_ROUND_TO_ALIGN ((m_sizeAddrWindowByCluster * SIZE_OF_ADDRESS_WORD), m_bytesPerSector))
    kassert (NULL != m_addrWindow);
    if (NULL != m_addrWindow)
      memset (m_addrWindow, 0, WINDOW_SIZE_BY_BITS / SIZE_OF_WORD); // static_cast <size_t> (J_ROUND_TO_ALIGN ((m_sizeAddrWindowByCluster * SIZE_OF_ADDRESS_WORD), m_bytesPerSector))
    //else
    //  m_sizeAddrWindowByCluster = 0;
  }
} // initAddrWindow

NTSTATUS LimitedJournal::validationAddrWindow ()
{
  NTSTATUS         status = STATUS_INSUFFICIENT_RESOURCES;
  unsigned __int64 offset = m_offsetWindowByBits / SIZE_OF_CLUSTER_BY_SECTORS;
  unsigned __int64 size   = m_sizeWindowByBits / SIZE_OF_CLUSTER_BY_SECTORS;

  if (offset != m_offsetAddrWindowByCluster || size != m_sizeAddrWindowByCluster)
  {
    unsigned __int64 newOffsetByBits = J_ROUND_TO_ALIGN_BELOW (m_offsetWindowByBits / SIZE_OF_WORD, m_bytesPerSector) * SIZE_OF_WORD;
    unsigned __int64 newSizeByBits   = (m_addrTableSize - newOffsetByBits / SIZE_OF_WORD) > (WINDOW_SIZE_BY_BITS / SIZE_OF_WORD) ? WINDOW_SIZE_BY_BITS : ((m_addrTableSize - newOffsetByBits / SIZE_OF_WORD) * SIZE_OF_WORD);
    //ULONG*           tableWindow     = static_cast <ULONG*> (::ExAllocatePool (NonPagedPoolCacheAligned, static_cast <size_t> (J_ROUND_TO_ALIGN ((newSizeByBits / SIZE_OF_WORD), m_bytesPerSector))));
    
    memset (m_addrWindow, 0, WINDOW_SIZE_BY_BITS / SIZE_OF_WORD);
    
    if (STATUS_SUCCESS == (status = readWindow (m_offsetToAddrTable, reinterpret_cast <unsigned char*> (m_addrWindow), newOffsetByBits, newSizeByBits)))
    {
      m_offsetAddrWindowByCluster = newOffsetByBits / SIZE_OF_CLUSTER_BY_SECTORS;
      m_sizeAddrWindowByCluster   = newSizeByBits / SIZE_OF_CLUSTER_BY_SECTORS;
    }
    else
    {
      m_offsetAddrWindowByCluster = 0;
      m_sizeAddrWindowByCluster   = 0;
    }
    
    //if (NULL != tableWindow)
    //{
    //  if (STATUS_SUCCESS == (status = readWindow (m_offsetToAddrTable, reinterpret_cast <unsigned char*> (tableWindow), newOffsetByBits, newSizeByBits)))
    //  {
    //    if (NULL != m_addrWindow)
    //      ExFreePool (m_addrWindow);
    //    m_offsetAddrWindowByCluster = newOffsetByBits / SIZE_OF_CLUSTER_BY_SECTORS;
    //    m_sizeAddrWindowByCluster   = newSizeByBits / SIZE_OF_CLUSTER_BY_SECTORS;
    //    m_addrWindow                = tableWindow;
    //  }
    //  else
    //  {
    //    ExFreePool (tableWindow);
    //  }
    //}
  }
  else
  {
    status = STATUS_SUCCESS;
  }

  return status;
} // validationAddrWindow

NTSTATUS LimitedJournal::readState (State& state, ULONG stateSize, const LARGE_INTEGER& offset, unsigned __int64 bytesPerSector)
{
  ULONG          size   = static_cast <ULONG> (J_ROUND_TO_ALIGN (stateSize, bytesPerSector));
  unsigned char* buffer = new unsigned char [size];
  NTSTATUS       status = STATUS_INSUFFICIENT_RESOURCES;

  kassert (NULL != buffer);
  if (NULL != buffer)
  {
    status = m_journalVolume->read (buffer, size, offset, NULL);
    kassert (STATUS_SUCCESS == status);
    if (STATUS_SUCCESS == status)
    {
      MemoryInputStream<unsigned char> mem_in (buffer, size);
      ObjectInputStream obj_in (mem_in);
      if (false == obj_in.readObject (state))
        status = STATUS_INSUFFICIENT_RESOURCES;
    }
    
    delete [] buffer;
  } // if (NULL != buffer)
  
  return status;
} // readState

NTSTATUS LimitedJournal::writeState (const State& state, ULONG stateSize, const LARGE_INTEGER& offset, unsigned __int64 bytesPerSector)
{
  NTSTATUS           status = STATUS_INSUFFICIENT_RESOURCES;
  ULONG              size   = 0;
  unsigned char*     buffer = NULL;
  MemoryOutputStream<unsigned char> mem_out;
  ObjectOutputStream obj_out (mem_out);
  
  if (true == obj_out.writeObject (state))
  {
    size   = static_cast <ULONG> (J_ROUND_TO_ALIGN (obj_out.size (), bytesPerSector));
    if (stateSize >= size)
    {
      buffer = new unsigned char [size];
      kassert (NULL != buffer);
      if (NULL != buffer)
      {
        obj_out.toArray (buffer, static_cast <int> (size));
        status = m_journalVolume->write (buffer, size, offset, NULL);
        delete[] buffer;
      }
    } // if (stateSize >= size)
  } // if (true = ctrlParams.writeObject (state))

  return status;
} // writeState
