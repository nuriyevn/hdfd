
#include "mirror_mask_table.h"
#include "mirror_mask_window.h"

#include "journalsupport.h"

using namespace kclass; 

#define __USE_MASK_WINDOWS_CACHE__

mirror_mask_table::mirror_mask_table (ptr_to_journal_volume& journal_volume, const LARGE_INTEGER& offset_to_bits_table, unsigned __int64 bits_table_size)
    : m_journal_volume (journal_volume),
      m_offset_to_bits_table (offset_to_bits_table),
      m_bits_table_size (bits_table_size),
      m_bytes_per_sector (journal_volume->getBytesPerSector ())
{

} // mirror_mask_table

mirror_mask_table::~mirror_mask_table ()
{

} // ~mirror_mask_table

bool mirror_mask_table::is_ready () const
{
    return (
        NULL != m_journal_volume.get ()
        && 0 != m_bytes_per_sector
        && 0 != m_bits_table_size
    );
} // is_ready

ptr_to_journal_volume mirror_mask_table::get_journal_volume ()
{
    return m_journal_volume;
} // get_journal_volume

unsigned __int64 mirror_mask_table::get_offset () const
{
    return m_offset_to_bits_table.QuadPart;
} // get_offset

unsigned __int64 mirror_mask_table::get_size () const
{
    return m_bits_table_size;
} // get_size

unsigned __int64 mirror_mask_table::get_bytes_per_sector () const
{
    return m_bytes_per_sector;
} // get_bytes_per_sector

ptr_to_mask_window mirror_mask_table::acquire_mask_window (unsigned __int64 disk_offset, unsigned __int64 disk_size)
{
//    KLocker locker (&m_sync);
    
    ptr_to_mirror_mask_window result_window;
    
    unsigned __int64 mask_offset = disk_offset2mask_offset (disk_offset);
    unsigned __int64 mask_size   = disk_size2mask_size (disk_offset, disk_size);
    
//#ifdef _DEBUG
//if (0 == (m_mask_windows.size () % 8))
//    DbgPrintMain (("\nmirror_mask_table::acquire_mask_window (): windows count = %d\n", m_mask_windows.size ()));
//#endif     
    
    for (windows_list_t::iterator i = m_mask_windows.begin (); i != m_mask_windows.end (); ++i)
    {
        cross_type_t cross_type = get_cross_type (*(*i), disk_offset, disk_size);
        if (cross_type_internal == cross_type)
        {
            result_window = (*i);
            result_window->acquire ();
            break;
        }
        else if (cross_type_external == cross_type)
        {
DbgPrintMain ((
    "\nmirror_mask_table::acquire_mask_window (): cross_type_external == cross_type, s = %d, do = %I64d, ds = %I64d, do = %I64d, ds = %I64d\n", 
    m_mask_windows.size (), 
    (*i)->get_offset (), (*i)->get_size (), 
    mask_offset, mask_size
));
            return ptr_to_mirror_mask_window (); // error INSUFFICIENT RESOURCES
            //result_window = (*i);
            //if (false == result_window->expand_window (mask_offset, mask_size))
            //    return ptr_to_mirror_mask_window (); // error INSUFFICIENT RESOURCES
            //break;
        }
    } // for (...)
    
    if (NULL == result_window.get ())
    {
        //if (128 <= m_mask_windows.size ())
        //    m_mask_windows.pop_front ();
        
        //result_window = ptr_to_mirror_mask_window (new mirror_mask_window (shared_from_this<mirror_mask_table, alloc_new<mirror_mask_table> > (), mask_offset, mask_size));
        //__asm { int 3h };
        //result_window = ptr_to_mirror_mask_window (new mirror_mask_window (this, mask_offset, mask_size));
        result_window = ptr_to_mirror_mask_window (get_from_cache (mask_offset, mask_size), ksptr::tag_static_cast ());
        if (NULL == result_window.get () || false == result_window->is_ready ())
        {
            result_window = ptr_to_mirror_mask_window (); // error INSUFFICIENT RESOURCES
        }
        else
        {
            m_mask_windows.push_back (result_window);
            result_window->acquire ();
        }
    }
    
    return result_window;
} // acquire_mask_window

