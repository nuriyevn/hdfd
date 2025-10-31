//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     ioctldevice.cpp
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:13:33 2004
//  
// Revision History:
//  
////

#include <kclass/kutils.h>

#include "common_drv.h"
#include "undoabledisk.h"
#include "ioctldevice.h"
#include "controlparameters.h"
#include "guardpair.h"
#include "journalinfo.h"

#include <string>

using namespace kclass;
using namespace std;

//#ifdef _UD_MULTI_VOLUME_
IOCTLDevice::IOCTLDevice (const PtrToKRequestDispatcher& dispatcher, config_set_t& config_set, DEVICE_TYPE deviceType, PWSTR pwszDeviceName, PWSTR pwszSymLinkName)
 : KDevice (dispatcher, 0, deviceType, FILE_DEVICE_SECURE_OPEN, false, pwszDeviceName, pwszSymLinkName),
   m_config_set (config_set)
{
    for (config_set_t::iterator i = config_set.begin (); i != config_set.end (); ++i)
    {
DbgPrintMain(("\nIOCTLDevice::IOCTLDevice (): safe volume: %ws", ((*i).first).c_str ()));

        ptr_to_undoable_config config = (*i).second;
        
        add_volume_dispatcher (config->m_volume_req_dispatcher);
    }
    
    initIoctlResolver ();
} // IOCTLDevice
//#else
//IOCTLDevice::IOCTLDevice (const PtrToKRequestDispatcher& dispatcher, undoable_config_t& config, DEVICE_TYPE deviceType, PWSTR pwszDeviceName, PWSTR pwszSymLinkName)
// : KDevice (dispatcher, 0, deviceType, FILE_DEVICE_SECURE_OPEN, false, pwszDeviceName, pwszSymLinkName),
//   //m_volumeRqDispatcher (volumeRqDispatcher)
//   m_config (config)
//{
//    //kassert (true == IsValidSPtr (m_volumeRqDispatcher));
//    kassert (true == IsValidSPtr (m_config.m_volume_req_dispatcher));
//  
//    add_volume_dispatcher (m_config.m_volume_req_dispatcher);
//    
//    initIoctlResolver ();
//} // IOCTLDevice
//#endif // #ifdef _UD_MULTI_VOLUME_

IOCTLDevice::~IOCTLDevice ()
{
DbgPrintMain (("\nIOCTLDevice::~IOCTLDevice ()\n"));
  onDriverUnload ();
} // ~IOCTLDevice

bool IOCTLDevice::onDriverEntry ()
{
DbgPrintMain (("\nIOCTLDevice::onDriverEntry ()\n"));    
  bool bRes = false;
  
  if (
         NULL != systemObject ()
      && true == IsValidSPtr (m_ptrDriver->getHandlerResolver ())
     )
  {
    bRes = IsValidSPtr (m_ptrDriver->getHandlerResolver ()->getHandler (m_pDeviceObject, NULL));
  } // if (NULL != SystemObject ())

DbgPrintMain (("\nIOCTLDevice::onDriverEntry () - end, %u\n", bRes));    
  return bRes;
} // onDriverEntry

bool IOCTLDevice::onDriverUnload ()
{
DbgPrintMain (("\nIOCTLDevice::onDriverUnload ()\n"));

DbgPrintMain (("\nIOCTLDevice::onDriverUnload () - end\n"));  
  return true;
} // onDriverUnload

void IOCTLDevice::setSafeDiskGuard (const PtrToDiskGuard& diskGuard)
{
  m_safeDiskGuard = diskGuard;
} // setSafeDiskGuard

void IOCTLDevice::setJournalDiskGuard (const PtrToDiskGuard& diskGuard)
{
  m_journalDiskGuard = diskGuard;
} // setJournalDiskGuard

void IOCTLDevice::add_volume_dispatcher (PtrToVolumeRequestDispatcher& vol_req_dispatcher)
{
    if (NULL == vol_req_dispatcher.get ())
        return;
        
    KLocker locker (&m_sync_dispatchers);
    
    ptr_to_dispatcher_context dispatcher_context = ptr_to_dispatcher_context (new dispatcher_context_t ());
    if (NULL != dispatcher_context.get ())
        m_dispatcher_list [vol_req_dispatcher.get ()] = dispatcher_context;
} // add_volume_dispatcher

bool IOCTLDevice::isReadyToDestroy () const 
{ 
DbgPrintMain (("\nIOCTLDevice::isReadyToDestroy ()\n"));
  return true; 
} // IsReadyToDestroy

