
#include "mirror_journal.h"

#include <kclass/klogging.h>

using namespace kclass; 

#define CRYPT_JOURNAL_DATA

#define CRYPT_BUFFER(buffer, size)  crypt_buffer (reinterpret_cast <unsigned char*> (buffer), static_cast <size_t> (size))

mirror_journal::mirror_journal (ptr_to_journal_volume& journal_volume, ptr_to_safe_volume& safe_volume)
    : m_journal_volume (journal_volume),
      m_safe_volume (safe_volume),
      m_bytes_per_sector (0),
      m_journal_size (0),
      m_bits_table_size (0)
{
    kassert (true == IsValidSPtr (m_journal_volume));
    kassert (true == IsValidSPtr (m_safe_volume));
  
    if (true == IsValidSPtr (m_safe_volume) && true == IsValidSPtr (m_journal_volume))
    {
        LARGE_INTEGER s_volSize = m_safe_volume->getVolumeSize ();
        LARGE_INTEGER j_volSize = m_journal_volume->getVolumeSize ();

        m_bytes_per_sector              = m_journal_volume->getBytesPerSector ();
        m_journal_size                  = s_volSize.QuadPart;

        kassert (0 != m_bytes_per_sector);

        m_offset_to_journal.QuadPart    = m_bytes_per_sector;

        m_offset_to_bits_table.QuadPart = s_volSize.QuadPart + m_offset_to_journal.QuadPart;
        m_bits_table_size               = J_ROUND_TO_ALIGN (s_volSize.QuadPart / static_cast <unsigned __int64> (m_safe_volume->getBytesPerSector ()), SIZE_OF_WORD) / SIZE_OF_WORD;

        m_system_size                   = m_offset_to_bits_table.QuadPart + J_ROUND_TO_ALIGN (m_bits_table_size, m_bytes_per_sector);

        if (m_system_size <= static_cast <unsigned __int64> (j_volSize.QuadPart))
        {
            ptr_to_mask_table mask_table (new mirror_mask_table (journal_volume, m_offset_to_bits_table, m_bits_table_size));
            m_request_dispatcher = ptr_to_journal_request_dispatcher (new journal_request_dispatcher (mask_table));
        }
    } // if (true == IsValidSPtr (m_safe_volume) && true == IsValidSPtr (m_journal_volume))
} // mirror_journal


#ifdef __JOURNAL_HISTORY__
mirror_journal::mirror_journal (ptr_to_journal_volume& journal_volume, ptr_to_safe_volume& safe_volume, 
	const LARGE_INTEGER& offsetToHistory)
    : m_journal_volume (journal_volume),
      m_safe_volume (safe_volume),
	  m_offset_to_journal(offsetToHistory),
	   m_bytes_per_sector (0),
      m_journal_size (0),
      m_bits_table_size (0)
{
    kassert (true == IsValidSPtr (m_journal_volume));
    kassert (true == IsValidSPtr (m_safe_volume));
  
    if (true == IsValidSPtr (m_safe_volume) && true == IsValidSPtr (m_journal_volume))
    {
        LARGE_INTEGER s_volSize = m_safe_volume->getVolumeSize ();
        LARGE_INTEGER j_volSize = m_journal_volume->getVolumeSize ();

        m_bytes_per_sector              = m_journal_volume->getBytesPerSector ();
        m_journal_size                  = s_volSize.QuadPart;

        kassert (0 != m_bytes_per_sector);

		m_gap_offset.QuadPart			= 0;
		m_gap_offset.QuadPart			= J_ROUND_TO_ALIGN (m_gap_offset.QuadPart, m_bytes_per_sector);

		m_offset_to_journal.QuadPart    = J_ROUND_TO_ALIGN_ABOVE(m_gap_offset.QuadPart + offsetToHistory.QuadPart, m_bytes_per_sector);
				
        m_offset_to_bits_table.QuadPart = s_volSize.QuadPart + m_offset_to_journal.QuadPart;
        m_bits_table_size               = J_ROUND_TO_ALIGN (s_volSize.QuadPart / static_cast <unsigned __int64> (m_safe_volume->getBytesPerSector ()), SIZE_OF_WORD) / SIZE_OF_WORD;

        m_system_size                   = m_offset_to_bits_table.QuadPart + J_ROUND_TO_ALIGN (m_bits_table_size, m_bytes_per_sector);

        if (m_system_size <= static_cast <unsigned __int64> (j_volSize.QuadPart))
        {
            ptr_to_mask_table mask_table (new mirror_mask_table (journal_volume, m_offset_to_bits_table, m_bits_table_size));
            m_request_dispatcher = ptr_to_journal_request_dispatcher (new journal_request_dispatcher (mask_table));
        }
    } // if (true == IsValidSPtr (m_safe_volume) && true == IsValidSPtr (m_journal_volume))
} // mirror_journal
#endif