void mirror_mask_table::release_mask_window (ptr_to_mask_window& mask_window)
{
    if (NULL == mask_window.get ())
        return;
        
//    KLocker locker (&m_sync);
    
    if (0 == mask_window->release ())
    {
//#ifdef _DEBUG
//        size_t size1 = m_mask_windows.size ();
//        m_mask_windows.remove (mask_window);
//        size_t size2 = m_mask_windows.size ();
//        DbgPrintMain (("\nmirror_mask_table::release_mask_window (): s1 = %d, s2 = %d, mask = %08x\n", size1, size2, mask_window.get ()));        
//#else    
        //m_mask_windows.remove (ptr_to_mirror_mask_window (mask_window, ksptr::tag_static_cast ()));
        move_to_cache (mask_window);
//#endif        
    }
} // release_mask_window

unsigned __int64 mirror_mask_table::disk_offset2mask_sector_index (unsigned __int64 disk_offset)
{
    unsigned __int64 bits_index   = disk_offset / m_bytes_per_sector;
    unsigned __int64 bytes_index  = bits_index / SIZE_OF_WORD;
    unsigned __int64 sector_index = bytes_index / m_bytes_per_sector;
    
    return sector_index;
} // disk_offset2mask_sector_index

unsigned __int64 mirror_mask_table::disk_size2mask_sector_count (unsigned __int64 disk_offset, unsigned __int64 disk_size)
{
    unsigned __int64 start_sector = disk_offset2mask_sector_index (disk_offset);
    unsigned __int64 end_sector   = disk_offset2mask_sector_index (disk_offset + disk_size);
    
    return (end_sector - start_sector) + 1;
} // disk_size2mask_sector_count

unsigned __int64 mirror_mask_table::disk_offset2mask_offset (unsigned __int64 disk_offset)
{
    return disk_offset2mask_sector_index (disk_offset) * m_bytes_per_sector;
} // disk_offset2mask_offset

unsigned __int64 mirror_mask_table::disk_size2mask_size (unsigned __int64 disk_offset, unsigned __int64 disk_size)
{
    return disk_size2mask_sector_count (disk_offset, disk_size) * m_bytes_per_sector;
} // disk_size2mask_size

mirror_mask_table::cross_type_t mirror_mask_table::get_cross_type (unsigned __int64 disk_offset1, unsigned __int64 disk_size1, unsigned __int64 disk_offset2, unsigned __int64 disk_size2)
{
    unsigned __int64 mask_offset1  = disk_offset2mask_offset (disk_offset1);
    unsigned __int64 mask_size1    = disk_size2mask_size (disk_offset1, disk_size1);
    
    unsigned __int64 mask_offset2  = disk_offset2mask_offset (disk_offset2);
    unsigned __int64 mask_size2    = disk_size2mask_size (disk_offset2, disk_size2);

#ifdef _DEBUG
    cross_type_t cross_type = get_cross_type_mask (mask_offset1, mask_size1, mask_offset2, mask_size2);
    
    if (cross_type_external == cross_type)
    {
        DbgPrintMain ((
            "\nmirror_mask_table::get_cross_type (): do = %I64d, ds = %I64d, do = %I64d, ds = %I64d", 
            disk_offset1, disk_size1, 
            disk_offset2, disk_size2
        ));
        DbgPrintMain ((
            "\nmirror_mask_table::get_cross_type (): mo = %I64d, ms = %I64d, mo = %I64d, ms = %I64d\n", 
            mask_offset1, mask_size1, 
            mask_offset2, mask_size2
        ));
    }
    
    return cross_type;
#else    
    return get_cross_type_mask (mask_offset1, mask_size1, mask_offset2, mask_size2);
#endif    
} // get_cross_type

