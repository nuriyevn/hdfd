
#include "limited_mask_table.h"
#include "limited_mask_window.h"

#include "journalsupport.h"

using namespace kclass; 


#pragma message (__WARNING__ "limited_mask_table - SIZE_OF_ADDRESS_WORD = 8 bytes")

//#define SIZE_OF_ADDRESS_WORD        (sizeof (ULONG))
//#define SIZE_OF_ADDRESS_WORD        (sizeof (limited_mask_table::State::m_index_of_free_cluster))
#define SIZE_OF_ADDRESS_WORD        (sizeof (unsigned __int64))
#define SIZE_OF_CLUSTER_BY_SECTORS  (SIZE_OF_ADDRESS_WORD * SIZE_OF_WORD)

#define __USE_MASK_WINDOWS_CACHE__

limited_mask_table::limited_mask_table (ptr_to_journal_volume& journal_volume, const LARGE_INTEGER& offset_to_table, unsigned __int64 max_journal_size, unsigned __int64 safe_volume_size)
    : m_is_ready (true),
      m_journal_volume (journal_volume),
      m_offset_to_table (offset_to_table),
      m_max_journal_size (max_journal_size),
      m_safe_volume_size (safe_volume_size),
      m_bytes_per_sector (journal_volume->getBytesPerSector ())
{
DbgPrintMain (("\nlimited_mask_table::limited_mask_table (max_size = %I64d, safe_size = %I64d): [0]", max_journal_size, safe_volume_size));

    kassert (true == IsValidSPtr (m_journal_volume));
    kassert (0 != m_bytes_per_sector);  
    
    if (true != IsValidSPtr (m_journal_volume) || 0 == m_bytes_per_sector)
    {
DbgPrintMain (("\nlimited_mask_table::limited_mask_table (): [x1]\n"));    
        return;
    }

    m_cluster_size      = SIZE_OF_CLUSTER_BY_SECTORS * m_bytes_per_sector;
    m_bits_table_size   = 
        J_ROUND_TO_ALIGN (
            (
                J_ROUND_TO_ALIGN (
                    m_safe_volume_size / m_bytes_per_sector, static_cast <unsigned __int64> (SIZE_OF_WORD)
                ) 
                / 
                static_cast <unsigned __int64> (SIZE_OF_WORD)
            ), 
            static_cast <unsigned __int64> (SIZE_OF_ADDRESS_WORD)
        );
    m_addr_table_size   = m_bits_table_size;
    m_control_area_size = J_ROUND_TO_ALIGN (sizeof (State), m_bytes_per_sector);

DbgPrintMain (("\nlimited_mask_table::limited_mask_table (): [1] cluster_size = %I64d bits_table_size = %I64d addr_table_size = %I64d control_area_size = %I64d", m_cluster_size, m_bits_table_size, m_addr_table_size, m_control_area_size));
    
    if ((m_control_area_size + m_bits_table_size + m_addr_table_size + m_cluster_size) <= m_max_journal_size)
    {
DbgPrintMain (("\nlimited_mask_table::limited_mask_table (): [2]"));

        m_data_area_size    = J_ROUND_TO_ALIGN_BELOW ((m_max_journal_size - m_bits_table_size - m_addr_table_size - m_control_area_size), m_cluster_size);
        m_full_journal_size = (
              J_ROUND_TO_ALIGN (m_control_area_size, m_bytes_per_sector)
            + J_ROUND_TO_ALIGN (m_data_area_size, m_bytes_per_sector)   
            + J_ROUND_TO_ALIGN (m_bits_table_size, m_bytes_per_sector) 
            + J_ROUND_TO_ALIGN (m_addr_table_size, m_bytes_per_sector)
        );
        
        m_offset_to_control_area.QuadPart = m_offset_to_table.QuadPart;
        m_offset_to_data_area.QuadPart    = m_offset_to_control_area.QuadPart + J_ROUND_TO_ALIGN (m_control_area_size, m_bytes_per_sector);
        m_offset_to_bits_table.QuadPart   = m_offset_to_data_area.QuadPart + J_ROUND_TO_ALIGN (m_data_area_size, m_bytes_per_sector);
        m_offset_to_addr_table.QuadPart   = m_offset_to_bits_table.QuadPart + J_ROUND_TO_ALIGN (m_bits_table_size, m_bytes_per_sector);
    
        if (m_full_journal_size <= m_max_journal_size)
            m_is_ready = true;
    }

DbgPrintMain (("\nlimited_mask_table::limited_mask_table (ready = %u): [x]\n", m_is_ready));
} // limited_mask_table

