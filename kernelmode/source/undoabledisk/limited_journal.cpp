

#include "limited_journal.h"
#include "limited_mask_window.h"

#include <kclass/klogging.h>

using namespace kclass; 

limited_journal::limited_journal (ptr_to_journal_volume& journal_volume, ptr_to_safe_volume& safe_volume, unsigned __int64 system_size)
    : m_journal_volume (journal_volume),
      m_safe_volume (safe_volume),
      m_bytes_per_sector (0),
      m_system_size (system_size),
      m_safe_volume_size (0)

{
    kassert (true == IsValidSPtr (m_journal_volume));
    kassert (true == IsValidSPtr (m_safe_volume));

    if (true == IsValidSPtr (m_safe_volume) && true == IsValidSPtr (m_journal_volume))
    {
        LARGE_INTEGER s_volSize = m_safe_volume->getVolumeSize ();
        LARGE_INTEGER j_volSize = m_journal_volume->getVolumeSize ();

        m_bytes_per_sector = m_journal_volume->getBytesPerSector ();
        m_safe_volume_size = s_volSize.QuadPart;

        kassert (0 != m_bytes_per_sector);

        /////
        LARGE_INTEGER table_offset = { 0 };
        m_mask_table = ptr_to_limited_mask_table (new limited_mask_table (journal_volume, table_offset, m_system_size, m_safe_volume_size));
        
        m_request_dispatcher = ptr_to_journal_request_dispatcher (new journal_request_dispatcher (ptr_to_mask_table (m_mask_table)));
    }
} // limited_journal

#ifdef __SHRINK_LIMITED__
void limited_journal::debug(unsigned long long& bits_offset, unsigned long long& addr_offset)
{
	bits_offset = m_mask_table->get_bits_offset ();
	addr_offset = m_mask_table->get_addr_offset ();
}

NTSTATUS limited_journal::shrink (unsigned long long& shrink_size)
{
	//unsigned long long s = shrink_size;

	unsigned long long cluster_size = m_mask_table->get_cluster_size();
	shrink_size = J_ROUND_TO_ALIGN_BELOW (shrink_size, cluster_size);
DbgPrintMain(("limited_journal::shrink: shrink_size %I64d\n", shrink_size));

	NTSTATUS status = STATUS_INSUFFICIENT_RESOURCES;

	// assuming table_offset is 0. In other words, limited journal starts immediatly at the volume beginning
	LARGE_INTEGER bits_offset;
	bits_offset.QuadPart = m_mask_table->get_bits_offset ();
	
	LARGE_INTEGER addr_offset;
	addr_offset.QuadPart = m_mask_table->get_addr_offset ();

	ULONG bits_size   = static_cast <ULONG> (m_mask_table->get_bits_table_size ());

DbgPrintMain (("limited_journal::shrink(): before first read: bits_size = %I64d, bits_offset = %I64d\n"
	, bits_size, bits_offset.QuadPart));

	// reading full bits_area
	void *bits_area = new byte[static_cast <size_t>(bits_size)];
	status = m_journal_volume->read (bits_area, bits_size, bits_offset, NULL);
	if (status != STATUS_SUCCESS)
	{
DbgPrintMain (("limited_journal::shrink(): first read: bits_area = %I64d, bits_size = %I64d, bits_offset = %I64d\n",
	bits_area, bits_size, bits_offset.QuadPart));
		delete bits_area;
		return status;
	}

	// writing full bits area
	bits_offset.QuadPart  -= shrink_size;
	m_journal_volume->write (bits_area, bits_size, bits_offset, NULL);
	delete bits_area;
	if (STATUS_SUCCESS == status)
	{
DbgPrintMain (("limited_journal::shrink(): first write: bits_size = %I64d, bits_offset = %I64d\n",
	bits_size, bits_offset.QuadPart));
		return status;
	}

	bits_size   =  static_cast <ULONG> (m_mask_table->get_bits_table_size ());

DbgPrintMain (("limited_journal::shrink(): before second read: bits_size = %I64d, addr_offset = %I64d\n",
	bits_size, bits_offset.QuadPart));

	// reading full addr_area
	void *addr_area = new byte[static_cast <size_t>(bits_size)];
	status = m_journal_volume->read (addr_area, bits_size, addr_offset, NULL);
	if (status != STATUS_SUCCESS)
	{
DbgPrintMain (("limited_journal::shrink(): second read: addr_area = %I64d, bits_size = %I64d, addr_offset = %I64d\n",
	addr_area, bits_size, addr_offset.QuadPart));
		delete addr_area;
		return status;
	}	

	// writing full addr area
	addr_offset.QuadPart -= shrink_size;
	m_journal_volume->write (addr_area, bits_size, addr_offset, NULL);

DbgPrintMain (("limited_journal::shrink(): second write: addr_area = %I64d, bits_size = %I64d, addr_offset = %I64d\n",
			addr_area, bits_size, addr_offset));

	delete addr_area;
	return status;
}
#endif

