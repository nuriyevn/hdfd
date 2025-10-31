
#include "limited_mask_window.h"
#include "limited_mask_table.h"

limited_mask_window::limited_mask_window (limited_mask_table* mask_table, unsigned __int64 offset, unsigned __int64 size)
    : m_do_save_table_state (false),
      m_mask_table (mask_table),
      m_offset (offset),
      m_size (size),
      m_bits_window (NULL),
      m_addr_window (NULL),
      m_usage_counter (0),
      m_is_loaded (false)
{
//DbgPrintMain (("\nlimited_mask_window::limited_mask_window (this = %08x, offset = %I64d, size = %I64d)\n", this, offset, size));
    m_bits_window = create_window (m_size);
    
#pragma message (__WARNING__ "limited_mask_window - SIZE_OF_ADDRESS_WORD = 8 bytes")
//    m_addr_window = reinterpret_cast <ULONG*> (create_window (m_size));
    m_addr_window = reinterpret_cast <unsigned __int64*> (create_window (m_size));
    
    //if (true == is_ready ())
    //{
    //    if (false == (m_is_loaded = load_window (m_bits_window, reinterpret_cast <unsigned char*> (m_addr_window), m_size, m_offset)))
    //    {
    //        destroy_window (m_bits_window);
    //        destroy_window (reinterpret_cast <unsigned char*> (m_addr_window));
    //    
    //        m_bits_window = NULL;
    //        m_addr_window = NULL;
    //    }
    //}
} // limited_mask_window

limited_mask_window::~limited_mask_window ()
{
    destroy_window (m_bits_window);
    destroy_window (reinterpret_cast <unsigned char*> (m_addr_window));
        
    m_bits_window = NULL;
    m_addr_window = NULL;
} // ~limited_mask_window

LONG limited_mask_window::acquire ()
{
    m_usage_counter.Increment ();
    return m_busy_counter.Increment ();
} // acquire

LONG limited_mask_window::release ()
{
    return m_busy_counter.Decrement ();    
} // release

LONG limited_mask_window::get_usage_count () const
{
    return m_usage_counter.Value ();
} // get_usage_count

bool limited_mask_window::load ()
{
    KLocker locker (&m_sync);
    
    if (true == is_ready () && false == m_is_loaded)
        m_is_loaded = load_window (m_bits_window, reinterpret_cast <unsigned char*> (m_addr_window), m_size, m_offset);
        
    return m_is_loaded;    
} // load

bool limited_mask_window::is_loaded () const
{
    return m_is_loaded;
} // is_loaded
    
bool limited_mask_window::is_ready () const
{
    return (
           NULL != m_bits_window
        && NULL != m_addr_window
        && 0 != m_size
    );
} // is_ready

unsigned __int64 limited_mask_window::get_offset () const
{
    return m_offset;
} // get_offset

unsigned __int64 limited_mask_window::get_size () const
{
    return m_size;
} // get_size

bool limited_mask_window::flush ()
{
    KLocker locker (&m_sync);
    
    return save_window (m_bits_window, reinterpret_cast <unsigned char*> (m_addr_window), m_size, m_offset);
} // flush

NTSTATUS limited_mask_window::query_read_block_info (block_info_t& block)
{
    KLocker locker (&m_sync);
    
    NTSTATUS         status           = STATUS_INVALID_PARAMETER;
    unsigned __int64 cluster_size     = m_mask_table->get_cluster_size ();
    unsigned __int64 bytes_per_sector = m_mask_table->get_bytes_per_sector ();
    
    //
    // change query size below cluster size
    //
    unsigned __int64 max_size = J_ROUND_TO_ALIGN_ABOVE (block.m_diskOffset.QuadPart, cluster_size) - block.m_diskOffset.QuadPart;
    unsigned __int64 size     = (block.m_size > max_size) ? max_size : block.m_size;
    
    unsigned __int64 start_index = block.m_diskOffset.QuadPart / bytes_per_sector;
    unsigned __int64 mask_size   = size / bytes_per_sector;
    
    unsigned __int64 bits_wnd_start_index = m_offset * SIZE_OF_WORD;
    unsigned __int64 bits_wnd_mask_size   = m_size * SIZE_OF_WORD; 
    
	// checking whether our chunk fully belong to the current window.
    if (start_index < bits_wnd_start_index || (bits_wnd_start_index + bits_wnd_mask_size) < (bits_wnd_start_index + mask_size))
    {
DbgPrintMain (("\nlimited_mask_window::query_read_block_info (): start_index = %I64d, mask_size = %I64d", start_index, mask_size));
        return status;
    }
    
    status = (
        JournalSupport::queryBlockInfo (block, mask_size, start_index - bits_wnd_start_index, m_bits_window, m_size, bytes_per_sector)
    );
    
    if (STATUS_SUCCESS == status && true == block.m_presentInJournal)
    {
        unsigned __int64 start_cluster  = (block.m_diskOffset.QuadPart / cluster_size);
        unsigned __int64 cluster_offset = m_addr_window [start_cluster - m_offset / m_mask_table->get_addr_cluster_size ()] * cluster_size;

        block.m_diskOffset.QuadPart     = m_mask_table->get_data_offset () + (cluster_offset + block.m_diskOffset.QuadPart % cluster_size);
    }
    
    return status;
} // query_read_block_info
    
