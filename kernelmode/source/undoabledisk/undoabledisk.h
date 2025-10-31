
#ifndef _KERNEL_MODE_UD_H_
 #define _KERNEL_MODE_UD_H_

#include <kclass/kbase.h>
#include <kclass/kiomanagerobjects.h>
#include <kclass/kioctlkerneldata.h>
#include <kclass/ksyncobjects.h>

#include <string>
#include <functional>
#include <hash_map>

#include "ioctldevice.h"
#include "disk_guard_manager.h"

#include "undoable_config.h"

using namespace kclass;
using namespace std;

class volume_filter_guard;
class DiskGuard;
class UndoableDisk;
class VolumeRequestDispatcher;
//******************************************************************//

class UndoableDisk : public KDriver
{
  friend class KDriver;
  //
  // type definitions
  //
  public:
   typedef s_ptr<KDevice>                      PtrToKDevice;
   typedef s_ptr<IOCTLDevice>                  PtrToIOCTLDevice;
   typedef s_ptr<VolumeRequestDispatcher>      ptr_to_vol_req_dispatcher;
   typedef s_ptr<volume_filter_guard>          ptr_to_volume_filter_guard;
   typedef s_ptr<DiskGuard>                    PtrToDiskGuard;
   typedef IOCTLDevice::undoable_config_t      undoable_config_t;
   typedef IOCTLDevice::config_set_t           config_set_t;
   typedef config::undoable_license_t          undoable_license_t;
   typedef config::undoable_customer_t         undoable_customer_t;
   typedef IOCTLDevice::ptr_to_undoable_config ptr_to_undoable_config;
  
  protected:
   //struct thread_stub
   //{
   //  thread_stub ()
   //   : m_unduable_disk (NULL)
   //  {
   //  } // thread_stub
   //  
   //  thread_stub (UndoableDisk* unduable_disk)
   //   : m_unduable_disk (unduable_disk)
   //  {
   //  } // thread_stub
   //  
   //  UndoableDisk* m_unduable_disk;
   //}; // struct thread_stub
  
   //typedef KThread<thread_stub>                WorkThread;
  
    struct tolower : public unary_function<wchar_t, wchar_t>
    {
      wchar_t operator () (wchar_t sym) 
      { 
        return static_cast <wchar_t> (::tolower (sym));
      }
    };
 
  
  public:
   virtual  NTSTATUS onDriverEntry ();
   virtual  void     onDriverUnload ();

  protected:
                     UndoableDisk (PDRIVER_OBJECT pDriverObject, PUNICODE_STRING RegistryPath, PtrToKHandlerResolver& ptrHandlerResolver);
   virtual          ~UndoableDisk ();
   
   virtual  NTSTATUS onAddDevice (IN PDRIVER_OBJECT DriverObject, IN PDEVICE_OBJECT PhysicalDeviceObject);
   virtual  void     onRemoveDevice (IN PDEVICE_OBJECT FilterDeviceObject, IN PDEVICE_OBJECT PhysicalDeviceObject);
   
            void     init_volume_request_dispatcher ();
//            void     initGuard ();
   
            void     clear ();
            void     queryParameters ();
            
            size_t   hex_string2byte_array (const wstring& hex_string, ptr_to_byte_array& result_array);

  private:
   UndoableDisk (const UndoableDisk&) {};
   UndoableDisk& operator=(const UndoableDisk& right) { return *this; };
   
  protected:
   PtrToIOCTLDevice             m_ptrIoctlDevice;
//   PtrToDiskGuard               m_safeDiskGuard;
//   PtrToDiskGuard               m_journalDiskGuard;

   undoable_license_t           m_license;
   undoable_customer_t          m_user;
   
//   KInterlockedCounter          m_volumeAdded;
//   KSemaphore                   m_syncTimeout;
//   WorkThread                   m_timeoutThread;
   
   ptr_to_undoable_config       m_config;
   config_set_t                 m_config_set;
   
   disk_guard_manager           m_disk_guard_manager;
}; // class UndoableDisk

#endif //_KERNEL_MODE_UD_H_