limited_mask_table::~limited_mask_table ()
{

} // ~limited_mask_table

bool limited_mask_table::is_ready () const
{
    return m_is_ready;
} // is_ready

ptr_to_mask_window limited_mask_table::acquire_mask_window (unsigned __int64 disk_offset, unsigned __int64 disk_size)
{
    ptr_to_limited_mask_window result_window;
    
    unsigned __int64 mask_offset = disk_offset2mask_offset (disk_offset);
    unsigned __int64 mask_size   = disk_size2mask_size (disk_offset, disk_size);
    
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
///////////////////////////        
DbgPrintMain ((
    "\nlimited_mask_table::acquire_mask_window (): cross_type_external == cross_type, s = %d, do = %I64d, ds = %I64d, do = %I64d, ds = %I64d\n", 
    m_mask_windows.size (), 
    (*i)->get_offset (), (*i)->get_size (), 
    mask_offset, mask_size
));
///////////////////////////
            return ptr_to_limited_mask_window (); // error INSUFFICIENT RESOURCES
        }        
    } // for (...)
    
    if (NULL == result_window.get ())
    {
        result_window = ptr_to_limited_mask_window (get_from_cache (mask_offset, mask_size), ksptr::tag_static_cast ());
        if (NULL == result_window.get () || false == result_window->is_ready ())
        {
            result_window = ptr_to_limited_mask_window (); // error INSUFFICIENT RESOURCES
        }
        else
        {
            m_mask_windows.push_back (result_window);
            result_window->acquire ();
        }
    }
    
    return result_window;
} // acquire_mask_window

void limited_mask_table::release_mask_window (ptr_to_mask_window& mask_window)
{
    if (NULL == mask_window.get ())
        return;
        
    if (0 == mask_window->release ())
        move_to_cache (mask_window);
} // release_mask_window

unsigned __int64 limited_mask_table::get_system_size () const
{
    return 
          J_ROUND_TO_ALIGN (m_control_area_size, m_bytes_per_sector)
        + J_ROUND_TO_ALIGN (m_data_area_size, m_bytes_per_sector)   
        + J_ROUND_TO_ALIGN (m_bits_table_size, m_bytes_per_sector) 
        + J_ROUND_TO_ALIGN (m_addr_table_size, m_bytes_per_sector);
} // get_system_size

unsigned __int64 limited_mask_table::get_free_data_size () const
{
    return m_data_area_size - m_state.m_index_of_free_cluster * m_cluster_size;
} // get_free_data_size

ptr_to_journal_volume limited_mask_table::get_journal_volume ()
{
    return m_journal_volume;
} // get_journal_volume

unsigned __int64 limited_mask_table::get_bits_offset () const
{
    return m_offset_to_bits_table.QuadPart;
} // get_offset

unsigned __int64 limited_mask_table::get_addr_offset () const
{
    return m_offset_to_addr_table.QuadPart;
} // get_offset

unsigned __int64 limited_mask_table::get_data_offset () const
{
    return m_offset_to_data_area.QuadPart;
} // get_data_offset

unsigned __int64 limited_mask_table::get_bytes_per_sector () const
{
    return m_bytes_per_sector;
} // get_bytes_per_sector

unsigned __int64 limited_mask_table::get_addr_cluster_size () const
{
    return SIZE_OF_ADDRESS_WORD;
} // get_addr_cluster_size

