
#ifndef _KERNEL_MODE_VOLUME_REQUEST_DISPATCHER_H_
 #define _KERNEL_MODE_VOLUME_REQUEST_DISPATCHER_H_

#if (_USER_MODE_ || _CONSOLE || _WINDOWS)
 #include "tests.h"
 
 #include "ijournal.h"
 #include "journalsupport.h"
 #include "volumepair.h"
 #include "journalinfo.h"
 #include "tests/journal_volume.h"
 #include "tests/safevolume.h"
 #include "online_commit_support.h"

 #include <kclass/kstreams.h>
 
 using namespace kstream;
 using namespace tests;
#else
 #include <kclass/kbase.h>
 #include <kclass/kutils.h>
 #include <kclass/klogging.h>
 #include <kclass/ksyncobjects.h>

 #include "journal_volume.h"
 #include "safevolume.h"
 #include "authenticationinfo.h"
 #include "controlparameters.h"
 #include "ijournal.h"
#ifdef __JOURNAL_HISTORY__
 #include "ihistory.h"
#endif
#ifdef __SHRINK_LIMITED__
#include <ntstrsafe.h>
#endif

 #include "journal.h"
 #include "volumepair.h"
 #include "guardpair.h"
 #include "journalinfo.h"
 #include "online_commit_support.h"
 #include "journalfactory.h"
 #include "file_space/file_space.h"
 #include "disk_guard_manager.h"
 #include "version.h"
 
 #include <string>

 using namespace kclass;
 using namespace std;
#endif //(_USER_MODE_ || _CONSOLE || _WINDOWS)

class VolumeRequestDispatcher;
//******************************************************************//

class VolumeRequestDispatcher : public enable_shared_from_this
{
  //
  // type definitions
  //
  public:
   #define VRD_ROUND_TO_ALIGN_BELOW(size, align)    \
         (((size_t)(size)) & ~(align - 1))
         
   #define VRD_ROUND_TO_ALIGN(size, align)    \
         (((size_t)(size) + align - 1) & ~(align - 1))

#ifdef __JOURNAL_HISTORY__
	typedef s_ptr<IHistory>							PtrToIHistory;
#endif

   typedef s_ptr<SafeVolume>                        PtrToSafeVolume;
   typedef s_ptr<journal_volume>                    PtrToJournalVolume;
   typedef s_ptr<VolumeRequestDispatcher>           PtrToVolumeRequestDispatcher;
   typedef s_ptr<IJournal>                          PtrToIJournal;
   typedef s_ptr<KLogger>                           PtrToKLogger;
   typedef disk_guard_manager::ptr_to_disk_guard    ptr_to_disk_guard;
  
  protected:
   struct DeferredRequest
   {
     DeferredRequest () 
       : m_dispatcher (NULL), 
         m_deviceObject (NULL),
         m_irp (NULL)
     {
       
     } // DeferredRequest
     
     DeferredRequest (VolumeRequestDispatcher* dispatcher, PDEVICE_OBJECT deviceObject, PIRP irp) 
       : m_dispatcher (dispatcher), 
         m_deviceObject (deviceObject),
         m_irp (irp)
     {

     } // DeferredRequest
     
     ~DeferredRequest ()
     {

     } // ~DeferredRequest
     
     VolumeRequestDispatcher*  m_dispatcher;
     PDEVICE_OBJECT            m_deviceObject;
     PIRP                      m_irp;
   }; // DeferredRequest
   
   typedef s_ptr<DeferredRequest>            PtrToDeferredRequest;
   typedef KWorkItem<PtrToDeferredRequest>   IoWorkItem;
   
   typedef kthreadex                         online_commit_thread_t;
   typedef s_ptr<online_commit_thread_t>     ptr_to_online_commit_thread_t;
   
   typedef file_space::file_clusters_t       file_clusters_t;
   typedef file_space::file_cluster_info_t   file_cluster_info_t;
   
  //
  // methods
  //
  public:
                     VolumeRequestDispatcher (JournalFactory& journal_factory, disk_guard_manager& guard_manager);
   virtual          ~VolumeRequestDispatcher ();

            void     clear ();
            
