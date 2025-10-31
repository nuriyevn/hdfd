
#ifndef _kernel_mode_journal_request_dispatcher_h_
 #define _kernel_mode_journal_request_dispatcher_h_

#include <kclass/kbase.h>
#include <kclass/ksyncobjects.h>

#include "journal_request_executor.h"
#include "journal_volume.h"
//#include "journalsupport.h"

#include "mask_table.h"
#include "mask_window.h"

#include <list>

using namespace kclass;

class journal_request_dispatcher;
//******************************************************************//

class journal_request_dispatcher
{
  //
  // type definitions
  //
  public:
//    typedef s_ptr<JournalVolume>           ptr_to_journal_volume;
//    typedef JournalSupport::BlockInfo            block_info_t;
    
    enum request_type_t
    {
        request_type_read,
        request_type_write
    }; // enum request_type_t

    struct request_info_t
    {
        request_info_t (request_type_t request_type, ULONG numberOfBytesToRead, const LARGE_INTEGER& startingOffset)
            : m_request_type (request_type),
              m_size (numberOfBytesToRead),
              m_offset (startingOffset.QuadPart)
        {
        
        }

        request_type_t   m_request_type;
        ULONG            m_size;
        unsigned __int64 m_offset;
    }; // struct request_info_t

  protected:
//    typedef s_ptr <request_info_t>        ptr_to_request_info;
    typedef std::list<const request_info_t*>      request_queue_t;

  private:
    typedef SyncObjectEx_v1                 sync_object;
    typedef SyncObjectEx_v1::Locker         sync_guard;

  //
  // methods
  //
  public:
    journal_request_dispatcher (ptr_to_mask_table& mask_table);
    ~journal_request_dispatcher ();
   
    bool      is_ready () const;
   
    NTSTATUS  read (journal_request_executor& request_executor, void* buffer, ULONG& numberOfBytesToRead, const LARGE_INTEGER& startingOffset, PIRP originalIrp);
    NTSTATUS  write (journal_request_executor& request_executor, void* buffer, ULONG& numberOfBytesToWrite, const LARGE_INTEGER& startingOffset, PIRP originalIrp);
   
//    NTSTATUS  query_read_block_info (block_info_t& block);
    NTSTATUS  acquire_mask_window (request_type_t request_type, ULONG size, const LARGE_INTEGER& disk_offset, request_info_t*& _request_info, ptr_to_mask_window& mask_window);
    void      release_mask_window (const request_info_t* _request_info, ptr_to_mask_window& mask_window);
    
  protected:
  private:
    journal_request_dispatcher (const journal_request_dispatcher& right);
    journal_request_dispatcher& operator= (const journal_request_dispatcher& right) { return *this; };
    
    bool                is_crossed (const request_info_t& request_info1, const request_info_t& request_info2);
    ptr_to_mask_window  acquire_mask_window_internal (const request_info_t& request_info);
    void                release_mask_window_internal (const request_info_t& request_info, ptr_to_mask_window& mask_window);
    bool                is_busy (const request_info_t& request_info);
            
  //
  // data
  //
  public:
  protected:
  private:
    request_queue_t          m_request_queue;
    mutable sync_object      m_queue_sync;
    
    ptr_to_mask_table        m_mask_table;
}; // journal_request_dispatcher

typedef s_ptr<journal_request_dispatcher>   ptr_to_journal_request_dispatcher;

#endif // _kernel_mode_journal_request_dispatcher_h_