limited_journal::~limited_journal ()
{

} // ~limited_journal

bool limited_journal::isReady ()
{
    return (
           NULL != m_journal_volume.get ()
        && NULL != m_safe_volume.get ()
        && 0 != m_bytes_per_sector
        && 0 != m_safe_volume_size
        && NULL != m_request_dispatcher.get ()
        && true == m_request_dispatcher->is_ready ()
    );
} // isReady
            
LARGE_INTEGER limited_journal::systemSize () const
{
    LARGE_INTEGER sys_size;
    
    sys_size.QuadPart = m_mask_table->get_system_size ();
    
    return sys_size;
} // systemSize

LARGE_INTEGER limited_journal::size () const
{
    LARGE_INTEGER data_size;
    
    data_size.QuadPart = m_mask_table->get_system_size () - m_mask_table->get_free_data_size ();
    
    return data_size;
} // size

LARGE_INTEGER limited_journal::freeSize () const
{
    LARGE_INTEGER free_data_size;
    
    free_data_size.QuadPart = m_mask_table->get_free_data_size ();
    
    return free_data_size;
} // freeSize

bool limited_journal::continueJournal ()
{
    bool result = false;
    
    if (
           true == IsValidSPtr (m_journal_volume) 
        && NULL != m_mask_table.get ()
        && true == m_mask_table->is_ready ()   
        && 0 != m_bytes_per_sector 
       )
    {
        if (STATUS_SUCCESS == m_mask_table->read_state ())
            result = true;
    }   
       
    return result;
} // continueJournal

//#define __NO_COMMIT__

#ifdef __NO_COMMIT__
bool limited_journal::commit ()
{
#pragma message (__WARNING__ "TODO limited_journal::commit () - not supported now. it call continueJournal method now!!!")    
    return continueJournal ();
} // commit
#else
bool limited_journal::commit ()
{
    kassert (PASSIVE_LEVEL >= KeGetCurrentIrql());
DbgPrintMain (("\nlimited_journal::commit (): [0]\n"));

    bool result = false;
    
    if (
           true == IsValidSPtr (m_journal_volume) 
        && true == IsValidSPtr (m_safe_volume) 
        && NULL != m_request_dispatcher.get ()
        && true == m_request_dispatcher->is_ready ()
        && true == continueJournal ()   
        && 0 != m_mask_table->get_bits_table_size ()
       )
    {
        block_info_t       block;
        ULONG              size;
        NTSTATUS           status       = STATUS_INSUFFICIENT_RESOURCES;
        unsigned __int64   cluster_size = m_mask_table->get_cluster_size ();
        unsigned char*     buf          = new unsigned char [cluster_size];
        
        if (NULL != buf)
        {
            block.m_presentInJournal    = false;
            block.m_diskOffset.QuadPart = 0;
            block.m_size                = cluster_size;
            
            do
            {
                //block_info_t resultBlock = block;
                //status = m_request_dispatcher->query_read_block_info (resultBlock);
                
                request_info_t*     request_info;
                ptr_to_mask_window  mask_window;
                
                status = 
                    m_request_dispatcher->acquire_mask_window (
                        journal_request_dispatcher::request_type_read, 
                        block.m_size, 
                        block.m_diskOffset, 
                        request_info, 
                        mask_window
                    );
                
                if (STATUS_SUCCESS != status)
                    break;
                
                ptr_to_limited_mask_window limited_mask_window (mask_window, ksptr::tag_static_cast ());
                
                block_info_t resultBlock = block;    
                status = limited_mask_window->query_read_block_info (resultBlock);
                m_request_dispatcher->release_mask_window (request_info, mask_window);
                
                if (STATUS_SUCCESS == status)
                {
                    block.m_size = resultBlock.m_size;
                    size         = resultBlock.m_size;
                    
                    if (true == resultBlock.m_presentInJournal)
                    {
                        status = m_journal_volume->read (buf, size, resultBlock.m_diskOffset, NULL);
                        if (STATUS_SUCCESS == status)
                            status = m_safe_volume->write (buf, size, block.m_diskOffset, NULL);
                    }  
                    
                    if (STATUS_SUCCESS == status)
                    {
                        if (size != block.m_size)
                        {
                            status = STATUS_INSUFFICIENT_RESOURCES;
                            break;
                        }  
                        
                        block.m_diskOffset.QuadPart += size;
                        block.m_size                 = cluster_size;
                        
                        if (block.m_size > (m_safe_volume_size - block.m_diskOffset.QuadPart))
                            block.m_size = static_cast <ULONG> (m_safe_volume_size - block.m_diskOffset.QuadPart);
                    } // if (STATUS_SUCCESS == status)
                } // if (STATUS_SUCCESS == status)
            }
            while (STATUS_SUCCESS == status && block.m_diskOffset.QuadPart < m_safe_volume_size);
        
            delete[] buf;
        } // if (NULL != buf)
        
        result = (STATUS_SUCCESS == status);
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
#endif      
    }

DbgPrintMain (("\nlimited_journal::commit (): [x] => result = %d\n", result));

    return result;
} // commit
#endif // __NO_COMMIT__