            void     setSafeVolume (PtrToSafeVolume& safeVolume, const wstring& volume_link_name);
            void     setJournalVolume (PtrToJournalVolume& journalVolume, const wstring& volume_link_name);
            
            void     setInstallTime (unsigned __int64 installTime);

#ifndef _UD_FREEWARE_            
            void     setLicense (ptr_to_byte_array& license, size_t license_length);
            void     setUserIdentifier (ptr_to_byte_array& user_id, size_t user_id_length);

            ptr_to_byte_array 
                     getUserIdentifier (size_t& user_id_length) const;
#endif // _UD_FREEWARE_ 
           
            PtrToSafeVolume     
                     getSafeVolume ();
                     
            PtrToJournalVolume  
                     getJournalVolume ();
            
            void     onInitializationTimeout ();
            
            void     onVolumeReady ();
            
            NTSTATUS onRead (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);
            NTSTATUS onWrite (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);
            NTSTATUS onFlush (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);
            NTSTATUS onShutdown (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);
            
            ControlParameters::Mode::mode_t     
                     getCurrentMode () const;
            
            ControlParameters::Mode::mode_t     
                     getMode () const;
                     
            ControlParameters::Action::action_t 
                     getStartAction () const;
                     
            unsigned long             
                     getPassiveCounter () const;
                     
            size_t   getSizeAdminArea () const;

            void     getVolumeInfo (VolumePair& volumeInfo) const;
            void     getGuardInfo (GuardPair& guardInfo) const;
            void     getJournalInfo (JournalInfo& journalInfo) const;
#ifndef _UD_FREEWARE_            
            size_t   getTrialCounter () const;
            bool     isLicenseValid () const;
#endif // _UD_FREEWARE_
            
            void     getCtrlParams (ControlParameters& params) const;
            
            bool     setMode (ControlParameters::Mode::mode_t mode, const AuthenticationInfo& authInfo);
            bool     setStartAction (ControlParameters::Action::action_t action, const AuthenticationInfo& authInfo);
            bool     setPassiveCounter (unsigned long counter, const AuthenticationInfo& authInfo);
            bool     setSizeAdminArea (size_t sizeofAdminArea, const AuthenticationInfo& authInfo);
            
            size_t   readAdminArea (void* data, size_t size, const AuthenticationInfo& authInfo);
            size_t   writeAdminArea (void* data, size_t size, const AuthenticationInfo& authInfo);

#ifndef _UD_FREEWARE_            
            bool     changePassword (const string& password, const AuthenticationInfo& authInfo);
            
            bool     online_commit (const AuthenticationInfo& authInfo, kclass::callback::callback<void> const& cb); // commit_changes_and_disable_protection
            online_commit::state_t 
                     get_online_commit_state () const;
#endif // _UD_FREEWARE_

  protected:
            bool     pause_dispatch ();
            bool     resume_dispatch ();
            
            void     onStart ();
            
            NTSTATUS deferRead (PDEVICE_OBJECT pDeviceObject, PIRP pIrp);
            NTSTATUS deferWrite (PDEVICE_OBJECT pDeviceObject, PIRP pIrp);
            NTSTATUS deferFlush (PDEVICE_OBJECT pDeviceObject, PIRP pIrp);
            NTSTATUS deferReadBeforeInit (PDEVICE_OBJECT pDeviceObject, PIRP pIrp);
            NTSTATUS deferWriteBeforeInit (PDEVICE_OBJECT pDeviceObject, PIRP pIrp);
            
            NTSTATUS dispatchRead (PDEVICE_OBJECT pDeviceObject, PIRP pIrp);
            NTSTATUS dispatchWrite (PDEVICE_OBJECT pDeviceObject, PIRP pIrp);
            NTSTATUS dispatchFlush (PDEVICE_OBJECT pDeviceObject, PIRP pIrp);
            NTSTATUS dispatchReadBeforeInit (PDEVICE_OBJECT pDeviceObject, PIRP pIrp);
            NTSTATUS dispatchWriteBeforeInit (PDEVICE_OBJECT pDeviceObject, PIRP pIrp);

            NTSTATUS rejectRequest (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, IN NTSTATUS status, IN ULONG info);

