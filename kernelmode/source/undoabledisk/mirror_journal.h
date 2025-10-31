
#ifndef _kernel_mode_ud_mirror_journal_h_
 #define _kernel_mode_ud_mirror_journal_h_

#include <kclass/kbase.h>

#include "ijournal.h"
#include "journalsupport.h"

#include "journal_volume.h"
#include "safevolume.h"

#include "journal_request_dispatcher.h"
#include "journal_request_executor.h"

#include "mirror_mask_window.h"

using namespace kclass;

class mirror_journal;
//******************************************************************//

class mirror_journal : public IJournal, public journal_request_executor
{
  //
  // type definitions
  //
  public:
   typedef s_ptr<mirror_journal>          ptr_to_mirror_journal;
//   typedef s_ptr<JournalVolume>           ptr_to_journal_volume;
   typedef s_ptr<SafeVolume>              ptr_to_safe_volume;
   typedef JournalSupport::BlockInfo      block_info_t;

  //
  // methods
  //
  public:
                     mirror_journal (ptr_to_journal_volume& journal_volume, ptr_to_safe_volume& safe_volume);
#ifdef __JOURNAL_HISTORY__
					 mirror_journal (ptr_to_journal_volume& journal_volume, ptr_to_safe_volume& safe_volume, const LARGE_INTEGER& offsetToHistory);
#endif


   virtual          ~mirror_journal ();
   
           bool      isReady ();
           
           LARGE_INTEGER systemSize () const;
   
           LARGE_INTEGER size () const;
           LARGE_INTEGER freeSize () const;
           
           bool      continueJournal ();
           bool      commit ();
           bool      rollback ();
           
           NTSTATUS  read (void* buffer, ULONG& numberOfBytesToRead, const LARGE_INTEGER& startingOffset, PIRP originalIrp);
           NTSTATUS  write (void* buffer, ULONG& numberOfBytesToWrite, const LARGE_INTEGER& startingOffset, PIRP originalIrp);
           
           NTSTATUS  do_read (ptr_to_mask_window& mask_window, void* buffer, ULONG& numberOfBytesToRead, const LARGE_INTEGER& startingOffset, PIRP originalIrp);
           NTSTATUS  do_write (ptr_to_mask_window& mask_window, void* buffer, ULONG& numberOfBytesToWrite, const LARGE_INTEGER& startingOffset, PIRP originalIrp);
   
  protected:
		   NTSTATUS mirror_journal::safe_read_internal(ptr_to_mirror_mask_window& mask_window, unsigned char* safe_buffer, ULONG& numberOfBytesToRead, const LARGE_INTEGER& startingOffset);
		   unsigned char* mirror_journal::xorovod(unsigned char *data, ULONG dataSize,
							unsigned char *data2, ULONG dataSize2);

           unsigned char* crypt_buffer (unsigned char* buffer, size_t size);

           LARGE_INTEGER& svol_offset_to_jvol_offset (const LARGE_INTEGER& svol_offset, LARGE_INTEGER& result_offset)
           {
               result_offset.QuadPart = m_offset_to_journal.QuadPart + svol_offset.QuadPart;
               return result_offset;
           } // svol_offset_to_jvol_offset

           LARGE_INTEGER svol_offset_to_jvol_offset (const LARGE_INTEGER& svol_offset)
           {
               LARGE_INTEGER result_offset;
               return svol_offset_to_jvol_offset (svol_offset, result_offset);
           } // svol_offset_to_jvol_offset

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
           bool      commitBlock (ptr_to_safe_volume& safe_volume, ptr_to_journal_volume& journal_volume, LARGE_INTEGER diskOffset, unsigned char* table, unsigned __int64 tableSize, unsigned __int64 actual_table_size_by_bits, unsigned __int64 bytesPerSector);
   static  NTSTATUS  queryBlockInfo (block_info_t& block, unsigned __int64 offsetTableByBits, unsigned char* table, unsigned __int64 tableSize, unsigned __int64 bytesPerSector); // for commit only !!!

   mirror_journal (const mirror_journal& right) {};
   mirror_journal& operator= (const mirror_journal& right) { return *this; };

  private:
  //
  // data
  //
  public:
  protected:
   unsigned __int64      m_system_size;
                         
   LARGE_INTEGER         m_offset_to_journal;
#ifdef __JOURNAL_HISTORY__
   LARGE_INTEGER		 m_gap_offset; // the offset between current journal system and previous journal system. 
   //This member is used in history management.
   //Previous journal also may not exist. In this case this variable is the offset 
   //to the first journal sytsem starts. This value must be aligned to sector size.
   //If this member is zero - it indicates that the current journal system starts immediatly after previous journal system. No gap.
#endif

   unsigned __int64      m_journal_size;
                         
   LARGE_INTEGER         m_offset_to_bits_table;
   unsigned __int64      m_bits_table_size;     // in bytes (!!! NOT !!! aligned to sector size)

   ptr_to_journal_volume m_journal_volume;
   ptr_to_safe_volume    m_safe_volume;

   unsigned __int64      m_bytes_per_sector;

   ptr_to_journal_request_dispatcher m_request_dispatcher;
   
  private:
}; // mirror_journal

#endif // _kernel_mode_ud_mirror_journal_h_