unsigned __int64 limited_mask_table::get_cluster_size () const
{
    return m_cluster_size;
} // get_cluster_size

unsigned __int64 limited_mask_table::get_data_area_size () const
{
    return m_data_area_size;
} // get_data_area_size

unsigned __int64 limited_mask_table::get_bits_table_size () const
{
    return m_bits_table_size;
} // get_bits_table_size

unsigned long limited_mask_table::acquire_new_cluster_index ()
{
    ULONG new_cluster_index = ::InterlockedIncrement ((LONG*) (&m_state.m_index_of_free_cluster));
    return new_cluster_index - 1; // return acquired index
} // acquire_new_cluster_index

unsigned long limited_mask_table::release_new_cluster_index ()
{
    return ::InterlockedDecrement ((LONG*) (&m_state.m_index_of_free_cluster));
} // release_new_cluster_index

void limited_mask_table::reset_state ()
{
    ::InterlockedExchange ((LONG*) (&m_state.m_index_of_free_cluster), 0);
} // flush_state

NTSTATUS limited_mask_table::read_state ()
{
    KLocker locker (&m_sync);
    
    return read_state (m_state, static_cast <ULONG> (m_control_area_size), m_offset_to_control_area, m_bytes_per_sector);
} // read_state

NTSTATUS limited_mask_table::flush_state ()
{
    KLocker locker (&m_sync);
    
    return write_state (m_state, static_cast <ULONG> (m_control_area_size), m_offset_to_control_area, m_bytes_per_sector);
} // flush_state

unsigned __int64 limited_mask_table::disk_offset2mask_sector_index (unsigned __int64 disk_offset)
{
    unsigned __int64 bits_index   = disk_offset / m_bytes_per_sector;
    unsigned __int64 bytes_index  = bits_index / SIZE_OF_WORD;
    unsigned __int64 sector_index = bytes_index / m_bytes_per_sector;
    
    return sector_index;
} // disk_offset2mask_sector_index

unsigned __int64 limited_mask_table::disk_size2mask_sector_count (unsigned __int64 disk_offset, unsigned __int64 disk_size)
{
    unsigned __int64 start_sector = disk_offset2mask_sector_index (disk_offset);
    unsigned __int64 end_sector   = disk_offset2mask_sector_index (disk_offset + disk_size);
    
    return (end_sector - start_sector) + 1;
} // disk_size2mask_sector_count

unsigned __int64 limited_mask_table::disk_offset2mask_offset (unsigned __int64 disk_offset)
{
    return disk_offset2mask_sector_index (disk_offset) * m_bytes_per_sector;
} // disk_offset2mask_offset

unsigned __int64 limited_mask_table::disk_size2mask_size (unsigned __int64 disk_offset, unsigned __int64 disk_size)
{
    return disk_size2mask_sector_count (disk_offset, disk_size) * m_bytes_per_sector;
} // disk_size2mask_size

limited_mask_table::cross_type_t limited_mask_table::get_cross_type (unsigned __int64 disk_offset1, unsigned __int64 disk_size1, unsigned __int64 disk_offset2, unsigned __int64 disk_size2)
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
            "\nlimited_mask_table::get_cross_type (): do = %I64d, ds = %I64d, do = %I64d, ds = %I64d", 
            disk_offset1, disk_size1, 
            disk_offset2, disk_size2
        ));
        DbgPrintMain ((
            "\nlimited_mask_table::get_cross_type (): mo = %I64d, ms = %I64d, mo = %I64d, ms = %I64d\n", 
            mask_offset1, mask_size1, 
            mask_offset2, mask_size2
        ));
    }
    
    return cross_type;
#else    
    return get_cross_type_mask (mask_offset1, mask_size1, mask_offset2, mask_size2);
#endif    
} // get_cross_type