NTSTATUS IOCTLDevice::onIrpDispatch (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
  kassert (PASSIVE_LEVEL >= KeGetCurrentIrql());
  
  NTSTATUS NtStatus = STATUS_INVALID_DEVICE_REQUEST;
  //DbgPrintMain(("\nIOCTLDevice::onIrpDispatch\n"));

  pIrp->IoStatus.Status      = NtStatus;
  pIrp->IoStatus.Information = 0;

  PIO_STACK_LOCATION  irpStack;

  irpStack = IoGetCurrentIrpStackLocation (pIrp);
  //DbgPrintMain(("IOCTLDevice::DispatchFunction: MajorFunction = %08x\n", irpStack->MajorFunction));  

  switch(irpStack->MajorFunction)
  {
    case IRP_MJ_CREATE:
    {
DbgPrintMain (("\nIOCTLDevice::onIrpDispatch (IRP_MJ_CREATE): start add new client %08x", irpStack->FileObject));
         PtrToClient client (new Client ());
         m_syncClients.Lock ();
         m_clients [irpStack->FileObject] = client;
         m_syncClients.UnLock ();
         
DbgPrintMain (("\nIOCTLDevice::onIrpDispatch (IRP_MJ_CREATE): end add new client %08x", irpStack->FileObject));
         NtStatus = completeRequest (pIrp, STATUS_SUCCESS, 0);
         break;
    }     
    case IRP_MJ_CLEANUP:     
DbgPrintMain (("\nIOCTLDevice::onIrpDispatch (IRP_MJ_CLEANUP): start remove client %08x", irpStack->FileObject));
DbgPrintMain (("\nIOCTLDevice::onIrpDispatch (IRP_MJ_CLEANUP): end remove client %08x", irpStack->FileObject));
         NtStatus = completeRequest (pIrp, STATUS_SUCCESS, 0);
         break;
    case IRP_MJ_CLOSE:
    {     
DbgPrintMain (("\nIOCTLDevice::onIrpDispatch (IRP_MJ_CLOSE): start remove client %08x", irpStack->FileObject));
         PtrToClient client;

         m_syncClients.Lock ();
         Clients::iterator i = m_clients.find (irpStack->FileObject);
         if (i != m_clients.end ())
           client = (*i).second;
         if (true == IsValidSPtr (client))
           m_clients.erase (irpStack->FileObject);
         m_syncClients.UnLock ();
          
DbgPrintMain (("\nIOCTLDevice::onIrpDispatch (IRP_MJ_CLOSE): end remove client %08x", irpStack->FileObject));
         NtStatus = completeRequest (pIrp, STATUS_SUCCESS, 0);
         break;
    }
    case IRP_MJ_SHUTDOWN:
         NtStatus = completeRequest (pIrp, STATUS_SUCCESS, 0);
         break;
    case IRP_MJ_DEVICE_CONTROL:
    {
         PVOID inputBuffer        = pIrp->AssociatedIrp.SystemBuffer;
         ULONG inputBufferLength  = irpStack->Parameters.DeviceIoControl.InputBufferLength;
         PVOID outputBuffer       = pIrp->AssociatedIrp.SystemBuffer;
         ULONG outputBufferLength = irpStack->Parameters.DeviceIoControl.OutputBufferLength;
         ULONG ioControlCode      = irpStack->Parameters.DeviceIoControl.IoControlCode;
     
         if (pIrp->MdlAddress)
           outputBuffer = MmGetSystemAddressForMdl(pIrp->MdlAddress);
         NtStatus = onIoDeviceControl (
                            inputBuffer, inputBufferLength, 
                            outputBuffer, outputBufferLength,
                            ioControlCode, pIrp
                           );
         break;
    }     
    default:
         NtStatus = KDevice::onIrpDispatch (pDeviceObject, pIrp);
         break;
  } // switch(irpStack->MajorFunction)

  return NtStatus;
} // onIrpDispatch

NTSTATUS  
IOCTLDevice::onIoDeviceControl (
  IN  PVOID             InputBuffer, 
  IN  ULONG             InputBufferLength,
  OUT PVOID             OutputBuffer, 
  IN  ULONG             OutputBufferLength, 
  IN  ULONG             IoControlCode,
  IN  PIRP              pIrp
  )
{
DbgPrintMain (("\nIOCTLDevice::onIoDeviceControl (): ioctl = %08x", IoControlCode));

  NTSTATUS         NtStatus = STATUS_INVALID_DEVICE_REQUEST;
  KIOCtlKernelData ioctlData (InputBuffer, InputBufferLength, OutputBuffer, OutputBufferLength, IoControlCode, pIrp);
  
  pIrp->IoStatus.Information = 0;
  pIrp->IoStatus.Status      = NtStatus;
  
  IoctlResolver::iterator i = m_IoctlResolver.find (IoControlCode);
  if (PASSIVE_LEVEL >= KeGetCurrentIrql () &&  i != m_IoctlResolver.end ())
  {
    __try
    {
      NtStatus = ((*i).second) (this, ioctlData);
    }  
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
      NtStatus = completeRequest (ioctlData.getIrp (), STATUS_INVALID_PARAMETER, 0);
    }
  }
  else
  {
    NtStatus = completeRequest (pIrp, STATUS_INVALID_DEVICE_REQUEST, 0);
  }

DbgPrintMain (("\nIOCTLDevice::onIoDeviceControl (): ioctl = %08x, result = %08x", IoControlCode, NtStatus));
  return NtStatus;
} // onIoDeviceControl

void IOCTLDevice::onIrpCancellation (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
DbgPrintMain (("\nIOCTLDevice::onIrpCancellation () start"));

    IoReleaseCancelSpinLock (pIrp->CancelIrql);

    bool is_found = false;
    
    {
        KLocker locker (&m_sync_dispatchers);
        
        for (dispatcher_list_t::iterator i = m_dispatcher_list.begin (); i != m_dispatcher_list.end () && false == is_found; ++i)
        { // sync block start
DbgPrintMain (("\nIOCTLDevice::onIrpCancellation () [0]\n"));            
            ptr_to_dispatcher_context dispatcher_context = (*i).second;
            
            KLocker locker (&dispatcher_context->m_sync_wait_commit_irps);

            for (IrpQueue::iterator j = dispatcher_context->m_wait_commit_irps.begin (); j != dispatcher_context->m_wait_commit_irps.end (); ++j)
            {
DbgPrintMain (("\nIOCTLDevice::onIrpCancellation () [1]\n"));            
                if (pIrp == (*j).second)
                {
DbgPrintMain (("\nIOCTLDevice::onIrpCancellation () [x]\n"));
                    dispatcher_context->m_wait_commit_irps.erase (j);
                    is_found = true;
                    break;
                }
            }
        } // sync block end
    }
  
    //KDevice::onIrpCancellation (pDeviceObject, pIrp); // cancel irp
    completeRequest (pIrp, STATUS_CANCELLED, 0);
DbgPrintMain (("\nIOCTLDevice::onIrpCancellation () end\n"));    
} // onIrpCancellation

