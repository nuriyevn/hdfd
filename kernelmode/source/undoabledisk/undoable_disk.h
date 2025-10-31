
#ifndef _kernel_mode_undoable_disk_h_
 #define _kernel_mode_undoable_disk_h_

#include <kclass/kbase.h>
#include <kclass/kiomanagerobjects.h>
#include <kclass/kioctlkerneldata.h>
#include <kclass/ksyncobjects.h>
#include <kclass/kutils.h>

#include <string>
#include <functional>
#include <hash_map>

#include "ioctldevice.h"
#include "disk_guard_manager.h"
#include "undoable_config.h"

using namespace kclass;
using namespace std;

class volume_filter_guard;
class VolumeRequestDispatcher;
//class SafeVolume;
class undoable_disk;
//class file_journal_volume;
//******************************************************************//

class undoable_disk : public KDriver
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

//   typedef s_ptr<SafeVolume>                   ptr_to_safe_volume;
//   typedef s_ptr<file_journal_volume>          ptr_to_file_journal_volume;
   
   typedef IOCTLDevice::undoable_config_t      undoable_config_t;
   typedef IOCTLDevice::config_set_t           config_set_t;
   typedef config::undoable_license_t          undoable_license_t;
   typedef config::undoable_customer_t         undoable_customer_t;
   typedef IOCTLDevice::ptr_to_undoable_config ptr_to_undoable_config;
  
  protected:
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
                     undoable_disk (PDRIVER_OBJECT pDriverObject, PUNICODE_STRING RegistryPath, PtrToKHandlerResolver& ptrHandlerResolver);
   virtual          ~undoable_disk ();
   
   virtual  NTSTATUS onAddDevice (IN PDRIVER_OBJECT DriverObject, IN PDEVICE_OBJECT PhysicalDeviceObject);
   virtual  void     onRemoveDevice (IN PDEVICE_OBJECT FilterDeviceObject, IN PDEVICE_OBJECT PhysicalDeviceObject);
   
            void     init_volume_request_dispatcher (ptr_to_undoable_config& config);
            void     clear ();
            
            void     query_parameters ();
            bool     query_parameters (KRegistryKey& parent_key, wstring& config_key_name, ptr_to_undoable_config& volume_config);
            
            //bool     init_safe_volume (PDEVICE_OBJECT volume_device_object, ptr_to_undoable_config& config);
            //bool     init_virtual_journal_volume (ptr_to_safe_volume& safe_volume, ptr_to_undoable_config& config);
            //ptr_to_byte_array get_disk_id (const wstring& safe_volume_link_name, size_t& disk_id_length);
            size_t   hex_string2byte_array (const wstring& hex_string, ptr_to_byte_array& result_array);


			bool	 get_filter_type ();

  private:
   undoable_disk (const undoable_disk&) {};
   undoable_disk& operator=(const undoable_disk& right) { return *this; };
   
  protected:
   PtrToIOCTLDevice             m_ptrIoctlDevice;

   //ptr_to_byte_array            m_license;
   //size_t                       m_license_length;
   undoable_license_t           m_license;
   undoable_customer_t          m_user;
   
   KInterlockedCounter          m_volumeAdded;
   
   config_set_t                 m_config_set;
   disk_guard_manager           m_disk_guard_manager;

   bool							m_is_upper_filter;
}; // class UndoableDisk

#endif //_KERNEL_MODE_UD_H_