limited_mask_table::cross_type_t limited_mask_table::get_cross_type (const limited_mask_window& mask_window, unsigned __int64 disk_offset, unsigned __int64 disk_size)
{
    unsigned __int64 mask_offset1  = mask_window.get_offset ();
    unsigned __int64 mask_size1    = mask_window.get_size ();
    
    unsigned __int64 mask_offset2  = disk_offset2mask_offset (disk_offset);
    unsigned __int64 mask_size2    = disk_size2mask_size (disk_offset, disk_size);
    
    return get_cross_type_mask (mask_offset1, mask_size1, mask_offset2, mask_size2);
} // get_cross_type

limited_mask_table::cross_type_t limited_mask_table::get_cross_type_mask (unsigned __int64 mask_offset1, unsigned __int64 mask_size1, unsigned __int64 mask_offset2, unsigned __int64 mask_size2)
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

NTSTATUS limited_mask_table::read_state (State& state, ULONG state_size, const LARGE_INTEGER& offset, unsigned __int64 bytes_per_sector)
{
    ULONG          size   = static_cast <ULONG> (J_ROUND_TO_ALIGN (state_size, bytes_per_sector));
    unsigned char* buffer = new unsigned char [size];
    NTSTATUS       status = STATUS_INSUFFICIENT_RESOURCES;

    kassert (NULL != buffer);
    if (NULL != buffer)
    {
        status = m_journal_volume->read (buffer, size, offset, NULL);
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

NTSTATUS limited_mask_table::write_state (const State& state, ULONG state_size, const LARGE_INTEGER& offset, unsigned __int64 bytes_per_sector)
{
    NTSTATUS           status = STATUS_INSUFFICIENT_RESOURCES;
    ULONG              size   = 0;
    unsigned char*     buffer = NULL;
    MemoryOutputStream<unsigned char> mem_out;
    ObjectOutputStream obj_out (mem_out);
  
    if (true == obj_out.writeObject (state))
    {
        size   = static_cast <ULONG> (J_ROUND_TO_ALIGN (obj_out.size (), bytes_per_sector));
        if (state_size >= size)
        {
            buffer = new unsigned char [size];
            kassert (NULL != buffer);
            if (NULL != buffer)
            {
                obj_out.toArray (buffer, static_cast <int> (size));
                status = m_journal_volume->write (buffer, size, offset, NULL);
                delete[] buffer;
            }
        } // if (stateSize >= size)
    } // if (true = ctrlParams.writeObject (state))

    return status;
} // writeState

#ifndef __USE_MASK_WINDOWS_CACHE__
void limited_mask_table::move_to_cache (ptr_to_mask_window& mask_window)
{
    m_mask_windows.remove (ptr_to_limited_mask_window (mask_window, ksptr::tag_static_cast ()));
} // move_to_cache

ptr_to_mask_window limited_mask_table::get_from_cache (unsigned __int64 mask_offset, unsigned __int64 mask_size)
{
    return ptr_to_mask_window (new limited_mask_window (this, mask_offset, mask_size));
} // get_from_cache
#else
void limited_mask_table::move_to_cache (ptr_to_mask_window& mask_window)
{
    ptr_to_limited_mask_window limited_mask_window (mask_window, ksptr::tag_static_cast ());
    
    m_mask_windows.remove (limited_mask_window);
    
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
        if (limited_mask_window->get_offset () < (*i)->get_offset ())
            break;
    }
    
    m_mask_windows_cache.insert (i, limited_mask_window);
    
//DbgPrintMain (("\nlimited_mask_table::move_to_cache (): cache_size %u\n", m_mask_windows_cache.size ()));
} // move_to_cache

ptr_to_mask_window limited_mask_table::get_from_cache (unsigned __int64 mask_offset, unsigned __int64 mask_size)
{
    ptr_to_limited_mask_window result;
    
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
        result = ptr_to_limited_mask_window (new limited_mask_window (this, mask_offset, mask_size));
        
    return result;    
} // get_from_cache
#endif // __USE_MASK_WINDOWS_CACHE__