bool limited_journal::rollback ()
{
#define ROLLBACK_BLOCK_SIZE  (J_ROUND_TO_ALIGN_BELOW (32*1024, m_bytes_per_sector))

    kassert (PASSIVE_LEVEL >= KeGetCurrentIrql());
  
DbgPrintMain (("\nlimited_journal::rollback (): [0]\n"));

    bool result = false;
    
    if (
           true == IsValidSPtr (m_journal_volume) 
        && NULL != m_mask_table.get ()
        && true == m_mask_table->is_ready ()   
        && 0 != m_bytes_per_sector 
        && 0 != m_mask_table->get_bits_table_size ()
       )
    {
        LARGE_INTEGER    offsetToTableArea;
        unsigned __int64 tableSize = J_ROUND_TO_ALIGN (m_mask_table->get_bits_table_size (), m_bytes_per_sector);
        ULONG            blockSize = static_cast <ULONG> ((ROLLBACK_BLOCK_SIZE > tableSize) ? tableSize : ROLLBACK_BLOCK_SIZE);
        unsigned char*   buffer    = new unsigned char [blockSize];
    
        offsetToTableArea.QuadPart = m_mask_table->get_bits_offset ();
    
        if (NULL != buffer)
        {
            memset (buffer, 0, blockSize);
            do
            {
                ULONG resetLength = static_cast <ULONG> ((tableSize > blockSize) ? blockSize : tableSize);
        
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
            {
                m_mask_table->reset_state ();
                if (STATUS_SUCCESS == m_mask_table->flush_state ())
                    result = true;
                else
                    result = false;
            }
        } // if (NULL != buffer)
    } // if (true == IsValidSPtr (m_journalVolume) && 0 != m_bytesPerSector && 0 != m_tableSize)
  
    if (false == result)
    {
#if (!_USER_MODE_ && !_CONSOLE && !_WINDOWS)   
        if (true == IsValidSPtr (KLogger::Instance ()))
            KLogger::Instance ()->log (Severe, "rollback () ERROR");
#endif      
    }    
  
DbgPrintMain (("\nlimited_journal::rollback (): [x] => result = %d\n", result));
    return result;
} // rollback

NTSTATUS  limited_journal::read (void* buffer, ULONG& numberOfBytesToRead, const LARGE_INTEGER& startingOffset, PIRP originalIrp)
{
    kassert (PASSIVE_LEVEL >= KeGetCurrentIrql());
    kassert (STATUS_INVALID_PARAMETER != is_parameters_valid (startingOffset.QuadPart, numberOfBytesToRead));
    
    if (STATUS_INVALID_PARAMETER == is_parameters_valid (startingOffset.QuadPart, numberOfBytesToRead))
        return STATUS_INVALID_PARAMETER;
    
    return m_request_dispatcher->read (*this, buffer, numberOfBytesToRead, startingOffset, originalIrp);;
} // read

NTSTATUS  limited_journal::write (void* buffer, ULONG& numberOfBytesToWrite, const LARGE_INTEGER& startingOffset, PIRP originalIrp)
{
    kassert (PASSIVE_LEVEL >= KeGetCurrentIrql());
    kassert (STATUS_INVALID_PARAMETER != is_parameters_valid (startingOffset.QuadPart, numberOfBytesToWrite));

    if (STATUS_INVALID_PARAMETER == is_parameters_valid (startingOffset.QuadPart, numberOfBytesToWrite))
    {
DbgPrintMain (("\nlimited_journal::write (): invalid parameters off = %I64d, size %u\n", startingOffset.QuadPart, numberOfBytesToWrite));
        return STATUS_INVALID_PARAMETER;
    }
    
    return m_request_dispatcher->write (*this, buffer, numberOfBytesToWrite, startingOffset, originalIrp);
} // write

NTSTATUS  limited_journal::do_read (ptr_to_mask_window& _mask_window, void* buffer, ULONG& numberOfBytesToRead, const LARGE_INTEGER& startingOffset, PIRP originalIrp)
{
    ptr_to_limited_mask_window mask_window (_mask_window, ksptr::tag_static_cast ());
    
    NTSTATUS         status     = STATUS_INSUFFICIENT_RESOURCES;
    block_info_t     block;
    ULONG            size;
    ULONG            readSize = 0;
    unsigned char*   buf      = static_cast <unsigned char*> (buffer);
  
    originalIrp = NULL;
  
    block.m_presentInJournal    = false;
    block.m_diskOffset.QuadPart = startingOffset.QuadPart;
    block.m_size                = numberOfBytesToRead;
  
    do
    {
        block_info_t resultBlock = block;
        status = mask_window->query_read_block_info (resultBlock);
        if (STATUS_SUCCESS == status)
        {
            block.m_size = resultBlock.m_size;
            size         = resultBlock.m_size;
      
            if (false == resultBlock.m_presentInJournal)
                status = m_safe_volume->read (buf, size, resultBlock.m_diskOffset, originalIrp);
            else
                status = m_journal_volume->read (buf, size, resultBlock.m_diskOffset, originalIrp);
      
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
} // do_read

NTSTATUS  limited_journal::do_write (ptr_to_mask_window& _mask_window, void* buffer, ULONG& numberOfBytesToWrite, const LARGE_INTEGER& startingOffset, PIRP originalIrp)
{
    ptr_to_limited_mask_window mask_window (_mask_window, ksptr::tag_static_cast ());
    
    NTSTATUS           status     = STATUS_INSUFFICIENT_RESOURCES;
    block_info_t       block;
    ULONG              size;
    ULONG              wroteSize  = 0;
    unsigned char*     buf        = static_cast <unsigned char*> (buffer);
  
    originalIrp = NULL;
  
    block.m_presentInJournal    = false;
    block.m_diskOffset.QuadPart = startingOffset.QuadPart;
    block.m_size                = numberOfBytesToWrite;
  
    do
    {
        block_info_t resultBlock = block;
        status = mask_window->query_write_block_info (resultBlock);
        if (STATUS_SUCCESS == status)
        {
            block.m_size = resultBlock.m_size;
            size         = resultBlock.m_size;

            status = m_journal_volume->write (buf, size, resultBlock.m_diskOffset, originalIrp);
            if (STATUS_SUCCESS == status)
            {
                if (false == mask_window->mark_used_block (block.m_diskOffset.QuadPart, size))
                {
//DbgPrintMain (("\nlimited_journal::write (): markMovedBlock ERROR\n"));        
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
    
    if (STATUS_SUCCESS == status && 0 != wroteSize)
    {
        if (true == mask_window->flush ())
            numberOfBytesToWrite = wroteSize;
        else
            status = STATUS_INSUFFICIENT_RESOURCES;    
    }
    else
    {
DbgPrintMain (("\nlimited_journal::write () ERROR: status = %08x, numberOfBytesToWrite = %08x, wroteSize = %08x\n", status, numberOfBytesToWrite, wroteSize));
    }

//DbgPrintMain (("\nwrite () [x]: status = %08x, numberOfBytesToWrite = %u", status, numberOfBytesToWrite)); 
DbgPrintMain (("\nwrite () [x]: status = %08x, startingOffset.QuadPart = %I64d, numberOfBytesToWrite = %u\n", status, startingOffset.QuadPart, numberOfBytesToWrite));

#define BYTES_COUNT 4096
#define HEX_SIZE BYTES_COUNT * 5

if (startingOffset.QuadPart == 3232960512LL)
{
	unsigned char *b = new unsigned char[numberOfBytesToWrite];
	
	RtlCopyMemory(b, buf, numberOfBytesToWrite);

	string hex;
	kclass::bin2hex(b, numberOfBytesToWrite, hex);

DbgPrintMain( ("\nwrite() : data = \n"));
	
	int i_count = J_ROUND_TO_ALIGN(numberOfBytesToWrite, 512) / 512;

	for (int i = 0; i < i_count; i++)
		DbgPrintMain(("%s", hex.c_str() + i * 512));

DbgPrintMain(("\n"));

	    
	delete b;	
}

    return status;    
} // do_write