//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     ioctldevice.h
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

#ifndef _KERNEL_MODE_IOCTL_DEVICE_H_
 #define _KERNEL_MODE_IOCTL_DEVICE_H_

#include <kclass/kbase.h>
#include <kclass/kiomanagerobjects.h>
#include <kclass/ksyncobjects.h>
#include <kclass/kioctlkerneldata.h>

#include "version.h"
#include "volumerequestdispatcher.h"
#include "authenticationinfo.h"
#include "diskguard.h"

//#ifdef _UD_MULTI_VOLUME_ 
    #include "undoable_config.h"
//#endif    

#include <list>
#include <functional>
#include <map>

using namespace kclass;
using namespace std;

class IOCTLDevice;
//******************************************************************//

class IOCTLDevice : public KDevice
{
  //
  // type definitions
  //
  public:
    class ioctl_resolver
    {
        public:
            ioctl_resolver () : m_pFun (NULL) {}
            explicit ioctl_resolver (NTSTATUS (IOCTLDevice::*pFun)(KIOCtlKernelData&)) 
                : m_pFun (pFun) 
            {
      
            } // ioctl_resolver
      
            NTSTATUS operator ()(IOCTLDevice* _this, KIOCtlKernelData& ioctlData) const 
            { 
                return (_this->*m_pFun) (ioctlData); 
            }
        private:
            NTSTATUS (IOCTLDevice::*m_pFun) (KIOCtlKernelData&);
    }; // ioctl_resolver

    typedef std::map<ULONG, ioctl_resolver>          IoctlResolver;
    typedef s_ptr <IOCTLDevice>                      PtrToIOCTLDevice;
    typedef s_ptr<VolumeRequestDispatcher>           PtrToVolumeRequestDispatcher;
    typedef DiskGuard::PtrToDiskGuard                PtrToDiskGuard;
    typedef VolumeRequestDispatcher::PtrToSafeVolume PtrToSafeVolume;

//#ifdef _UD_MULTI_VOLUME_   
    typedef config::undoable_config_t                undoable_config_t;
    typedef config::config_set_t                     config_set_t;
    typedef config::ptr_to_undoable_config           ptr_to_undoable_config;
//#endif

  protected:
    struct Client
    {
        Client ()
        {
        }
     
        AuthenticationInfo m_authInfo;
    };
   
    typedef s_ptr <Client>               PtrToClient;
    typedef map<void*, PtrToClient>      Clients;
   
    typedef map<void*, PIRP>             IrpQueue;
    typedef s_ptr <IrpQueue>             ptr_to_irp_queue;
   
    struct dispatcher_context_t
    {
        KSpin                        m_sync_wait_commit_irps;
        IrpQueue                     m_wait_commit_irps;    
    }; // struct dispatcher_context_t
    
    typedef s_ptr <dispatcher_context_t>            ptr_to_dispatcher_context;
    typedef map<void*, ptr_to_dispatcher_context>   dispatcher_list_t;
      
  //
  // methods
  //
  public:
//#ifdef _UD_MULTI_VOLUME_
                     IOCTLDevice (const PtrToKRequestDispatcher& dispatcher, config_set_t& config_set, DEVICE_TYPE deviceType, PWSTR pwszDeviceName, PWSTR pwszSymLinkName);
//#else
//                     IOCTLDevice (const PtrToKRequestDispatcher& dispatcher, undoable_config_t& config, DEVICE_TYPE deviceType, PWSTR pwszDeviceName, PWSTR pwszSymLinkName);
//#endif
   virtual          ~IOCTLDevice ();
              
            bool     onDriverEntry ();
            bool     onDriverUnload ();

            void     setSafeDiskGuard (const PtrToDiskGuard& diskGuard);
            void     setJournalDiskGuard (const PtrToDiskGuard& diskGuard);
            
            void     add_volume_dispatcher (PtrToVolumeRequestDispatcher& vol_req_dispatcher);
            
   virtual  bool     isReadyToDestroy () const;

  protected:
            void     initIoctlResolver ();

   //
   // request handlers functions
   //
   virtual  NTSTATUS onIrpDispatch (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);
   virtual  void     onIrpCancellation (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);

            NTSTATUS onIoDeviceControl (IN PVOID InputBuffer, IN ULONG InputBufferLength, OUT PVOID OutputBuffer, IN ULONG OutputBufferLength, IN ULONG IoControlCode, IN  PIRP pIrp);

            NTSTATUS defaultHandler (KIOCtlKernelData& ioctlData);