void IOCTLDevice::initIoctlResolver ()
{
    m_IoctlResolver[IOCTL_GET_VERSION]             = ioctl_resolver (&IOCTLDevice::getVersion);
    m_IoctlResolver[IOCTL_QUERY_UNLOAD]            = ioctl_resolver (&IOCTLDevice::queryUnload);
    m_IoctlResolver[IOCTL_GET_MODE]                = ioctl_resolver (&IOCTLDevice::getMode);
    m_IoctlResolver[IOCTL_GET_START_ACTION]        = ioctl_resolver (&IOCTLDevice::getStartAction);
    m_IoctlResolver[IOCTL_GET_PASSIVE_COUNTER]     = ioctl_resolver (&IOCTLDevice::getPassiveCounter);
    m_IoctlResolver[IOCTL_GET_SIZE_OF_ADMIN_AREA]  = ioctl_resolver (&IOCTLDevice::getSizeAdminArea);
    m_IoctlResolver[IOCTL_SET_MODE]                = ioctl_resolver (&IOCTLDevice::setMode);
    m_IoctlResolver[IOCTL_SET_START_ACTION]        = ioctl_resolver (&IOCTLDevice::setStartAction);
    m_IoctlResolver[IOCTL_SET_PASSIVE_COUNTER]     = ioctl_resolver (&IOCTLDevice::setPassiveCounter);
    m_IoctlResolver[IOCTL_SET_SIZE_OF_ADMIN_AREA]  = ioctl_resolver (&IOCTLDevice::setSizeAdminArea);
    m_IoctlResolver[IOCTL_READ_ADMIN_AREA]         = ioctl_resolver (&IOCTLDevice::readAdminArea);
    m_IoctlResolver[IOCTL_WRITE_ADMIN_AREA]        = ioctl_resolver (&IOCTLDevice::writeAdminArea);
    m_IoctlResolver[IOCTL_SET_AUTHENTICATION_INFO] = ioctl_resolver (&IOCTLDevice::setAuthenticationInfo);
#ifndef _UD_FREEWARE_
    m_IoctlResolver[IOCTL_CHANGE_PASSWORD]         = ioctl_resolver (&IOCTLDevice::changePassword);
#endif // _UD_FREEWARE_
    m_IoctlResolver[IOCTL_GET_VOLUME_INFO]         = ioctl_resolver (&IOCTLDevice::getVolumeInfo);
    m_IoctlResolver[IOCTL_GET_CURRENT_MODE]        = ioctl_resolver (&IOCTLDevice::getCurrentMode);
    m_IoctlResolver[IOCTL_GET_GUARD_INFO]          = ioctl_resolver (&IOCTLDevice::getGuardInfo);
    m_IoctlResolver[IOCTL_GET_JOURNAL_INFO]        = ioctl_resolver (&IOCTLDevice::getJournalInfo);
#ifndef _UD_FREEWARE_  
    m_IoctlResolver[IOCTL_GET_TRIAL_COUNTER]       = ioctl_resolver (&IOCTLDevice::getTrialCounter);
    m_IoctlResolver[IOCTL_IS_LICENSE_VALID]        = ioctl_resolver (&IOCTLDevice::isLicenseValid);
#endif // _UD_FREEWARE_
    m_IoctlResolver[IOCTL_GET_CTRL_PARAMS]         = ioctl_resolver (&IOCTLDevice::getCtrlParams);
#ifndef _UD_FREEWARE_  
    m_IoctlResolver[IOCTL_ONLINE_COMMIT]           = ioctl_resolver (&IOCTLDevice::onlineCommit);
    m_IoctlResolver[IOCTL_WAIT_COMMIT_FINISHED]    = ioctl_resolver (&IOCTLDevice::waitCommitFinished);
    m_IoctlResolver[IOCTL_GET_COMMIT_STATUS]       = ioctl_resolver (&IOCTLDevice::getCommitStatus);
#endif // _UD_FREEWARE_
    m_IoctlResolver[IOCTL_GET_SAFE_VOLUMES]        = ioctl_resolver (&IOCTLDevice::getSafeVolumeNames);
#ifndef _UD_FREEWARE_  
    m_IoctlResolver[IOCTL_GET_USER_ID]             = ioctl_resolver (&IOCTLDevice::getUserId);
#endif // _UD_FREEWARE_
    m_IoctlResolver[IOCTL_GET_VOLUME_DEVICE_NAMES] = ioctl_resolver (&IOCTLDevice::getVolumeDeviceNames);
} // InitIoctlResolver

NTSTATUS IOCTLDevice::defaultHandler (KIOCtlKernelData& ioctlData)
{
  return completeRequest (ioctlData.getIrp (), STATUS_INVALID_PARAMETER, 0);
} // DefaultHandler

NTSTATUS IOCTLDevice::getVersion (KIOCtlKernelData& ioctlData)
{
  if (true == ioctlData.getObjectOutputStream ().writeULong (ULONG (XX_DRIVER_VERSION)))
    return completeRequest (ioctlData.getIrp (), STATUS_SUCCESS, ioctlData.getObjectOutputStream ().size ());
  
  return completeRequest (ioctlData.getIrp (), STATUS_INVALID_PARAMETER, 0);
} // getVersion

NTSTATUS IOCTLDevice::queryUnload (KIOCtlKernelData& ioctlData)
{
  return completeRequest (ioctlData.getIrp (), STATUS_INVALID_PARAMETER, 0);
} // queryUnload

NTSTATUS IOCTLDevice::getMode (KIOCtlKernelData& ioctlData)
{
  PtrToVolumeRequestDispatcher volumeRqDispatcher = get_vol_req_dispatcher (ioctlData);
  if (true == IsValidSPtr (volumeRqDispatcher))
  {
    ControlParameters::Mode::mode_t mode = volumeRqDispatcher->getMode ();
    if (true == ioctlData.getObjectOutputStream ().writeInt (mode))
      return completeRequest (ioctlData.getIrp (), STATUS_SUCCESS, ioctlData.getObjectOutputStream ().size ());
  }
  
  return completeRequest (ioctlData.getIrp (), STATUS_INVALID_PARAMETER, 0);
} // getMode

NTSTATUS IOCTLDevice::getCurrentMode (KIOCtlKernelData& ioctlData)
{
  PtrToVolumeRequestDispatcher volumeRqDispatcher = get_vol_req_dispatcher (ioctlData);
  if (true == IsValidSPtr (volumeRqDispatcher))
  {
    ControlParameters::Mode::mode_t mode = volumeRqDispatcher->getCurrentMode ();
    if (true == ioctlData.getObjectOutputStream ().writeInt (mode))
      return completeRequest (ioctlData.getIrp (), STATUS_SUCCESS, ioctlData.getObjectOutputStream ().size ());
  }
  
  return completeRequest (ioctlData.getIrp (), STATUS_INVALID_PARAMETER, 0);
} // getStartMode