            ULONG    sizeOfSerializedCtrlParams ();
            bool     queryControlParameters (ControlParameters& ctrlParams, LARGE_INTEGER& offset, size_t bytesPerSector);
            bool     saveControlParameters (ControlParameters& ctrlParams, LARGE_INTEGER& offset, size_t bytesPerSector);
            
            bool     isAuthorizationPassed (const ControlParameters& ctrlParams, const AuthenticationInfo& authInfo);
            void     calculatePasswordHash (unsigned char* password);
            bool     save_and_check_control_params (ULONG j_bytesPerSector);

#ifndef _UD_FREEWARE_            
            bool     is_license_valid ();
            void     check_license ();
#endif // _UD_FREEWARE_
            
            void     set_state (ControlParameters::State::state_t state, ControlParameters::State::state_error_t state_error);
            void     get_state (ControlParameters::State::state_t& state, ControlParameters::State::state_error_t& state_error) const;
            
            void     get_clusters_for_bootstat_file (file_clusters_t& file_clusters);
            
  private:
    VolumeRequestDispatcher (const VolumeRequestDispatcher& right) 
        : m_ctrlParams (0), 
          m_journal_factory (right.m_journal_factory),
          m_disk_guard_manager (right.m_disk_guard_manager)
    {
    
    };
    
    VolumeRequestDispatcher& operator= (const VolumeRequestDispatcher& right) 
    { 
        return *this; 
    };
    
#ifndef _UD_FREEWARE_    
            void     online_commit_thread ();
#endif // _UD_FREEWARE_
    
    static  void     DeferredRead (PtrToDeferredRequest& ptrInfo);
    static  void     DeferredWrite (PtrToDeferredRequest& ptrInfo);
    static  void     DeferredFlush (PtrToDeferredRequest& ptrInfo);
    static  void     DeferredReadBeforeInit (PtrToDeferredRequest& ptrInfo);
    static  void     DeferredWriteBeforeInit (PtrToDeferredRequest& ptrInfo);
       
  //
  // data
  //
  public:
  protected:
   PtrToKLogger             m_logger;
   
   PtrToSafeVolume          m_safeVolume;
   PtrToJournalVolume       m_journalVolume;
   
   wstring                  m_safe_volume_link_name;
   wstring                  m_journal_volume_link_name;
   
   KInterlockedCounter      m_volumeReady;
   ControlParameters        m_ctrlParams;
#ifdef __JOURNAL_HISTORY__
   PtrToIHistory			m_history;
#endif
   PtrToIJournal            m_journal;

   LARGE_INTEGER            m_offsetToControlArea; 
   LARGE_INTEGER            m_offsetToAdminArea;
   ControlParameters::Mode::mode_t 
                            m_mode;
   unsigned __int64         m_installTime;

#ifndef _UD_FREEWARE_   
   ptr_to_byte_array        m_license;
   size_t                   m_license_length;
   
   ptr_to_byte_array        m_user_id;
   size_t                   m_user_id_length;
   
   bool                     m_is_license_valid;
   size_t                   m_trial_counter;
#endif // _UD_FREEWARE_

   KInterlockedCounter      m_initDisable;
   KInterlockedCounter      m_dispatcher_ready_flag;
   mutable KEvent           m_dispatcher_ready_event;
   
   KInterlockedCounter      m_read_busy_counter;
   KInterlockedCounter      m_write_busy_counter;

#ifndef _UD_FREEWARE_   
   online_commit::state_t   m_online_commit_state;
   KInterlockedCounter      m_online_commit_pending;
   ptr_to_online_commit_thread_t 
                            m_online_commit_thread;
   kclass::callback::callback<void> 
                            m_online_commit_callback;
#endif // _UD_FREEWARE_
   
   JournalFactory&          m_journal_factory;
   disk_guard_manager&      m_disk_guard_manager;
   
   file_clusters_t          m_bootstat_file_clusters;
   
   mutable KMutex           m_sync;

  private:
}; // VolumeRequestDispatcher

#endif // _KERNEL_MODE_VOLUME_REQUEST_DISPATCHER_H_




