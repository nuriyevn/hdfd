
#ifndef _kernel_mode_limited_mask_window_h_
 #define _kernel_mode_limited_mask_window_h_

#include <kclass/kbase.h>
#include <kclass/ksyncobjects.h>

#include "journalsupport.h"

#include "mask_window.h"

#include <hash_map>
 
class limited_mask_table;
class limited_mask_window;
//******************************************************************//

class limited_mask_window : public mask_window
{
  //
  // type definitions
  //
  public:
//    typedef s_ptr<JournalVolume>                 ptr_to_journal_volume;
    typedef KInterlockedCounter                  atomic_counter_t;
    typedef JournalSupport::BlockInfo            block_info_t;
        
  protected:
    typedef std::hash_map<unsigned long, unsigned long> index_pool_t;
       
  //
  // methods
  //
  public:
   
    limited_mask_window (limited_mask_table* mask_table, unsigned __int64 offset, unsigned __int64 size);
    virtual ~limited_mask_window ();
    
    LONG             acquire ();
    LONG             release ();
    
    LONG             get_usage_count () const;
    
    bool             load ();
    bool             is_loaded () const;
    
    bool             is_ready () const;
    unsigned __int64 get_offset () const;
    unsigned __int64 get_size () const;
    
    bool             flush ();
    
    NTSTATUS         query_read_block_info (block_info_t& block);
    NTSTATUS         query_write_block_info (block_info_t& block);
    
    bool             mark_used_block (unsigned __int64 disk_offset, unsigned __int64 disk_size);
    
  protected:
    unsigned char* create_window (unsigned __int64 size);
    void           destroy_window (unsigned char* window);
    bool           load_window (unsigned char* bits_window, unsigned char* addr_window, unsigned __int64 size, unsigned __int64 offset);
    bool           save_window (unsigned char* bits_window, unsigned char* addr_window, unsigned __int64 size, unsigned __int64 offset);


  private:
    limited_mask_window (const limited_mask_window& /*right*/) {};
    limited_mask_window& operator= (const limited_mask_window& /*right*/) { return *this; };

  private:

  //
  // data
  //
  public:
  protected:
    atomic_counter_t         m_busy_counter;
    atomic_counter_t         m_usage_counter;
    
    bool                     m_is_loaded;
    
    limited_mask_table*      m_mask_table;
    unsigned __int64         m_offset;
    unsigned __int64         m_size;
    
    unsigned char*           m_bits_window;
#pragma message (__WARNING__ "limited_mask_window - SIZE_OF_ADDRESS_WORD = 8 bytes")           
//    ULONG*                   m_addr_window;
    unsigned __int64*        m_addr_window;
    
    bool                     m_do_save_table_state;
    
    index_pool_t             m_index_pool;
    
  private:
    mutable KMutex         m_sync;
}; // class limited_mask_window

typedef s_ptr<limited_mask_window>   ptr_to_limited_mask_window;

#endif // _kernel_mode_limited_mask_window_h_