NTSTATUS IOCTLDevice::getStartAction (KIOCtlKernelData& ioctlData)
{
  PtrToVolumeRequestDispatcher volumeRqDispatcher = get_vol_req_dispatcher (ioctlData);
  if (true == IsValidSPtr (volumeRqDispatcher))
  {
    ControlParameters::Action::action_t action = volumeRqDispatcher->getStartAction ();
    if (true == ioctlData.getObjectOutputStream ().writeInt (action))
      return completeRequest (ioctlData.getIrp (), STATUS_SUCCESS, ioctlData.getObjectOutputStream ().size ());
  }
  
  return completeRequest (ioctlData.getIrp (), STATUS_INVALID_PARAMETER, 0);
} // getStartAction

NTSTATUS IOCTLDevice::getPassiveCounter (KIOCtlKernelData& ioctlData)
{
  PtrToVolumeRequestDispatcher volumeRqDispatcher = get_vol_req_dispatcher (ioctlData);
  if (true == IsValidSPtr (volumeRqDispatcher))
  {
    unsigned long counter = volumeRqDispatcher->getPassiveCounter ();
    if (true == ioctlData.getObjectOutputStream ().writeULong (counter))
      return completeRequest (ioctlData.getIrp (), STATUS_SUCCESS, ioctlData.getObjectOutputStream ().size ());
  }
  
  return completeRequest (ioctlData.getIrp (), STATUS_INVALID_PARAMETER, 0);
} // getPassiveCounter

NTSTATUS IOCTLDevice::getSizeAdminArea (KIOCtlKernelData& ioctlData)
{
  PtrToVolumeRequestDispatcher volumeRqDispatcher = get_vol_req_dispatcher (ioctlData);
  if (true == IsValidSPtr (volumeRqDispatcher))
  {
    size_t size = volumeRqDispatcher->getSizeAdminArea ();
    if (true == ioctlData.getObjectOutputStream ().writeULong (static_cast <unsigned long> (size)))
      return completeRequest (ioctlData.getIrp (), STATUS_SUCCESS, ioctlData.getObjectOutputStream ().size ());
  }
  
  return completeRequest (ioctlData.getIrp (), STATUS_INVALID_PARAMETER, 0);
} // getSizeAdminArea

NTSTATUS IOCTLDevice::getVolumeInfo (KIOCtlKernelData& ioctlData)
{
  PtrToVolumeRequestDispatcher volumeRqDispatcher = get_vol_req_dispatcher (ioctlData);
  if (true == IsValidSPtr (volumeRqDispatcher))
  {
    VolumePair volumeInfo;
    volumeRqDispatcher->getVolumeInfo (volumeInfo);
    
    if (true == ioctlData.getObjectOutputStream ().writeObject (volumeInfo))
      return completeRequest (ioctlData.getIrp (), STATUS_SUCCESS, ioctlData.getObjectOutputStream ().size ());
  }
  
  return completeRequest (ioctlData.getIrp (), STATUS_INVALID_PARAMETER, 0);
} // getVolumeInfo

NTSTATUS IOCTLDevice::getGuardInfo (KIOCtlKernelData& ioctlData)
{
    PtrToVolumeRequestDispatcher volumeRqDispatcher = get_vol_req_dispatcher (ioctlData);
    if (true == IsValidSPtr (volumeRqDispatcher))
    {
        GuardPair guardPair;
        volumeRqDispatcher->getGuardInfo (guardPair);

        if (true == ioctlData.getObjectOutputStream ().writeObject (guardPair))
            return completeRequest (ioctlData.getIrp (), STATUS_SUCCESS, ioctlData.getObjectOutputStream ().size ());

    }
    
    return completeRequest (ioctlData.getIrp (), STATUS_INVALID_PARAMETER, 0);
} // getGuardInfo

NTSTATUS IOCTLDevice::getJournalInfo (KIOCtlKernelData& ioctlData)
{
  PtrToVolumeRequestDispatcher volumeRqDispatcher = get_vol_req_dispatcher (ioctlData);
  if (true == IsValidSPtr (volumeRqDispatcher))
  {
    JournalInfo journalInfo;
    volumeRqDispatcher->getJournalInfo (journalInfo);
    
    if (true == ioctlData.getObjectOutputStream ().writeObject (journalInfo))
      return completeRequest (ioctlData.getIrp (), STATUS_SUCCESS, ioctlData.getObjectOutputStream ().size ());
  }
    
  return completeRequest (ioctlData.getIrp (), STATUS_INVALID_PARAMETER, 0);
} // getJournalInfo

#ifndef _UD_FREEWARE_
NTSTATUS IOCTLDevice::getTrialCounter (KIOCtlKernelData& ioctlData)
{
  PtrToVolumeRequestDispatcher volumeRqDispatcher = get_vol_req_dispatcher (ioctlData);
  if (true == IsValidSPtr (volumeRqDispatcher))
  {
    size_t trial_counter = volumeRqDispatcher->getTrialCounter ();
    if (true == ioctlData.getObjectOutputStream ().writeULong (static_cast <unsigned long> (trial_counter)))
      return completeRequest (ioctlData.getIrp (), STATUS_SUCCESS, ioctlData.getObjectOutputStream ().size ());
  }
  
  return completeRequest (ioctlData.getIrp (), STATUS_INVALID_PARAMETER, 0);
} // getTrialCounter

NTSTATUS IOCTLDevice::isLicenseValid (KIOCtlKernelData& ioctlData)
{
  PtrToVolumeRequestDispatcher volumeRqDispatcher = get_vol_req_dispatcher (ioctlData);
  if (true == IsValidSPtr (volumeRqDispatcher))
  {
    bool is_license_valid = volumeRqDispatcher->isLicenseValid ();
    if (true == ioctlData.getObjectOutputStream ().writeBool (is_license_valid))
      return completeRequest (ioctlData.getIrp (), STATUS_SUCCESS, ioctlData.getObjectOutputStream ().size ());
  }
  
  return completeRequest (ioctlData.getIrp (), STATUS_INVALID_PARAMETER, 0);
} // isLicenseValid
#endif // _UD_FREEWARE_