            NTSTATUS getVersion (KIOCtlKernelData& ioctlData);
            NTSTATUS queryUnload (KIOCtlKernelData& ioctlData);
            
            NTSTATUS getCurrentMode (KIOCtlKernelData& ioctlData);
            
            NTSTATUS getMode (KIOCtlKernelData& ioctlData);
            NTSTATUS getStartAction (KIOCtlKernelData& ioctlData);
            NTSTATUS getPassiveCounter (KIOCtlKernelData& ioctlData);
            NTSTATUS getSizeAdminArea (KIOCtlKernelData& ioctlData);
            
            NTSTATUS getVolumeInfo (KIOCtlKernelData& ioctlData);
            NTSTATUS getGuardInfo (KIOCtlKernelData& ioctlData);
            NTSTATUS getJournalInfo (KIOCtlKernelData& ioctlData);

#ifndef _UD_FREEWARE_            
            NTSTATUS getTrialCounter (KIOCtlKernelData& ioctlData);
            NTSTATUS isLicenseValid (KIOCtlKernelData& ioctlData);
#endif // _UD_FREEWARE_
            
            NTSTATUS getCtrlParams (KIOCtlKernelData& ioctlData);
            
            NTSTATUS setMode (KIOCtlKernelData& ioctlData);
            NTSTATUS setStartAction (KIOCtlKernelData& ioctlData);
            NTSTATUS setPassiveCounter (KIOCtlKernelData& ioctlData);
            NTSTATUS setSizeAdminArea (KIOCtlKernelData& ioctlData);
            
            NTSTATUS readAdminArea (KIOCtlKernelData& ioctlData);
            NTSTATUS writeAdminArea (KIOCtlKernelData& ioctlData);
            
            NTSTATUS setAuthenticationInfo (KIOCtlKernelData& ioctlData);
#ifndef _UD_FREEWARE_            
            NTSTATUS changePassword (KIOCtlKernelData& ioctlData);
            
            NTSTATUS onlineCommit (KIOCtlKernelData& ioctlData);
            
            NTSTATUS getCommitStatus (KIOCtlKernelData& ioctlData);
            NTSTATUS waitCommitFinished (KIOCtlKernelData& ioctlData);
#endif // _UD_FREEWARE_
            
            NTSTATUS getSafeVolumeNames (KIOCtlKernelData& ioctlData);

#ifndef _UD_FREEWARE_            
            NTSTATUS getUserId (KIOCtlKernelData& ioctlData);
#endif // _UD_FREEWARE_

            NTSTATUS getVolumeDeviceNames (KIOCtlKernelData& ioctlData);
            
            NTSTATUS completeRequest (IN PIRP pIrp, IN NTSTATUS status, IN ULONG info);
            
            PtrToClient getClient (PIRP irp);
            PtrToClient getClient (void* key);
            
            PIRP     getIrp (IrpQueue& irp_queue, void* key);

#ifndef _UD_FREEWARE_            
            void     complete_commit_callback (VolumeRequestDispatcher* vol_req_dispatcher);
#endif // _UD_FREEWARE_
            
            PtrToVolumeRequestDispatcher get_vol_req_dispatcher (KIOCtlKernelData& ioctlData);
            ptr_to_dispatcher_context    get_dispatcher_context (VolumeRequestDispatcher* vol_req_dispatcher);
  private:
//#ifdef _UD_MULTI_VOLUME_ 
                     IOCTLDevice (const IOCTLDevice& right) : m_config_set (right.m_config_set) {};
//#else
//                     IOCTLDevice (const IOCTLDevice& right) : m_config (right.m_config) {};
//#endif                     
       IOCTLDevice& operator= (const IOCTLDevice& right) { return *this; };
            
  //
  // data
  //
  public:
  protected:
   IoctlResolver                m_IoctlResolver;
//#ifndef _UD_MULTI_VOLUME_  
//   //PtrToVolumeRequestDispatcher m_volumeRqDispatcher;
//   undoable_config_t&           m_config;
//#endif   
   
   Clients                      m_clients;
   KSpin                        m_syncClients;

   PtrToDiskGuard               m_safeDiskGuard;
   PtrToDiskGuard               m_journalDiskGuard;
   
   KSpin                        m_sync_dispatchers;
   dispatcher_list_t            m_dispatcher_list;
   
//#ifdef _UD_MULTI_VOLUME_   
   config_set_t&                m_config_set;
//#endif
   
  private:
}; // IOCTLDevice

#endif // _KERNEL_MODE_IOCTL_DEVICE_H_




