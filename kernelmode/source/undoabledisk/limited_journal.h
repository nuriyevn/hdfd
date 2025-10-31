#ifndef _kernel_mode_ud_limited_journal_v1_h_
 #define _kernel_mode_ud_limited_journal_v1_h_

#include <kclass/kbase.h>

#include "ijournal.h"
#include "journalsupport.h"

#include "journal_volume.h"
#include "safevolume.h"

#include "journal_request_dispatcher.h"
#include "journal_request_executor.h"

#include "limited_mask_table.h"
#include "limited_mask_window.h"

using namespace kclass;

class limited_journal;
//******************************************************************//

class limited_journal : public IJournal, public journal_request_executor
{
  //
  // type definitions
  //
  public:
    typedef s_ptr<limited_journal>         ptr_to_limited_journal;
//    typedef s_ptr<JournalVolume>           ptr_to_journal_volume;
    typedef s_ptr<SafeVolume>              ptr_to_safe_volume;
    typedef JournalSupport::BlockInfo      block_info_t;
    
  protected:
    typedef journal_request_dispatcher::request_info_t  request_info_t;

  //
  // methods
  //
  public:
                      limited_journal (ptr_to_journal_volume& journal_volume, ptr_to_safe_volume& safe_volume, unsigned __int64 system_size);
    virtual          ~limited_journal ();
   
            bool      isReady ();
            
            LARGE_INTEGER systemSize () const;
           
            LARGE_INTEGER size () const;
            LARGE_INTEGER freeSize () const;
            
            bool      continueJournal ();
            bool      commit ();
            bool      rollback ();

#ifdef __SHRINK_LIMITED__
			NTSTATUS  shrink (unsigned long long& shrink_size);
			void	  debug (unsigned long long& bits_offset, unsigned long long& addr_offset);
#endif
            
            NTSTATUS  read (void* buffer, ULONG& numberOfBytesToRead, const LARGE_INTEGER& startingOffset, PIRP originalIrp);
            NTSTATUS  write (void* buffer, ULONG& numberOfBytesToWrite, const LARGE_INTEGER& startingOffset, PIRP originalIrp);
            
            NTSTATUS  do_read (ptr_to_mask_window& _mask_window, void* buffer, ULONG& numberOfBytesToRead, const LARGE_INTEGER& startingOffset, PIRP originalIrp);
            NTSTATUS  do_write (ptr_to_mask_window& _mask_window, void* buffer, ULONG& numberOfBytesToWrite, const LARGE_INTEGER& startingOffset, PIRP originalIrp);

  protected:
              
            bool is_data_aligned (unsigned __int64 value)
            {
                return (value == J_ROUND_TO_ALIGN (value, m_bytes_per_sector));
            } // is_data_aligned

            NTSTATUS is_parameters_valid (unsigned __int64 offset, unsigned __int64 size)
            {
                if (
                       false == is_data_aligned (offset)
                    || false == is_data_aligned (size)
                    )
                    return STATUS_INVALID_PARAMETER;  

                return STATUS_SUCCESS;
            } // is_parameters_valid
  
  private:
    limited_journal (const limited_journal& right) {};
    limited_journal& operator= (const limited_journal& right) { return *this; };

  //
  // data
  //
  public:
  protected:
    unsigned __int64      m_system_size;
                         
    LARGE_INTEGER         m_offset_to_journal;
    unsigned __int64      m_journal_size;
                          
    ptr_to_journal_volume m_journal_volume;
    ptr_to_safe_volume    m_safe_volume;
   
    unsigned __int64      m_bytes_per_sector;
    unsigned __int64      m_safe_volume_size;
    
    ptr_to_limited_mask_table         m_mask_table;
    ptr_to_journal_request_dispatcher m_request_dispatcher;

  private:
}; // class limited_journal

#endif // _kernel_mode_ud_limited_journal_v1_h_