NTSTATUS IOCTLDevice::getCtrlParams (KIOCtlKernelData& ioctlData)
{
  PtrToVolumeRequestDispatcher volumeRqDispatcher = get_vol_req_dispatcher (ioctlData);
  if (true == IsValidSPtr (volumeRqDispatcher))
  {
    ControlParameters params;
    volumeRqDispatcher->getCtrlParams (params);
    
    if (true == ioctlData.getObjectOutputStream ().writeObject (params))
      return completeRequest (ioctlData.getIrp (), STATUS_SUCCESS, ioctlData.getObjectOutputStream ().size ());
  }
    
  return completeRequest (ioctlData.getIrp (), STATUS_INVALID_PARAMETER, 0);
} // getJournalInfo

NTSTATUS IOCTLDevice::setMode (KIOCtlKernelData& ioctlData)
{
  PtrToVolumeRequestDispatcher volumeRqDispatcher = get_vol_req_dispatcher (ioctlData);
  PtrToClient  client = getClient (ioctlData.getIrp ());
  if (true == IsValidSPtr (volumeRqDispatcher) && true == IsValidSPtr (client))
  {
    int mode;
    if (1 == ioctlData.getObjectInputStream ().readInt (&mode, 1))
    {
      if (true == volumeRqDispatcher->setMode (static_cast <ControlParameters::Mode::mode_t> (mode), client->m_authInfo))
        return completeRequest (ioctlData.getIrp (), STATUS_SUCCESS, 0);
    }
  }
  
  return completeRequest (ioctlData.getIrp (), STATUS_INVALID_PARAMETER, 0);
} // setMode

NTSTATUS IOCTLDevice::setStartAction (KIOCtlKernelData& ioctlData)
{
  PtrToVolumeRequestDispatcher volumeRqDispatcher = get_vol_req_dispatcher (ioctlData);
  PtrToClient  client = getClient (ioctlData.getIrp ());
  if (true == IsValidSPtr (volumeRqDispatcher) && true == IsValidSPtr (client))
  {
    int action;
    if (1 == ioctlData.getObjectInputStream ().readInt (&action, 1))
    {
      if (true == volumeRqDispatcher->setStartAction (static_cast <ControlParameters::Action::action_t> (action), client->m_authInfo))
        return completeRequest (ioctlData.getIrp (), STATUS_SUCCESS, 0);
    }
  }
  
  return completeRequest (ioctlData.getIrp (), STATUS_INVALID_PARAMETER, 0);
} // setStartAction

NTSTATUS IOCTLDevice::setPassiveCounter (KIOCtlKernelData& ioctlData)
{
  PtrToVolumeRequestDispatcher volumeRqDispatcher = get_vol_req_dispatcher (ioctlData);
  PtrToClient  client = getClient (ioctlData.getIrp ());
  if (true == IsValidSPtr (volumeRqDispatcher) && true == IsValidSPtr (client))
  {
    unsigned long counter;
    if (1 == ioctlData.getObjectInputStream ().readULong (&counter, 1))
    {
      if (true == volumeRqDispatcher->setPassiveCounter (counter, client->m_authInfo))
        return completeRequest (ioctlData.getIrp (), STATUS_SUCCESS, 0);
    }
  }
  
  return completeRequest (ioctlData.getIrp (), STATUS_INVALID_PARAMETER, 0);
} // setPassiveCounter

NTSTATUS IOCTLDevice::setSizeAdminArea (KIOCtlKernelData& ioctlData)
{
  PtrToVolumeRequestDispatcher volumeRqDispatcher = get_vol_req_dispatcher (ioctlData);
  PtrToClient  client = getClient (ioctlData.getIrp ());
  if (true == IsValidSPtr (volumeRqDispatcher) && true == IsValidSPtr (client))
  {
    unsigned long size;
    if (1 == ioctlData.getObjectInputStream ().readULong (&size, 1))
    {
      if (true == volumeRqDispatcher->setSizeAdminArea (size, client->m_authInfo))
        return completeRequest (ioctlData.getIrp (), STATUS_SUCCESS, 0);
    }
  }
  
  return completeRequest (ioctlData.getIrp (), STATUS_INVALID_PARAMETER, 0);
} // setSizeAdminArea

NTSTATUS IOCTLDevice::readAdminArea (KIOCtlKernelData& ioctlData)
{
  PtrToVolumeRequestDispatcher volumeRqDispatcher = get_vol_req_dispatcher (ioctlData);
  PtrToClient  client = getClient (ioctlData.getIrp ());
  if (true == IsValidSPtr (volumeRqDispatcher) && true == IsValidSPtr (client))
  {
    size_t result = volumeRqDispatcher->readAdminArea (ioctlData.getOutputBuffer (), ioctlData.getOutputBufferLength (), client->m_authInfo);
    if (0 != result)
      return completeRequest (ioctlData.getIrp (), STATUS_SUCCESS, static_cast <ULONG> (result));
  }
  
  return completeRequest (ioctlData.getIrp (), STATUS_INVALID_PARAMETER, 0);
} // readAdminArea

NTSTATUS IOCTLDevice::writeAdminArea (KIOCtlKernelData& ioctlData)
{
  PtrToVolumeRequestDispatcher volumeRqDispatcher = get_vol_req_dispatcher (ioctlData);
  PtrToClient  client = getClient (ioctlData.getIrp ());
  if (true == IsValidSPtr (volumeRqDispatcher) && true == IsValidSPtr (client))
  {
    size_t result = volumeRqDispatcher->writeAdminArea (ioctlData.getInputBuffer (), ioctlData.getInputBufferLength (), client->m_authInfo);
    if (0 != result)
      return completeRequest (ioctlData.getIrp (), STATUS_SUCCESS, static_cast <ULONG> (result));
  }
  
  return completeRequest (ioctlData.getIrp (), STATUS_INVALID_PARAMETER, 0);
} // writeAdminArea

NTSTATUS IOCTLDevice::setAuthenticationInfo (KIOCtlKernelData& ioctlData)
{
  PIO_STACK_LOCATION stack  = IoGetCurrentIrpStackLocation (ioctlData.getIrp ());
  PtrToClient        client = getClient (stack->FileObject);
  
  if (true == IsValidSPtr (client))
  {
    if (1 == ioctlData.getObjectInputStream ().readObject (client->m_authInfo))
    {
DbgPrintMain (("\nIOCTLDevice::setAuthenticationInfo (): pwd = %s", client->m_authInfo.m_password.c_str ()));    
      return completeRequest (ioctlData.getIrp (), STATUS_SUCCESS, 0);
    }  
  }  
  
  return completeRequest (ioctlData.getIrp (), STATUS_INVALID_PARAMETER, 0);
} // setAuthenticationInfo

