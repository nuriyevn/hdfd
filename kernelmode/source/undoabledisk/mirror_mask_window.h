//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     mirror_mask_window.h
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

#ifndef _kernel_mode_mirror_mask_window_h_
 #define _kernel_mode_mirror_mask_window_h_

#include <kclass/kbase.h>
#include <kclass/ksyncobjects.h>

#include "mirror_mask_table.h"
#include "journalsupport.h"

#include "mask_window.h"
 
class mirror_mask_window;
//******************************************************************//

class mirror_mask_window : public mask_window
{
  //
  // type definitions
  //
  public:
//    typedef s_ptr<JournalVolume>                      ptr_to_journal_volume;
    typedef JournalSupport::BlockInfo                 block_info_t;
    typedef KInterlockedCounter                       atomic_counter_t;
   
  //
  // methods
  //
  public:
   
    //mirror_mask_window (ptr_to_mirror_mask_table& mask_table, unsigned __int64 offset, unsigned __int64 size);
    mirror_mask_window (mirror_mask_table* mask_table, unsigned __int64 offset, unsigned __int64 size);
    virtual ~mirror_mask_window ();
    
    LONG             acquire ();
    LONG             release ();
    
    LONG             get_usage_count () const;
    
    bool             load ();
    bool             is_loaded () const;
    
    bool             is_ready () const;
    unsigned __int64 get_offset () const;
    unsigned __int64 get_size () const;
    bool             expand_window (unsigned __int64 offset, unsigned __int64 size);
    NTSTATUS         query_block_info (block_info_t& block);
    bool             mark_used_block (unsigned __int64 disk_offset, unsigned __int64 disk_size);
                                                    
  protected:
    unsigned char* create_window (unsigned __int64 size);
    void           destroy_window (unsigned char* window);
    bool           load_window (unsigned char* window, unsigned __int64 size, unsigned __int64 offset);
    bool           save_window (unsigned char* window, unsigned __int64 size, unsigned __int64 offset);
                     

  private:
    mirror_mask_window (const mirror_mask_window& /*right*/) {};
    mirror_mask_window& operator= (const mirror_mask_window& /*right*/) { return *this; };

  private:

  //
  // data
  //
  public:
  protected:
    atomic_counter_t         m_busy_counter;
    atomic_counter_t         m_usage_counter;
    
    bool                     m_is_loaded;
    
    //ptr_to_mirror_mask_table m_mask_table;
    mirror_mask_table*       m_mask_table;
    unsigned __int64         m_offset;
    unsigned __int64         m_size;
    
    unsigned char*           m_window;
    
  private:
    mutable KMutex     m_sync;
}; // mirror_mask_window

typedef s_ptr<mirror_mask_window>   ptr_to_mirror_mask_window;

#endif // _kernel_mode_mirror_mask_window_h_


