
#include "mirror_mask_window.h"

//mirror_mask_window::mirror_mask_window (ptr_to_mirror_mask_table& mask_table, unsigned __int64 offset, unsigned __int64 size)
mirror_mask_window::mirror_mask_window (mirror_mask_table* mask_table, unsigned __int64 offset, unsigned __int64 size)
    : m_mask_table (mask_table),
      m_offset (offset),
      m_size (size),
      m_window (NULL),
      m_usage_counter (0),
      m_is_loaded (false)
{
    m_window = create_window (m_size);
    //if (NULL != m_window)
    //{
    //    if (false == (m_is_loaded = load_window (m_window, m_size, m_offset)))
    //    {
    //        destroy_window (m_window);
    //        m_window = NULL;
    //    }
    //}
} // mirror_mask_window

mirror_mask_window::~mirror_mask_window ()
{
    destroy_window (m_window);
        
    m_window = NULL;
} // ~mirror_mask_window

LONG mirror_mask_window::acquire ()
{
    m_usage_counter.Increment ();
    return m_busy_counter.Increment ();
} // acquire

LONG mirror_mask_window::release ()
{
    return m_busy_counter.Decrement ();
} // release

LONG mirror_mask_window::get_usage_count () const
{
    return m_usage_counter.Value ();
} // get_usage_count

bool mirror_mask_window::load ()
{
    KLocker locker (&m_sync);
    
    if (true == is_ready () && false == m_is_loaded)
        m_is_loaded = load_window (m_window, m_size, m_offset);
        
    return m_is_loaded;    
} // load

bool mirror_mask_window::is_loaded () const
{
    return m_is_loaded;
} // is_loaded

bool mirror_mask_window::is_ready () const
{
    return (
        NULL != m_window
        && 0 != m_size
    );
} // is_ready

unsigned __int64 mirror_mask_window::get_offset () const
{
    return m_offset;
} // get_offset

unsigned __int64 mirror_mask_window::get_size () const
{
    return m_size;
} // get_size

bool mirror_mask_window::expand_window (unsigned __int64 offset, unsigned __int64 size)
{
    KLocker locker (&m_sync);
    
    // kassert (size >= m_size && (offset + size) >= (m_offset + m_size));
    unsigned __int64 new_offset = (m_offset > offset) ? offset : m_offset;
    unsigned __int64 new_size   = ((m_offset + m_size) > (offset + size)) ? ((m_offset + m_size) - new_offset) : ((offset + size) - new_offset);
    
    bool           result = false;
    unsigned char* window = create_window (new_size);
    
    if (NULL != window)
    {
        if (true == load_window (window, new_size, new_offset))
        {
            memcpy (window + static_cast<size_t> (m_offset - new_offset), m_window, static_cast<size_t> (m_size));
            
            destroy_window (m_window);
            
            m_offset = new_offset;
            m_window = window;
            m_size   = new_size;
            
            result = true;
        }
        else
        {
            destroy_window (window);
        }
    } // if (NULL != window)
    
    return result;
} // expand_window

NTSTATUS mirror_mask_window::query_block_info (block_info_t& block)
{
    KLocker locker (&m_sync);
    
    unsigned __int64 start_index = block.m_diskOffset.QuadPart / m_mask_table->get_bytes_per_sector ();
    unsigned __int64 mask_size   = block.m_size / m_mask_table->get_bytes_per_sector ();     
    
    unsigned __int64 wnd_start_index = m_offset * SIZE_OF_WORD;
    unsigned __int64 wnd_mask_size   = m_size * SIZE_OF_WORD; 
    
    if (start_index < wnd_start_index || (wnd_start_index + wnd_mask_size) < (start_index + mask_size))
        return STATUS_INVALID_PARAMETER;
    
    return (
        JournalSupport::queryBlockInfo (block, mask_size, start_index - wnd_start_index, m_window, m_size, m_mask_table->get_bytes_per_sector ())
    );
} // query_block_info

bool mirror_mask_window::mark_used_block (unsigned __int64 disk_offset, unsigned __int64 disk_size)
{
    KLocker locker (&m_sync);
    
    unsigned __int64 start_index = disk_offset / m_mask_table->get_bytes_per_sector ();
    unsigned __int64 mask_size   = disk_size   / m_mask_table->get_bytes_per_sector (); 
    
    unsigned __int64 wnd_start_index = m_offset * SIZE_OF_WORD;
    unsigned __int64 wnd_mask_size   = m_size * SIZE_OF_WORD; 
    
    if (start_index < wnd_start_index || (wnd_start_index + wnd_mask_size) < (start_index + mask_size))
        return false;
    
    JournalSupport::markUsedBlock (m_window, mask_size, start_index - wnd_start_index);
    
    return save_window (m_window, m_size, m_offset);
} // mark_used_block

unsigned char* mirror_mask_window::create_window (unsigned __int64 size)
{
    unsigned char* window = static_cast <unsigned char*> (::ExAllocatePool (NonPagedPoolCacheAligned, size));
    
    if (NULL != window)
        memset (window, 0, size);
        
    return window;
} // create_window

void mirror_mask_window::destroy_window (unsigned char* window)
{
    if (NULL != window)
        ::ExFreePool (window);
} // destroy_window

bool mirror_mask_window::load_window (unsigned char* window, unsigned __int64 size, unsigned __int64 offset)
{
    bool          result = false;
    ULONG         length = static_cast <ULONG> (size);
    LARGE_INTEGER disk_offset;
    NTSTATUS      status;
    
    disk_offset.QuadPart = offset + m_mask_table->get_offset ();
    
    if (STATUS_SUCCESS == (status = (m_mask_table->get_journal_volume ())->read (window, length, disk_offset, NULL)))
    {
        if (size == length)
            result = true;
    }
    
    return result;
} // load_window

bool mirror_mask_window::save_window (unsigned char* window, unsigned __int64 size, unsigned __int64 offset)
{
    bool          result = false;
    ULONG         length = static_cast <ULONG> (size);
    LARGE_INTEGER disk_offset;
    NTSTATUS      status;
    
    disk_offset.QuadPart = offset + m_mask_table->get_offset ();
    
    if (STATUS_SUCCESS == (status = (m_mask_table->get_journal_volume ())->write (window, length, disk_offset, NULL)))
    {
        if (size == length)
            result = true;
    }
    
    return result;
} // save_window