#ifndef _UD_FREEWARE_
NTSTATUS IOCTLDevice::changePassword (KIOCtlKernelData& ioctlData)
{
  PtrToVolumeRequestDispatcher volumeRqDispatcher = get_vol_req_dispatcher (ioctlData);
  PIO_STACK_LOCATION stack  = IoGetCurrentIrpStackLocation (ioctlData.getIrp ());
  PtrToClient        client = getClient (stack->FileObject);
  
  if (true == IsValidSPtr (volumeRqDispatcher) && true == IsValidSPtr (client))
  {
    string password;
    readString (ioctlData.getObjectInputStream (), password);
    
    if (true == volumeRqDispatcher->changePassword (password, client->m_authInfo))
      return completeRequest (ioctlData.getIrp (), STATUS_SUCCESS, 0);
  }  
  
  return completeRequest (ioctlData.getIrp (), STATUS_INVALID_PARAMETER, 0);
} // changePassword

NTSTATUS IOCTLDevice::onlineCommit (KIOCtlKernelData& ioctlData)
{
    PtrToVolumeRequestDispatcher volumeRqDispatcher = get_vol_req_dispatcher (ioctlData);
    PIO_STACK_LOCATION stack  = IoGetCurrentIrpStackLocation (ioctlData.getIrp ());
    PtrToClient        client = getClient (stack->FileObject);
  
    if (true == IsValidSPtr (volumeRqDispatcher) && true == IsValidSPtr (client))
    {
        if (true == volumeRqDispatcher->online_commit (client->m_authInfo, kclass::callback::make_callback<IOCTLDevice, VolumeRequestDispatcher*, void, &IOCTLDevice::complete_commit_callback>(this)))
            return completeRequest (ioctlData.getIrp (), STATUS_SUCCESS, 0);
    }
    
    return completeRequest (ioctlData.getIrp (), STATUS_INVALID_PARAMETER, 0);
} // onlineCommit

NTSTATUS IOCTLDevice::getCommitStatus (KIOCtlKernelData& ioctlData)
{
    PtrToVolumeRequestDispatcher volumeRqDispatcher = get_vol_req_dispatcher (ioctlData);
    PIO_STACK_LOCATION stack       = IoGetCurrentIrpStackLocation (ioctlData.getIrp ());
    PtrToClient        client      = getClient (stack->FileObject);
    NTSTATUS           status      = STATUS_INVALID_PARAMETER;
    ULONG              return_size = 0;
    
    if (true == IsValidSPtr (volumeRqDispatcher) && true == IsValidSPtr (client))
    {
        online_commit::state_t commit_state = volumeRqDispatcher->get_online_commit_state ();
        if (true == ioctlData.getObjectOutputStream ().writeInt (commit_state))
        {
            return_size = ioctlData.getObjectOutputStream ().size ();
            status = STATUS_SUCCESS;    
        }
    }
    
    return completeRequest (ioctlData.getIrp (), status, return_size);
} // getCommitStatus
#endif // _UD_FREEWARE_

NTSTATUS IOCTLDevice::getSafeVolumeNames (KIOCtlKernelData& ioctlData)
{
    PIO_STACK_LOCATION stack       = IoGetCurrentIrpStackLocation (ioctlData.getIrp ());
    PtrToClient        client      = getClient (stack->FileObject);
    NTSTATUS           status      = STATUS_INVALID_PARAMETER;
    ULONG              return_size = 0;
    
    if (true == IsValidSPtr (client))
    {
#ifdef _UD_MULTI_VOLUME_        
        if (ioctlData.getObjectOutputStream ().sizeofUInt () == ioctlData.getOutputBufferLength ())
        {
            string                              safe_volume;
            KIOCtlKernelData::ByteOutputStream  out_stream;
            ObjectOutputStream                  obj_out_stream (out_stream);
            
            obj_out_stream.writeUInt (m_config_set.size ());
            for (config_set_t::iterator i = m_config_set.begin (); i != m_config_set.end (); ++i)
            {
                safe_volume.clear ();
                kclass::wstring2string (safe_volume, (*i).first);
                
                writeString (obj_out_stream, safe_volume);
            }
            
            ioctlData.getObjectOutputStream ().writeUInt (obj_out_stream.size ());
            status      = STATUS_SUCCESS;
            return_size = ioctlData.getObjectOutputStream ().size ();
DbgPrintMain (("\nIOCTLDevice::getSafeVolumeNames (): required size = %u (%u)", obj_out_stream.size (), out_stream.size ()));                
        }
        else
        {
//DbgPrintMain (("\nIOCTLDevice::getSafeVolumeNames (): [0]"));   
            string              safe_volume;
            ObjectOutputStream& obj_out_stream = ioctlData.getObjectOutputStream ();
            
            obj_out_stream.writeUInt (m_config_set.size ());
            for (config_set_t::iterator i = m_config_set.begin (); i != m_config_set.end (); ++i)
            {
                safe_volume.clear ();
                kclass::wstring2string (safe_volume, (*i).first);
                
                writeString (obj_out_stream, safe_volume);
            }
            
//DbgPrintMain (("\nIOCTLDevice::getSafeVolumeNames (): [1] %u", obj_out_stream.size ()));
            
            status      = STATUS_SUCCESS;
            return_size = obj_out_stream.size ();
        }
#else
        PtrToVolumeRequestDispatcher volumeRqDispatcher = get_vol_req_dispatcher (ioctlData);
        string                       safe_volume;
        
        if (true == IsValidSPtr (volumeRqDispatcher))
        {
            PtrToSafeVolume safe_vol = volumeRqDispatcher->getSafeVolume ();
            if (ioctlData.getObjectOutputStream ().sizeofUInt () == ioctlData.getOutputBufferLength ())
            {
                KIOCtlKernelData::ByteOutputStream  out_stream;
                ObjectOutputStream                  obj_out_stream (out_stream);
                
                wstring name_w;
                safe_vol->getTargetDeviceName (name_w);
                
                safe_volume.clear ();
                kclass::wstring2string (safe_volume, name_w);
                
                obj_out_stream.writeUInt (1); // one safe volume
                writeString (obj_out_stream, safe_volume);
                
                ioctlData.getObjectOutputStream ().writeUInt (obj_out_stream.size ());
                status      = STATUS_SUCCESS;
                return_size = ioctlData.getObjectOutputStream ().size (); 
            }
            else
            {
                ObjectOutputStream& obj_out_stream = ioctlData.getObjectOutputStream ();
                
                wstring name_w;
                safe_vol->getTargetDeviceName (name_w);
                
                safe_volume.clear ();
                kclass::wstring2string (safe_volume, name_w);
                
                obj_out_stream.writeUInt (1); // one safe volume
                writeString (obj_out_stream, safe_volume);
                
                status      = STATUS_SUCCESS;
                return_size = obj_out_stream.size ();    
            }
        }
#endif // #ifdef _UD_MULTI_VOLUME_        
    }
    
    return completeRequest (ioctlData.getIrp (), status, return_size);
} // getSafeVolumeNames

