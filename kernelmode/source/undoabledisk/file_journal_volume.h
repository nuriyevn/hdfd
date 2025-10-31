
#ifndef _kernel_mode_file_journal_volume_h_
 #define _kernel_mode_file_journal_volume_h_

#include <kclass/kbase.h>
#include <kclass/ksyncobjects.h>
#include <kclass/kutils.h>

#pragma warning(push, 3)
#include <ntdddisk.h>
#pragma warning(pop)

#include "journal_volume.h" 

#include "file_space/file_space.h"

using namespace kclass;
using namespace file_space;

class VolumeRequestDispatcher;
class SafeVolume;
class file_journal_volume;
//******************************************************************//

class file_journal_volume : public journal_volume
{
  //
  // type definitions
  //
  public:
    typedef s_ptr<VolumeRequestDispatcher>      ptr_to_volume_request_dispatcher;
    typedef s_ptr<SafeVolume>                   ptr_to_safe_volume;
    typedef s_ptr<file_clusters_t>              ptr_to_file_clusters;

  protected:
    struct thread_stub
    {
        thread_stub ()
         : m_this (NULL)
        {} 
        
        thread_stub (file_journal_volume* _this)
         : m_this (_this)
        {} 
        
        file_journal_volume* m_this;
    };
    
    typedef KThread<thread_stub>                work_thread_t;
    
  private:

  //
  // methods
  //
  public:
                            file_journal_volume (const ptr_to_safe_volume& safe_volume, const ptr_to_volume_request_dispatcher& volume_rq_dispatcher, const ptr_to_file_clusters& file_clusters, const wstring& journal_file_name);
    virtual                ~file_journal_volume ();
          
            bool            isOnline ();
            bool            isReadyToDestroy () const;
            const wstring&  getName () const;

            void            on_volume_ready ();
   
            NTSTATUS        read (void* buffer, ULONG& numberOfBytesToRead, const LARGE_INTEGER& startingOffset, PIRP originalIrp);
            NTSTATUS        write (void* buffer, ULONG& numberOfBytesToWrite, const LARGE_INTEGER& startingOffset, PIRP originalIrp);
            NTSTATUS        flush (IN PIRP originalIrp);
            
            LARGE_INTEGER   getVolumeSize () const;
            ULONG           getBytesPerSector () const;

  protected:
  private:
    static  void            stub_workig_thread (thread_stub& _this);
            void            workig_thread ();
   
  //
  // data
  //
  public:
  protected:
    ptr_to_volume_request_dispatcher  m_volume_rq_dispatcher;
    ptr_to_safe_volume                m_safe_volume;
    ptr_to_file_clusters              m_file_clusters;

    unsigned __int64                  m_volume_size;
    work_thread_t                     m_work_thread;
    KSemaphore                        m_sync_work_thread;

    wstring                           m_journal_file_name;
    KFile                             m_journal_file;
    KFile                             m_safe_volume_file;

    wstring                           m_journal_file_path;
    
    KInterlockedCounter               m_is_ready;
   
  private:
}; // file_journal_volume


#endif // _kernel_mode_file_journal_volume_h_