NTSTATUS limited_mask_window::query_write_block_info (block_info_t& block)
{
//DbgPrintMain (("\nlimited_mask_window::query_write_block_info (this = %08x, offset = %I64d, size = %I64d): [0]", this, m_offset, m_size));
    KLocker locker (&m_sync);
    
    NTSTATUS         status           = STATUS_SUCCESS;
    ULONG            cluster_index    = -1;
    unsigned __int64 cluster_size     = m_mask_table->get_cluster_size ();
    unsigned __int64 bytes_per_sector = m_mask_table->get_bytes_per_sector ();
    
    //
    // change query size below cluster size
    //
    unsigned __int64 max_size = J_ROUND_TO_ALIGN_ABOVE (block.m_diskOffset.QuadPart, cluster_size) - block.m_diskOffset.QuadPart;
    unsigned __int64 size     = (block.m_size > max_size) ? max_size : block.m_size;
    
    block.m_size = static_cast <ULONG> (size);
    
    unsigned __int64 disk_offset_by_clusters = block.m_diskOffset.QuadPart / cluster_size;
    unsigned __int64 wnd_offset_by_clusters  = m_offset / m_mask_table->get_addr_cluster_size ();
    unsigned __int64 wnd_size_by_clusters    = m_size / m_mask_table->get_addr_cluster_size ();
    
    if (disk_offset_by_clusters < wnd_offset_by_clusters || (wnd_offset_by_clusters + wnd_size_by_clusters) < disk_offset_by_clusters)
    {
DbgPrintMain (("\nlimited_mask_window::query_write_block_info (): disk_offset_by_clusters = %I64d, wnd_offset_by_clusters = %I64d, wnd_size_by_clusters = %I64d", disk_offset_by_clusters, wnd_offset_by_clusters, wnd_size_by_clusters));
        return STATUS_INVALID_PARAMETER;
    }
    
    ULONG index  = static_cast <ULONG> (disk_offset_by_clusters - wnd_offset_by_clusters);
#pragma message (__WARNING__ "limited_mask_window - SIZE_OF_ADDRESS_WORD = 8 bytes")    
//    if (0 == (reinterpret_cast <ULONG*> (m_bits_window)) [index])
    if (0 == (reinterpret_cast <unsigned __int64*> (m_bits_window)) [index])
    { // new cluster
        index_pool_t::iterator i = m_index_pool.find (index);
        if (i == m_index_pool.end ())
        {
            unsigned __int64 new_cluster_index = m_mask_table->acquire_new_cluster_index ();
            if (m_mask_table->get_data_area_size () > new_cluster_index * cluster_size)
            {
                cluster_index         = static_cast <ULONG> (new_cluster_index);
                m_addr_window [index] = cluster_index;
                m_index_pool [index]  = cluster_index;
                m_do_save_table_state = true;
//DbgPrintMain (("\nlimited_mask_window::query_write_block_info () [1]: index = %u, cluster_index = %u", index, cluster_index));
            }
            else
            {
                m_mask_table->release_new_cluster_index (); // ??? rollback not available because it is not atomic operation with acquire ???
                status = STATUS_INSUFFICIENT_RESOURCES;
//DbgPrintMain (("\nlimited_mask_window::query_write_block_info () [x]: index = %u, cluster_index = %u", index, cluster_index));
            }
        }
        else
        {
            cluster_index = m_addr_window [index];
//DbgPrintMain (("\nlimited_mask_window::query_write_block_info () [2]: index = %u, cluster_index = %u", index, cluster_index));
        }
    }
    else
    { // existing cluster
        cluster_index = m_addr_window [index];
//DbgPrintMain (("\nlimited_mask_window::query_write_block_info () [3]: index = %u, cluster_index = %u", index, cluster_index));        
    }
    
    if (STATUS_SUCCESS == status)
    {
        block.m_diskOffset.QuadPart = (m_mask_table->get_data_offset () + cluster_index * cluster_size) + block.m_diskOffset.QuadPart % cluster_size;

//if (index > 128)        
//    DbgPrintMain (("\nlimited_mask_window::query_write_block_info (): disk_offset = %I64d, index = %u, cluster_index = %u", block.m_diskOffset.QuadPart, index, cluster_index));
    }

//DbgPrintMain (("\nlimited_mask_window::query_write_block_info (this = %08x, offset = %I64d, size = %I64d): [x]\n", this, m_offset, m_size));        
    return status;    
} // query_write_block_info