#ifndef _UD_FREEWARE_
NTSTATUS IOCTLDevice::getUserId (KIOCtlKernelData& ioctlData)
{
    PtrToVolumeRequestDispatcher volumeRqDispatcher = get_vol_req_dispatcher (ioctlData);
    PIO_STACK_LOCATION stack       = IoGetCurrentIrpStackLocation (ioctlData.getIrp ());
    PtrToClient        client      = getClient (stack->FileObject);
    NTSTATUS           status      = STATUS_INVALID_PARAMETER;
    ULONG              return_size = 0;
    
    if (true == IsValidSPtr (volumeRqDispatcher) && true == IsValidSPtr (client))
    {
        size_t              user_id_length = 0;
        ptr_to_byte_array   user_id        = volumeRqDispatcher->getUserIdentifier (user_id_length);
        
        if (user_id_length > ioctlData.getOutputBufferLength ())
        {
            return_size = static_cast<ULONG> (user_id_length);
            status = STATUS_SUCCESS;//STATUS_BUFFER_TOO_SMALL;
        }
        else
        {
            return_size = ioctlData.getObjectOutputStream ().writeUChar (user_id.get (), static_cast<int> (user_id_length));
            status = STATUS_SUCCESS;
        }
    }
    
    return completeRequest (ioctlData.getIrp (), status, return_size);
} // getUserId

NTSTATUS IOCTLDevice::waitCommitFinished (KIOCtlKernelData& ioctlData)
{
    PtrToVolumeRequestDispatcher volumeRqDispatcher = get_vol_req_dispatcher (ioctlData);
    ptr_to_dispatcher_context    dispatcher_context = get_dispatcher_context (volumeRqDispatcher.get ());
    PIO_STACK_LOCATION stack       = IoGetCurrentIrpStackLocation (ioctlData.getIrp ());
    PtrToClient        client      = getClient (stack->FileObject);
    NTSTATUS           status      = STATUS_INVALID_PARAMETER;
    ULONG              return_size = 0;
   
    if (true == IsValidSPtr (volumeRqDispatcher) && NULL != dispatcher_context.get () && true == IsValidSPtr (client))
    {
        online_commit::state_t commit_state;
        
        { // sync block start
            KLocker locker (&dispatcher_context->m_sync_wait_commit_irps);
            
            commit_state = volumeRqDispatcher->get_online_commit_state ();
            if (online_commit::state::started == commit_state)
            {
                PIRP waited_irp = getIrp (dispatcher_context->m_wait_commit_irps, stack->FileObject);
                if (NULL != waited_irp)
                {
                    status = STATUS_INSUFFICIENT_RESOURCES;
                }    
                else    
                {
                    setCancelRoutine (ioctlData.getIrp (), true);
                    if (TRUE == ioctlData.getIrp ()->Cancel)
                    {
			            resetCancelRoutine (ioctlData.getIrp (), true);
                        status = STATUS_CANCELLED;
                    }
                    else
                    {
                        dispatcher_context->m_wait_commit_irps [stack->FileObject] = ioctlData.getIrp ();
                        IoMarkIrpPending (ioctlData.getIrp ());
                        status = STATUS_PENDING;
                    }
                } // else if (NULL == waited_irp)
            } // if (online_commit::state::started == commit_state)
            else
            {
                status = STATUS_SUCCESS;
            } // else if (online_commit::state::started == commit_state)
        } // sync block end
        
        if (true == ioctlData.getObjectOutputStream ().writeInt (commit_state))
            return_size = ioctlData.getObjectOutputStream ().size ();
    } // if (true == IsValidSPtr (client))
    
    return completeRequest (ioctlData.getIrp (), status, return_size);
} // waitCommitFinished

void IOCTLDevice::complete_commit_callback (VolumeRequestDispatcher* vol_req_dispatcher)
{
DbgPrintMain (("\nIOCTLDevice::complete_commit_callback () start"));
    ptr_to_dispatcher_context    dispatcher_context = get_dispatcher_context (vol_req_dispatcher);
    online_commit::state_t       commit_state       = vol_req_dispatcher->get_online_commit_state ();
    
    if (NULL != dispatcher_context.get ())
    { // sync block start
        KLocker locker (&dispatcher_context->m_sync_wait_commit_irps);
        
        for (IrpQueue::iterator i = dispatcher_context->m_wait_commit_irps.begin (); i != dispatcher_context->m_wait_commit_irps.end (); ++i)
        {
            PIRP irp = (*i).second;
            KIOCtlKernelData ioctlData (NULL, 0, irp->AssociatedIrp.SystemBuffer, (IoGetCurrentIrpStackLocation (irp))->Parameters.DeviceIoControl.OutputBufferLength, IOCTL_WAIT_COMMIT_FINISHED, irp);
            
            resetCancelRoutine (irp, true);
DbgPrintMain (("\nIOCTLDevice::complete_commit_callback () complete pending ipr = %08x", ioctlData.getIrp ()));            
            if (true == ioctlData.getObjectOutputStream ().writeInt (commit_state))
                completeRequest (ioctlData.getIrp (), STATUS_SUCCESS, ioctlData.getObjectOutputStream ().size ());
            else    
                completeRequest (ioctlData.getIrp (), STATUS_SUCCESS, 0);
        } // for (...)
        
        dispatcher_context->m_wait_commit_irps.clear ();
    } // sync block end
DbgPrintMain (("\nIOCTLDevice::complete_commit_callback () end\n"));
} // complete_commit_callback
#endif // _UD_FREEWARE_

