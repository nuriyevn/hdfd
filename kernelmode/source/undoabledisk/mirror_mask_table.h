//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     mirror_mask_table.h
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

#ifndef _kernel_mode_mirror_mask_table_h_
 #define _kernel_mode_mirror_mask_table_h_

#include <kclass/kbase.h>
#include <kclass/ksyncobjects.h>

#include "journal_volume.h"

#include "mask_table.h"

#include <list>
 
class mirror_mask_table;
class mirror_mask_window;
//******************************************************************//

class mirror_mask_table : public mask_table, public enable_shared_from_this
{
  //
  // type definitions
  //
  public:
//    typedef s_ptr<JournalVolume>                 ptr_to_journal_volume;
    
  protected:
    typedef s_ptr<mirror_mask_window>            ptr_to_mirror_mask_window;
    typedef std::list<ptr_to_mirror_mask_window> windows_list_t;
   
  //
  // methods
  //
  public:
   
    mirror_mask_table (ptr_to_journal_volume& journal_volume, const LARGE_INTEGER& offset_to_bits_table, unsigned __int64 bits_table_size);
    virtual ~mirror_mask_table ();
    
    bool					  is_ready () const;
    ptr_to_mask_window        acquire_mask_window (unsigned __int64 disk_offset, unsigned __int64 disk_size);
    void                      release_mask_window (ptr_to_mask_window& mask_window);
    unsigned __int64          get_bytes_per_sector () const;   
    
    ptr_to_journal_volume     get_journal_volume ();
    unsigned __int64          get_offset () const;
    unsigned __int64          get_size () const;
    
 
    unsigned __int64 disk_offset2mask_sector_index (unsigned __int64 disk_offset);
    unsigned __int64 disk_size2mask_sector_count (unsigned __int64 disk_offset, unsigned __int64 disk_size);
    unsigned __int64 disk_offset2mask_offset (unsigned __int64 disk_offset);
    unsigned __int64 disk_size2mask_size (unsigned __int64 disk_offset, unsigned __int64 disk_size);
    
    cross_type_t get_cross_type (unsigned __int64 disk_offset1, unsigned __int64 disk_size1, unsigned __int64 disk_offset2, unsigned __int64 disk_size2);
    
    void                   move_to_cache (ptr_to_mask_window& mask_window);
    ptr_to_mask_window     get_from_cache (unsigned __int64 mask_offset, unsigned __int64 mask_size);
                                                    
  protected:
    cross_type_t get_cross_type (const mirror_mask_window& mask_window, unsigned __int64 disk_offset, unsigned __int64 disk_size);
    cross_type_t get_cross_type_mask (unsigned __int64 mask_offset1, unsigned __int64 mask_size1, unsigned __int64 mask_offset2, unsigned __int64 mask_size2);

  private:
    mirror_mask_table (const mirror_mask_table& right) 
        : m_offset_to_bits_table (right.m_offset_to_bits_table), 
          m_bits_table_size (right.m_bits_table_size),
          m_bytes_per_sector (right.m_bytes_per_sector)
    {
    };
    
    mirror_mask_table& operator= (const mirror_mask_table& /*right*/) { return *this; };

  private:

  //
  // data
  //
  public:
  protected:
    ptr_to_journal_volume  m_journal_volume;
    const LARGE_INTEGER    m_offset_to_bits_table;
    const unsigned __int64 m_bits_table_size;
    const unsigned __int64 m_bytes_per_sector;
    
    
    windows_list_t         m_mask_windows;
    windows_list_t         m_mask_windows_cache;
    
  private:
    mutable KMutex         m_sync;
}; // mirror_mask_table

typedef s_ptr<mirror_mask_table>   ptr_to_mirror_mask_table;

#endif // _kernel_mode_mirror_mask_table_h_