bool limited_mask_window::mark_used_block (unsigned __int64 disk_offset, unsigned __int64 disk_size)
{
    KLocker locker (&m_sync);
    
    unsigned __int64 start_index = disk_offset / m_mask_table->get_bytes_per_sector ();
    unsigned __int64 mask_size   = disk_size   / m_mask_table->get_bytes_per_sector (); 
    
    unsigned __int64 wnd_start_index = m_offset * SIZE_OF_WORD;
    unsigned __int64 wnd_mask_size   = m_size * SIZE_OF_WORD; 
    
    if (start_index < wnd_start_index || (wnd_start_index + wnd_mask_size) < (start_index + mask_size))
    {
DbgPrintMain (("\nlimited_mask_window::mark_used_block () ERROR: start = %I64d, size = %I64d, wnd_start = %I64d, wnd_size = %I64d", start_index, mask_size, wnd_start_index, wnd_mask_size));    
        return false;
    }
    
    JournalSupport::markUsedBlock (m_bits_window, mask_size, start_index - wnd_start_index);
    
    return true;
} // mark_used_block
    
unsigned char* limited_mask_window::create_window (unsigned __int64 size)
{
    unsigned char* window = static_cast <unsigned char*> (::ExAllocatePool (NonPagedPoolCacheAligned, size));
    
    if (NULL != window)
        memset (window, 0, size);
        
    return window;
} // create_window

void limited_mask_window::destroy_window (unsigned char* window)
{
    if (NULL != window)
        ::ExFreePool (window);
} // destroy_window

bool limited_mask_window::load_window (unsigned char* bits_window, unsigned char* addr_window, unsigned __int64 size, unsigned __int64 offset)
{
    bool          result = false;
    ULONG         length = static_cast <ULONG> (size);
    LARGE_INTEGER disk_offset;
    NTSTATUS      status;
    
    disk_offset.QuadPart = offset + m_mask_table->get_bits_offset ();
    if (STATUS_SUCCESS == (status = (m_mask_table->get_journal_volume ())->read (bits_window, length, disk_offset, NULL)))
    {
        if (size == length)
        {
            disk_offset.QuadPart = offset + m_mask_table->get_addr_offset ();
            if (STATUS_SUCCESS == (status = (m_mask_table->get_journal_volume ())->read (addr_window, length, disk_offset, NULL)))
            {
                if (size == length)
                    result = true;
            }    
        }
    }
    
    return result;
} // load_window

bool limited_mask_window::save_window (unsigned char* bits_window, unsigned char* addr_window, unsigned __int64 size, unsigned __int64 offset)
{
    bool          result = false;
    ULONG         length = static_cast <ULONG> (size);
    LARGE_INTEGER disk_offset;
    NTSTATUS      status = STATUS_SUCCESS;
    
    if (true == m_do_save_table_state)
    {
        if (STATUS_SUCCESS == (status = m_mask_table->flush_state ()))
            m_do_save_table_state = false;
        else
            return result;    
    }
    
    disk_offset.QuadPart = offset + m_mask_table->get_addr_offset ();
    if (STATUS_SUCCESS == (status = (m_mask_table->get_journal_volume ())->write (addr_window, length, disk_offset, NULL)))
    {
        if (size == length)
        {
            disk_offset.QuadPart = offset + m_mask_table->get_bits_offset ();
            if (STATUS_SUCCESS == (status = (m_mask_table->get_journal_volume ())->write (bits_window, length, disk_offset, NULL)))
            {
                if (size == length)
                    result = true;
            }
        }
    }
    
    return result;
} // save_window