NTSTATUS IOCTLDevice::getVolumeDeviceNames (KIOCtlKernelData& ioctlData)
{
    PIO_STACK_LOCATION stack       = IoGetCurrentIrpStackLocation (ioctlData.getIrp ());
    PtrToClient        client      = getClient (stack->FileObject);
    NTSTATUS           status      = STATUS_INVALID_PARAMETER;
    ULONG              return_size = 0;
    
    if (true == IsValidSPtr (client))
    {
        kclass::device_names_map_t          dev_names;
        KIOCtlKernelData::ByteOutputStream  local_out_stream;
        ObjectOutputStream                  local_obj_out_stream (local_out_stream);
        ObjectOutputStream*                 obj_out_stream = &ioctlData.getObjectOutputStream ();

        if (ioctlData.getObjectOutputStream ().sizeofUInt () == ioctlData.getOutputBufferLength ())
            obj_out_stream = &local_obj_out_stream;
        
        kclass::get_volume_device_names (dev_names);
        
        if (0 != dev_names.size ())
        {
            (*obj_out_stream).writeUInt (dev_names.size ());
            for (kclass::device_names_map_t::const_iterator i = dev_names.begin (); i != dev_names.end (); ++i)
            {
                kstream::writeString (*obj_out_stream, (*i).first);
                kstream::writeString (*obj_out_stream, (*i).second);
            }
        
            if (obj_out_stream == &local_obj_out_stream)
            {
                ioctlData.getObjectOutputStream ().writeUInt ((*obj_out_stream).size ());
DbgPrintMain (("\nIOCTLDevice::getVolumeDeviceNames (): required size = %u (%u)", (*obj_out_stream).size (), local_out_stream.size ()));                
            }
        } // if (0 != dev_names.size ())
        else
        {
DbgPrintMain (("\nIOCTLDevice::getVolumeDeviceNames (): required size = %u (%u)", (*obj_out_stream).size (), local_out_stream.size ()));                
        }
            
        status      = STATUS_SUCCESS;
        return_size = ioctlData.getObjectOutputStream ().size ();
    } // if (true == IsValidSPtr (client))
    
    return completeRequest (ioctlData.getIrp (), status, return_size);
} // getVolumeDeviceNames

NTSTATUS IOCTLDevice::completeRequest (IN PIRP pIrp, IN NTSTATUS status, IN ULONG info)
{
    pIrp->IoStatus.Information = info;
    
    if (STATUS_PENDING != status)
    {
        pIrp->IoStatus.Status = status;
        IoCompleteRequest (pIrp, IO_NO_INCREMENT);
    }
    
DbgPrintMain (("\nIOCTLDevice::completeRequest () status = %08x, result_info = %u\n", status, info));    
    return status;
} // completeRequest

IOCTLDevice::PtrToClient IOCTLDevice::getClient (PIRP irp)
{
  PIO_STACK_LOCATION stack  = IoGetCurrentIrpStackLocation (irp);
  return getClient (stack->FileObject);
} // getClient

IOCTLDevice::PtrToClient IOCTLDevice::getClient (void* key)
{
  PtrToClient client;

  m_syncClients.Lock ();
  Clients::iterator i = m_clients.find (key);
  if (i != m_clients.end ())
    client = (*i).second;
  m_syncClients.UnLock ();
  
  return client;
} // getClient

PIRP IOCTLDevice::getIrp (IrpQueue& irp_queue, void* key)
{
    PIRP irp = NULL; 

    IrpQueue::iterator i = irp_queue.find (key);
    if (i != irp_queue.end ())
        irp = (*i).second;

    return irp;
} // getIrp

IOCTLDevice::PtrToVolumeRequestDispatcher IOCTLDevice::get_vol_req_dispatcher (KIOCtlKernelData& ioctlData)
{
#ifdef _UD_MULTI_VOLUME_
    string safe_volume_link;
    readString (ioctlData.getObjectInputStream (), safe_volume_link);
    
//DbgPrintMain(("\nIOCTLDevice::get_vol_req_dispatcher (): get safe volume: %s", safe_volume_link.c_str ()));    
    
    wstring safe_volume_link_w;
    string2wstring (safe_volume_link_w, safe_volume_link);

//DbgPrintMain(("\nIOCTLDevice::get_vol_req_dispatcher (): w_safe volume: %ws", safe_volume_link_w.c_str ()));    
    
    config_set_t::iterator i = m_config_set.find (safe_volume_link_w);
    if (i != m_config_set.end ())
        return ((*i).second)->m_volume_req_dispatcher;

DbgPrintMain(("\nIOCTLDevice::get_vol_req_dispatcher (): no dispatcher!!!!"));    
   
    return PtrToVolumeRequestDispatcher ();
#else
    // fake volume name
    string safe_volume_link;
    readString (ioctlData.getObjectInputStream (), safe_volume_link);

    //return m_volumeRqDispatcher;
    //return m_config.m_volume_req_dispatcher;
    
    config_set_t::iterator i = m_config_set.begin ();
    if (i != m_config_set.end ())
        return ((*i).second)->m_volume_req_dispatcher;

DbgPrintMain(("\nIOCTLDevice::get_vol_req_dispatcher (): no dispatcher!!!!"));    
   
    return PtrToVolumeRequestDispatcher ();
#endif
} // get_vol_req_dispatcher

IOCTLDevice::ptr_to_dispatcher_context IOCTLDevice::get_dispatcher_context (VolumeRequestDispatcher* vol_req_dispatcher)
{
    KLocker locker (&m_sync_dispatchers);
    
    dispatcher_list_t::iterator i = m_dispatcher_list.find (vol_req_dispatcher);
    if (i != m_dispatcher_list.end ())
        return (*i).second;
    
    return ptr_to_dispatcher_context ();
} // get_irp_queue