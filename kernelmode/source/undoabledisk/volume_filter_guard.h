
#ifndef _KERNEL_MODE_VOLUME_FILTER_GUARD_H_
 #define _KERNEL_MODE_VOLUME_FILTER_GUARD_H_

#include <kclass/kbase.h>
#include <kclass/kfilterobjects.h>
#include <kclass/ksyncobjects.h>

#pragma warning(push, 3)
#include <ntdddisk.h>
#pragma warning(pop)

#include "undoable_config.h"

#include <string>
#include <functional>

using namespace kclass;
using namespace std;

class VolumeRequestDispatcher;
class volume_filter_guard;
class SafeVolume;
class JournalVolume;
class file_journal_volume;
//******************************************************************//

class volume_filter_guard : public KFilterDevice
{
  //
  // type definitions
  //
  public:
   typedef s_ptr<volume_filter_guard>               ptr_to_volume_filter_guard;
   typedef volume_support::ptr_to_disk_geometry_ex  ptr_to_disk_geometry_ex;
   typedef volume_support::ptr_to_partition_info_ex ptr_to_partition_info_ex;
#ifdef __ADVANCED_DISK_FORMAT__
   typedef volume_support::ptr_to_alignment_descriptor ptr_to_alignment_descriptor;
#endif

   typedef config::config_set_t                     config_set_t; 
   typedef config::ptr_to_undoable_config           ptr_to_undoable_config;
   
   typedef s_ptr<SafeVolume>                        ptr_to_safe_volume;
   typedef s_ptr<JournalVolume>                     ptr_to_journal_volume;
   typedef s_ptr<file_journal_volume>               ptr_to_file_journal_volume;

   typedef kthreadex                                timeout_thread_t;
   typedef s_ptr<timeout_thread_t>                  ptr_to_timeout_thread_t;
   

  protected:
    struct tolower : public unary_function<wchar_t, wchar_t>
    {
        wchar_t operator () (wchar_t sym) 
        { 
            return static_cast <wchar_t> (::tolower (sym));
        }
    };
  
  
  private:

  //
  // methods
  //
  public:
                     volume_filter_guard (const PtrToKRequestDispatcher& dispatcher, PDEVICE_OBJECT pTargetDeviceObject, config_set_t& config_set);
   virtual          ~volume_filter_guard ();
   
   bool              is_volume_ready () const;
   void              get_name (wstring& name) const;
   LARGE_INTEGER     get_volume_size () const;
   ULONG             get_bytes_per_sector () const;
   
   bool              isReadyToDestroy(void) const { return true; }

  protected:
                     volume_filter_guard ();

   //
   // request handlers functions
   //

   //virtual  NTSTATUS onRead (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);
   //virtual  NTSTATUS onWrite (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);
   virtual  NTSTATUS onDeviceControl (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);
   
   virtual  NTSTATUS onStartDevice (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);
   virtual  NTSTATUS onRemoveDevice (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);
   
   //virtual  NTSTATUS onCompleteRead (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext);
   //virtual  NTSTATUS onCompleteWrite (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext);
   //virtual  NTSTATUS onCompleteFlushBuffer (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext);
   virtual  NTSTATUS onCompleteDeviceControl (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext);
   
   virtual  NTSTATUS onCompleteStartDevice (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext);
   virtual  NTSTATUS onCompleteRemoveDevice (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext);
   
  private:
            void     syncSettingFilterWithTarget (PDEVICE_OBJECT pDeviceObject, PDEVICE_OBJECT pLowerDeviceObject);
            NTSTATUS forwardIrpSynchronous (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);
            NTSTATUS rejectRequest (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, IN NTSTATUS status, IN ULONG info);
            
            void     init_volume ();
            bool     fill_volume_info ();
            
            void     create_business_objects ();
            bool     create_business_objects (const wstring& volume_name, ptr_to_undoable_config& config);
            bool     create_volume_request_dispatcher (ptr_to_undoable_config& config);
            bool     create_safe_volume (ptr_to_undoable_config& config);
            bool     create_journal_volume (ptr_to_undoable_config& config);
            bool     create_virtual_journal_volume (ptr_to_undoable_config& config, ptr_to_safe_volume& safe_volume);

            ptr_to_byte_array 
                     get_disk_id (const wstring& safe_volume_link_name, size_t& disk_id_length);
                     
            void     timeout_thread (ptr_to_undoable_config& config);



  //
  // data
  //
  public:
  protected:
   config_set_t&                m_config_set;
   ptr_to_undoable_config       m_config;

   ptr_to_disk_geometry_ex      m_volume_geometry;
   ptr_to_partition_info_ex     m_partition_info;
#ifdef __ADVANCED_DISK_FORMAT__
   ptr_to_alignment_descriptor  m_alignment_descriptor;
#endif


   KInterlockedCounter          m_volume_online;
   bool                         m_volume_ready;
   
   ptr_to_timeout_thread_t      m_timeout_thread;
   
  private:
}; // volume_filter_guard


#endif // _KERNEL_MODE_VOLUME_FILTER_GUARD_H_