mirror_mask_table::cross_type_t mirror_mask_table::get_cross_type (const mirror_mask_window& mask_window, unsigned __int64 disk_offset, unsigned __int64 disk_size)
{
    unsigned __int64 mask_offset1  = mask_window.get_offset ();
    unsigned __int64 mask_size1    = mask_window.get_size ();
    
    unsigned __int64 mask_offset2  = disk_offset2mask_offset (disk_offset);
    unsigned __int64 mask_size2    = disk_size2mask_size (disk_offset, disk_size);
    
    return get_cross_type_mask (mask_offset1, mask_size1, mask_offset2, mask_size2);
} // get_cross_type

mirror_mask_table::cross_type_t mirror_mask_table::get_cross_type_mask (unsigned __int64 mask_offset1, unsigned __int64 mask_size1, unsigned __int64 mask_offset2, unsigned __int64 mask_size2)
{
    if ( 
           (mask_offset1 <= mask_offset2 && (mask_offset1 + mask_size1) > mask_offset2)
        || (mask_offset2 <= mask_offset1 && (mask_offset2 + mask_size2) > mask_offset1)
       )
    {  
        if (mask_offset1 <= mask_offset2 && (mask_offset1 + mask_size1) >= (mask_offset2 + mask_size2))
            return cross_type_internal;
        return cross_type_external;
    }   
       
    return cross_type_none;
} // get_cross_type

#ifndef __USE_MASK_WINDOWS_CACHE__
void mirror_mask_table::move_to_cache (ptr_to_mask_window& mask_window)
{
    m_mask_windows.remove (ptr_to_mirror_mask_window (mask_window, ksptr::tag_static_cast ()));
} // move_to_cache

ptr_to_mask_window mirror_mask_table::get_from_cache (unsigned __int64 mask_offset, unsigned __int64 mask_size)
{
    return ptr_to_mask_window (new mirror_mask_window (this, mask_offset, mask_size));
} // get_from_cache
#else
void mirror_mask_table::move_to_cache (ptr_to_mask_window& mask_window)
{
    ptr_to_mirror_mask_window mirror_mask_window (mask_window, ksptr::tag_static_cast ());
    
    m_mask_windows.remove (mirror_mask_window);
    
    windows_list_t::iterator i;
    
    if (128 <= m_mask_windows_cache.size ())
    { // cleanup_cache
        windows_list_t::iterator   result_i = m_mask_windows_cache.begin ();
        for (i = m_mask_windows_cache.begin (); i != m_mask_windows_cache.end (); ++i)
        {
            if ((*i)->get_usage_count () <= (*result_i)->get_usage_count ())
                result_i = i;
        }
        
        if (result_i != m_mask_windows_cache.end ())
            m_mask_windows.erase (result_i);
    } // cleanup_cache
    
    for (i = m_mask_windows_cache.begin (); i != m_mask_windows_cache.end (); ++i)
    {
        if (mirror_mask_window->get_offset () < (*i)->get_offset ())
            break;
    }
    
    m_mask_windows_cache.insert (i, mirror_mask_window);
    
//DbgPrintMain (("\nmirror_mask_table::move_to_cache (): cache_size %u\n", m_mask_windows_cache.size ()));
} // move_to_cache

ptr_to_mask_window mirror_mask_table::get_from_cache (unsigned __int64 mask_offset, unsigned __int64 mask_size)
{
    ptr_to_mirror_mask_window result;
    
    for (windows_list_t::iterator i = m_mask_windows_cache.begin (); i != m_mask_windows_cache.end (); )
    {
        cross_type_t cross_type = get_cross_type_mask ((*i)->get_offset (), (*i)->get_size (), mask_offset, mask_size);
        
        if (cross_type_internal == cross_type)
        {
            result = (*i);
            m_mask_windows.erase (i);
            break;
        }
        else if (cross_type_external == cross_type)
        {
            m_mask_windows.erase (i);
            i = m_mask_windows_cache.begin ();
            continue;
        }
        
        ++i;
    } // for (...)
    
    if (NULL == result.get ())
        result = ptr_to_mirror_mask_window (new mirror_mask_window (this, mask_offset, mask_size));
        
    return result;    
} // get_from_cache
#endif // __USE_MASK_WINDOWS_CACHE__