mirror_journal::~mirror_journal ()
{

} // ~mirror_journal

bool mirror_journal::isReady ()
{
  bool result = (
                    true == IsValidSPtr (m_safe_volume) 
                 && true == IsValidSPtr (m_journal_volume) 
                 && true == IsValidSPtr (m_request_dispatcher) 
                 && true == m_request_dispatcher->is_ready ()
                 && 0    != m_bytes_per_sector
                 && 0    != m_bits_table_size
                 && 0    != m_journal_size
               );
  
  return result;
} // isReady

LARGE_INTEGER mirror_journal::systemSize () const
{
  LARGE_INTEGER systemSize;

  systemSize.QuadPart = m_system_size;

  return systemSize;
} // systemSize

LARGE_INTEGER mirror_journal::size () const
{
  return m_safe_volume->getVolumeSize ();
} // size

LARGE_INTEGER mirror_journal::freeSize () const
{
  return m_safe_volume->getVolumeSize ();
} // freeSize

bool mirror_journal::continueJournal ()
{
  return true;
} // continueJournal

#define COMMIT_BLOCK_SIZE  (J_ROUND_TO_ALIGN_BELOW (32*1024, m_bytes_per_sector))

bool mirror_journal::commit ()
{
DbgPrintMain (("\nmirror_journal::commit (): [0]\n"));
    bool result = false;

    if (   
           true == IsValidSPtr (m_journal_volume) 
        && true == IsValidSPtr (m_safe_volume) 
        && 0 != m_bytes_per_sector && 0 != m_bits_table_size
       )
    {
        LARGE_INTEGER    s_volSize = m_safe_volume->getVolumeSize ();
        
        LARGE_INTEGER    diskOffset;
        LARGE_INTEGER    offsetToTableArea;
        unsigned __int64 actual_table_size_by_bits = s_volSize.QuadPart / static_cast <unsigned __int64> (m_safe_volume->getBytesPerSector ());
        unsigned __int64 tableSize = J_ROUND_TO_ALIGN (m_bits_table_size, m_bytes_per_sector);
        ULONG            blockSize = static_cast <ULONG> ((COMMIT_BLOCK_SIZE > tableSize) ? tableSize : COMMIT_BLOCK_SIZE);
        unsigned char*   buffer = new unsigned char [blockSize];

        offsetToTableArea.QuadPart = m_offset_to_bits_table.QuadPart;
        diskOffset.QuadPart        = 0;

        if (NULL != buffer)
        {
            do
            {
                unsigned __int64 actual_block_size_by_bits = (actual_table_size_by_bits > (blockSize * SIZE_OF_WORD)) ? (blockSize * SIZE_OF_WORD) : actual_table_size_by_bits;
                ULONG resetLength = (tableSize > blockSize) ? blockSize : static_cast <ULONG> (tableSize);
                ULONG readLength  = static_cast <ULONG> (J_ROUND_TO_ALIGN (resetLength, m_bytes_per_sector));
                
                if (STATUS_SUCCESS == m_journal_volume->read (buffer, readLength, offsetToTableArea, NULL) && J_ROUND_TO_ALIGN (resetLength, m_bytes_per_sector) == readLength)
                {
                    result = commitBlock (m_safe_volume, m_journal_volume, diskOffset, buffer, resetLength, actual_block_size_by_bits, m_bytes_per_sector);
                }  
                else
                {
                    result = false;  
                }  

                actual_table_size_by_bits  -= readLength * SIZE_OF_WORD;
                tableSize                  -= readLength;
                offsetToTableArea.QuadPart += readLength;
                diskOffset.QuadPart        += (static_cast <unsigned __int64> (readLength)) * SIZE_OF_WORD * m_bytes_per_sector;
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
        if (true == IsValidSPtr (KLogger::Instance ()))
            KLogger::Instance ()->log (Severe, "commit () ERROR");
    }  

DbgPrintMain (("\nmirror_journal::commit (): [x] => result = %d\n", result));    
    return result;
} // commit

#define ROLLBACK_BLOCK_SIZE  (J_ROUND_TO_ALIGN_BELOW (32*1024, m_bytes_per_sector))

bool mirror_journal::rollback ()
{
DbgPrintMain (("\nmirror_journal::rollback (): [0]\n"));

#ifdef _DEBUG
    char  buf [512];
  
    if (true == IsValidSPtr (KLogger::Instance ()))
    {
        sprintf (
            buf, 
            "rollback (): sector = %d, table = %d, offset = %08x%08x, block = %d", 
            (ULONG) m_bytes_per_sector, 
            (ULONG) m_bits_table_size,
            m_offset_to_bits_table.HighPart, m_offset_to_bits_table.LowPart,
            static_cast <ULONG> ((ROLLBACK_BLOCK_SIZE > m_bits_table_size) ? m_bits_table_size : ROLLBACK_BLOCK_SIZE)
        );
        KLogger::Instance ()->log (Severe, buf);
    }
#endif // _DEBUG

    bool result = false;
    if (true == IsValidSPtr (m_journal_volume) && 0 != m_bytes_per_sector && 0 != m_bits_table_size)
    {
        LARGE_INTEGER    offsetToTableArea;
        unsigned __int64 tableSize = J_ROUND_TO_ALIGN (m_bits_table_size, m_bytes_per_sector);
        ULONG            blockSize = static_cast <ULONG> ((ROLLBACK_BLOCK_SIZE > tableSize) ? tableSize : ROLLBACK_BLOCK_SIZE);
        unsigned char*   buffer    = new unsigned char [blockSize];

        offsetToTableArea.QuadPart = m_offset_to_bits_table.QuadPart;

        if (NULL != buffer)
        {
            memset (buffer, 0, blockSize);
            do
            {
                ULONG resetLength = (tableSize > blockSize) ? blockSize : static_cast <ULONG> (tableSize);
                
                ULONG writeLength = resetLength;
                if (STATUS_SUCCESS == m_journal_volume->write (buffer, writeLength, offsetToTableArea, NULL) && resetLength == writeLength)
                    result = true;
                else
                    result = false;  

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
        if (true == IsValidSPtr (KLogger::Instance ()))
            KLogger::Instance ()->log (Severe, "rollback () ERROR");
    }    
  
DbgPrintMain (("\nmirror_journal::rollback (): [x] => result = %d\n", result));
  return result;
} // rollback


NTSTATUS mirror_journal::read (void* buffer, ULONG& numberOfBytesToRead, const LARGE_INTEGER& startingOffset, PIRP originalIrp)
{
    kassert (PASSIVE_LEVEL >= KeGetCurrentIrql());
    kassert (STATUS_INVALID_PARAMETER != is_parameters_valid (startingOffset.QuadPart, numberOfBytesToRead));
    
    if (STATUS_INVALID_PARAMETER == is_parameters_valid (startingOffset.QuadPart, numberOfBytesToRead))
        return STATUS_INVALID_PARAMETER;
        
    return m_request_dispatcher->read (*this, buffer, numberOfBytesToRead, startingOffset, originalIrp);
} // read

NTSTATUS mirror_journal::write (void* buffer, ULONG& numberOfBytesToWrite, const LARGE_INTEGER& startingOffset, PIRP originalIrp)
{
    kassert (PASSIVE_LEVEL >= KeGetCurrentIrql());
    kassert (STATUS_INVALID_PARAMETER != is_parameters_valid (startingOffset.QuadPart, numberOfBytesToWrite));

    if (STATUS_INVALID_PARAMETER == is_parameters_valid (startingOffset.QuadPart, numberOfBytesToWrite))
        return STATUS_INVALID_PARAMETER;
  
    return m_request_dispatcher->write (*this, buffer, numberOfBytesToWrite, startingOffset, originalIrp);
} // write



NTSTATUS mirror_journal::do_read (ptr_to_mask_window& _mask_window, void* buffer, ULONG& numberOfBytesToRead, const LARGE_INTEGER& startingOffset, PIRP originalIrp)
{
    block_info_t       block;
    ULONG              size;
    NTSTATUS           status     = STATUS_INSUFFICIENT_RESOURCES;
    ULONG              readedSize = 0;
    unsigned char*     buf        = static_cast <unsigned char*> (buffer);
    LARGE_INTEGER      jvol_offset;
    ptr_to_mirror_mask_window mask_window (_mask_window, ksptr::tag_static_cast ());


    block.m_presentInJournal    = false;
    block.m_diskOffset.QuadPart = startingOffset.QuadPart;
    block.m_size                = numberOfBytesToRead;
  
    do
    {
        status = mask_window->query_block_info (block);
        if (STATUS_SUCCESS == status)
        {
            if (false == block.m_presentInJournal)
            {
                size   = block.m_size;
                status = m_safe_volume->read (buf, size, block.m_diskOffset, originalIrp);
            }
            else
            {
#ifdef __JOURNAL_HISTORY__
				size   = block.m_size;

				ULONG numberOfBytesToSafeRead = size;
				unsigned char *safe_buffer = new unsigned char[numberOfBytesToSafeRead];

				status = m_safe_volume->read (safe_buffer, numberOfBytesToSafeRead, block.m_diskOffset, originalIrp);
				// _TODO_ : make proper status processing.

				if (STATUS_SUCCESS != status || numberOfBytesToSafeRead != size)
				{
DbgPrintMain(("\nmirror_journal::do_read (): numberOfBytesToSafeRead = %d; size = %d; status = %08x\n", numberOfBytesToSafeRead, size, status));
				}
					
                status = m_journal_volume->read (buf, size, svol_offset_to_jvol_offset (block.m_diskOffset, jvol_offset), originalIrp);
				
				//xorovod
				buf = xorovod(buf, size, safe_buffer, size);
				delete [] safe_buffer;
#else
				size   = block.m_size;
                status = m_journal_volume->read (buf, size, svol_offset_to_jvol_offset (block.m_diskOffset, jvol_offset), originalIrp);
#endif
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

#ifdef _DEBUG
    if (STATUS_SUCCESS != status)
        DbgPrintMain (("\nmirror_journal::do_read (): status = %08x\n", status));
#endif
    return status;    
} // do_read


unsigned char* mirror_journal::xorovod(unsigned char *data, ULONG dataSize,
							unsigned char *data2, ULONG dataSize2)
{
	kassert (dataSize == dataSize2);
	if (dataSize == dataSize2)
	{
		// _TODO_ : fast way of XORing
		for (size_t i = 0; i < dataSize; ++i)
		{
			data[i] = data[i] ^ data2[i];
		}
	}
	
	return data;
}

NTSTATUS mirror_journal::safe_read_internal(ptr_to_mirror_mask_window& mask_window, unsigned char* safe_buffer, ULONG& numberOfBytesToRead, const LARGE_INTEGER& startingOffset)
{
	NTSTATUS status = STATUS_INSUFFICIENT_RESOURCES;
	ULONG				readedSize = 0;
	ULONG				size;
	block_info_t		block;
	
	block.m_presentInJournal = false;
	block.m_diskOffset.QuadPart = startingOffset.QuadPart;
	block.m_size = numberOfBytesToRead;

	do
	{
		status = mask_window->query_block_info (block);
		if (STATUS_SUCCESS == status)
		{
			size = block.m_size;
			status = m_safe_volume->read (safe_buffer, size, block.m_diskOffset, NULL) ;
			if (STATUS_SUCCESS == status)
			{
				readedSize += size;
				if (size != block.m_size);
					break;

				safe_buffer += size;
				block.m_diskOffset.QuadPart += size;
				block.m_size = (numberOfBytesToRead - readedSize);
			}
		}
	}
	while (STATUS_SUCCESS == status && readedSize < numberOfBytesToRead);

	numberOfBytesToRead = readedSize;

	return status;
}

NTSTATUS mirror_journal::do_write (ptr_to_mask_window& _mask_window, void* buffer, ULONG& numberOfBytesToWrite, const LARGE_INTEGER& startingOffset, PIRP originalIrp)
{
    ptr_to_mirror_mask_window mask_window (_mask_window, ksptr::tag_static_cast ());

#ifdef __JOURNAL_HISTORY__
	NTSTATUS				status = STATUS_INSUFFICIENT_RESOURCES;

	//crypt buffer
	CRYPT_BUFFER (buffer, numberOfBytesToWrite);

	//Read data from safe journal.
	ULONG	numberOfBytesToRead = numberOfBytesToWrite;
	unsigned char *safe_buffer = new unsigned char[numberOfBytesToRead];
	status = m_safe_volume->read (safe_buffer, numberOfBytesToRead, startingOffset, originalIrp);

	if (STATUS_SUCCESS != status || numberOfBytesToRead != numberOfBytesToWrite)
	{
DbgPrintMain(("\nmirror_journal::do_write (): numberOfBytesToRead = %d; numberOfBytesToWrite = %d; status = %08x\n", numberOfBytesToRead, numberOfBytesToWrite, status));
	}
	unsigned char *buf = static_cast <unsigned char*> (buffer);
/*
	// Emulate reading
	block_info_t			block;
	ULONG					readedSize = 0;
	ULONG					size;
	
	block.m_presentInJournal	= false;
	block.m_diskOffset.QuadPart = startingOffset.QuadPart;
	block.m_size				= numberOfBytesToRead;
	// Read each block and take action depends on whether block is present in journal_volume or not present
	do
	{
		// _TODO_ : where does mask_windows come from? Can we assume that mask_window
		// of do_read and do_write are logically the same? So we can use it for read in @do_write?
		status = mask_window->query_block_info (block);
		if (STATUS_SUCCESS == status)
		{
			// _TODO_ : do we care about presense of the block?
			if (false == block.m_presentInJournal)
			{
				size   = block.m_size;
				status = m_journal_volume->write (buf, size, svol_offset_to_jvol_offset (block.m_diskOffset), originalIrp);

				if (STATUS_SUCCESS == status)
				{
					//_TODO_ : block.m_size or size as a parameter?
					if (false == mask_window->mark_used_block (
						block.m_diskOffset.QuadPart,
						block.m_size))
					{
						status = STATUS_INSUFFICIENT_RESOURCES;
						numberOfBytesToWrite = readedSize;
						break;
					}
				} // if (STATUS_SUCCESS == status)
			}
			else
			{
				size  = block.m_size;
				status = m_safe_volume->read (safe_buffer, size, block.m_diskOffset, originalIrp);

				status = m_journal_volume->
			}
		}
	}
	while (STATUS_SUCCESS == status && readedSize < numberOfBytesToRead);
	
DbgPrintMain(("\nmirror_journal::do_write (): safe_read_internal failed. Status = %08x",
		status));
DbgPrintMain(("\nmirror_journal::do_write (): numberOfBytesToRead = %d, numberOfBytesToWrite = %d, (Should be equal)\n",
		numberOfBytesToRead,
		numberOfBytesToWrite));
*/
	//xorovod
	
	buffer = xorovod (buf, numberOfBytesToWrite, safe_buffer, numberOfBytesToRead);
	
	//write buffer
	status = m_journal_volume->write (buffer, numberOfBytesToWrite, svol_offset_to_jvol_offset (startingOffset), originalIrp);
	
	delete [] safe_buffer;
#else 
	NTSTATUS status = m_journal_volume->write (CRYPT_BUFFER (buffer, numberOfBytesToWrite), numberOfBytesToWrite, svol_offset_to_jvol_offset (startingOffset), originalIrp);
#endif

	if (STATUS_SUCCESS == status)
    {
        if (false == mask_window->mark_used_block (startingOffset.QuadPart, numberOfBytesToWrite))
        {
            status = STATUS_INSUFFICIENT_RESOURCES;
            numberOfBytesToWrite = 0;
        }
    } // if (STATUS_SUCCESS == status)

#ifdef _DEBUG
    if (STATUS_SUCCESS != status)
        DbgPrintMain (("\nmirror_journal::do_write (): status = %08x\n", status));
#endif
	   	   
    return status;
} // do_write
           
//
// private methods
//

bool mirror_journal::commitBlock (ptr_to_safe_volume& safeVolume, ptr_to_journal_volume& journalVolume, LARGE_INTEGER diskOffset, unsigned char* table, unsigned __int64 tableSize, unsigned __int64 actual_table_size_by_bits, unsigned __int64 bytesPerSector)
{
    bool             result    = false;
    block_info_t     block;
    ULONG            blockSize = 64*1024;
    unsigned char*   buffer    = new unsigned char [blockSize];
    //unsigned __int64 diskSize  = tableSize * SIZE_OF_WORD * bytesPerSector;
    unsigned __int64 diskSize  = actual_table_size_by_bits * bytesPerSector;
    unsigned __int64 offsetTableByBits = J_ROUND_TO_ALIGN_BELOW  (diskOffset.QuadPart, bytesPerSector) / bytesPerSector;
    LARGE_INTEGER    jvol_offset;

//DbgPrintMain (("\nmirror_journal::commitBlock (): table_size = %I64d, table_size_bits = %I64d, actual_table_size_bits = %I64d\n", tableSize, tableSize * SIZE_OF_WORD, actual_table_size_by_bits));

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
#ifdef __JOURNAL_HISTORY__
						ULONG numberOfBytesToRead = ioLength;
						//_TODO_ : is it safe to new and delete memory? is it fast?
						//_TODO_ : better to use smart pointers
						unsigned char *safe_buffer = new unsigned char[numberOfBytesToRead];
						NTSTATUS status = safeVolume->read(safe_buffer, numberOfBytesToRead, block.m_diskOffset, NULL);
						
						if (STATUS_SUCCESS != status || numberOfBytesToRead != ioLength)
						{
DbgPrintMain(("\nmirror_journal::commitBlock (): numberOfBytesToRead = %d; ioLength = %d; status = %08x\n", numberOfBytesToRead, ioLength, status));
						}

						buffer = xorovod (buffer, ioLength, safe_buffer, numberOfBytesToRead);
						delete [] safe_buffer;
#endif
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
    } // if (NULL != buffer)

    return result;
} // commitBlock

NTSTATUS mirror_journal::queryBlockInfo (block_info_t& block, unsigned __int64 offsetTableByBits, unsigned char* table, unsigned __int64 tableSize, unsigned __int64 bytesPerSector)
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

unsigned char* mirror_journal::crypt_buffer (unsigned char* buffer, size_t size)
{
#ifdef CRYPT_JOURNAL_DATA
    for (size_t i = 0; i < size; ++i)
    {
        buffer [i] ^= 0x55;
    }
#endif // CRYPT_JOURNAL_DATA
    
    return buffer;
} // crypt_buffer
