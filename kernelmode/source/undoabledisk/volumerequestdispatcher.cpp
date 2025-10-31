
#include "volumerequestdispatcher.h"
#include "ctrlparamsupport.h"

#ifndef _UD_FREEWARE_
#include "license/license.h"
#endif // _UD_FREEWARE_
#include "file_space/file_space_support.h"

#include <kclass/kstreams.h>
#include <kclass/kutils.h>

using namespace kclass;
using namespace std;

#define _FORCE_DEFERRED_IO_ 1

using kclass::sguard::scope_guard;
using kclass::sguard::make_guard;

VolumeRequestDispatcher::VolumeRequestDispatcher (JournalFactory& journal_factory, disk_guard_manager& guard_manager) 
 : m_logger (KLogger::Instance ()),
   m_mode (ControlParameters::Mode::Passive),
   m_installTime (0),
   m_ctrlParams (0),
   m_dispatcher_ready_event (NotificationEvent, false),
#ifndef _UD_FREEWARE_
   m_license_length (0),
   m_user_id_length (0),
   m_is_license_valid (false),
   m_trial_counter (0),
   m_online_commit_thread (NULL),
   m_online_commit_state (online_commit::state::not_started),
#endif // _UD_FREEWARE_   
   m_journal_factory (journal_factory),
   m_disk_guard_manager (guard_manager)
{
    m_offsetToControlArea.QuadPart = 0;
    m_offsetToAdminArea.QuadPart   = 0;
} // VolumeRequestDispatcher

VolumeRequestDispatcher::~VolumeRequestDispatcher ()
{

} // ~VolumeRequestDispatcher

void VolumeRequestDispatcher::clear ()
{
    setSafeVolume (PtrToSafeVolume (NULL), L"");
    setJournalVolume (PtrToJournalVolume (NULL), L"");
} // clear

void VolumeRequestDispatcher::setSafeVolume (PtrToSafeVolume& safeVolume, const wstring& volume_link_name)
{
    m_safeVolume = safeVolume;
    
    if (false == IsValidSPtr (safeVolume))
        m_volumeReady.Decrement ();
    else
        m_safe_volume_link_name = volume_link_name;
} // setSafeVolume

void VolumeRequestDispatcher::setJournalVolume (PtrToJournalVolume& journalVolume, const wstring& volume_link_name)
{
    m_journalVolume = journalVolume;
    
    if (false == IsValidSPtr (journalVolume))
        m_volumeReady.Decrement ();
    else
        m_journal_volume_link_name = volume_link_name;
} // setJournalVolume

void VolumeRequestDispatcher::setInstallTime (unsigned __int64 installTime)
{
    m_installTime = installTime;
} // setInstallTime

#ifndef _UD_FREEWARE_
void VolumeRequestDispatcher::setLicense (ptr_to_byte_array& license, size_t license_length)
{
    m_license_length = license_length;
    m_license        = license;
} // setLicense

void VolumeRequestDispatcher::setUserIdentifier (ptr_to_byte_array& user_id, size_t user_id_length)
{
    if (0 >= user_id_length || NULL == user_id.get ())
        return;
        
    m_user_id        = user_id;
    m_user_id_length = user_id_length;
} // setUserIdentifier

ptr_to_byte_array VolumeRequestDispatcher::getUserIdentifier (size_t& user_id_length) const
{
    user_id_length = m_user_id_length;
    return m_user_id;
} // getDiskIdentifier
#endif // _UD_FREEWARE_

VolumeRequestDispatcher::PtrToSafeVolume VolumeRequestDispatcher::getSafeVolume ()
{
    return m_safeVolume;
} // getSafeVolume

VolumeRequestDispatcher::PtrToJournalVolume VolumeRequestDispatcher::getJournalVolume ()
{
    return m_journalVolume;
} // getJournalVolume
            
void VolumeRequestDispatcher::onInitializationTimeout ()
{
    if (1 != m_initDisable.Increment ())
        return;

    if (true == IsValidSPtr (m_logger))
        m_logger->log (Severe, "onInitializationTimeout (): initialization timeout");
        
    m_ctrlParams.m_mode = ControlParameters::Mode::Passive;
    m_journal           = PtrToIJournal (NULL);
    m_mode              = m_ctrlParams.m_mode;

    //m_dispatcher_ready_flag.Increment ();
    //m_dispatcher_ready_event.Set (0, false);
    resume_dispatch ();
    return;
} // onInitializationTimeout

void VolumeRequestDispatcher::onVolumeReady ()
{
    LONG value = m_volumeReady.Increment ();

    if (2 == value)
        onStart ();
} // onVolumeReady

NTSTATUS VolumeRequestDispatcher::onRead (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
//DbgPrintMain (("\nVolumeRequestDispatcher::onRead (%08x, %08x)\n", pDeviceObject, pIrp));
    if (true == IsValidSPtr (m_safeVolume))
    {
        if (0 == m_dispatcher_ready_flag)
        {
#ifndef _UD_FREEWARE_
            if (0 != m_online_commit_pending.Value ())
                return deferReadBeforeInit (pDeviceObject, pIrp); // defer read while on line commit worked
#endif //_UD_FREEWARE_

            return m_safeVolume->continueRead (pDeviceObject, pIrp);
        }
        else
        {
            if (ControlParameters::Mode::Passive == m_mode)
            {
                return m_safeVolume->continueRead (pDeviceObject, pIrp);
            }  
            else
            {
                if (true == IsValidSPtr (m_journalVolume))
                    return deferRead (pDeviceObject, pIrp);
            }
        } // else if (0 == m_dispatcher_ready_flag)
    }  

    return rejectRequest (pDeviceObject, pIrp, STATUS_INSUFFICIENT_RESOURCES, 0);
} // onRead

NTSTATUS VolumeRequestDispatcher::onWrite (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
//DbgPrintMain (("\nVolumeRequestDispatcher::onWrite (%08x, %08x)\n", pDeviceObject, pIrp));
    if (true == IsValidSPtr (m_safeVolume))
    {
        if (0 == m_dispatcher_ready_flag)
        {
            return deferWriteBeforeInit (pDeviceObject, pIrp);
        }
        else
        {
            if (ControlParameters::Mode::Passive == m_mode)
            {
                return m_safeVolume->continueWrite (pDeviceObject, pIrp);
            }
            else
            {
                if (true == IsValidSPtr (m_journalVolume))
                    return deferWrite (pDeviceObject, pIrp);
            }  
        }
    }  

    return rejectRequest (pDeviceObject, pIrp, STATUS_INSUFFICIENT_RESOURCES, 0);
} // onWrite

NTSTATUS VolumeRequestDispatcher::onFlush (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
    if (true == IsValidSPtr (m_safeVolume))
    {
        if (0 == m_dispatcher_ready_flag)
        {
            return m_safeVolume->continueFlush (pDeviceObject, pIrp);
        }
        else
        {
            if (ControlParameters::Mode::Passive == m_mode)
            {
                return m_safeVolume->continueFlush (pDeviceObject, pIrp);
            }
            else
            {
                if (true == IsValidSPtr (m_journalVolume))
                    return deferFlush (pDeviceObject, pIrp);

                return m_safeVolume->continueFlush (pDeviceObject, pIrp);
            }  
        }
    }  

    return rejectRequest (pDeviceObject, pIrp, STATUS_INSUFFICIENT_RESOURCES, 0);
} // onWrite

//
//
//
// inwork
// 0b = 00 (01 ???)
// 18 = 01
//
// shutdown
// 0b = 01
// 18 = 00
//
// clust_offset = 594100224, clust_size = 69632
//
NTSTATUS VolumeRequestDispatcher::onShutdown (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
    if (NULL != m_logger.get ())
        m_logger->log (
            Severe,
            0,
            L"VolumeRequestDispatcher::onShutdown (%08x, %08x):"
            L" safe volume = %08x"
            L", bootstat_file_clusters.size = %u", 
            pDeviceObject, pIrp, 
            m_safeVolume.get (),
            m_bootstat_file_clusters.size ()
        );
    
    if (ControlParameters::Mode::Active == m_mode && 0 < m_bootstat_file_clusters.size () && NULL != m_safeVolume.get ())
    {
        file_cluster_info_t& fci            = *(m_bootstat_file_clusters.begin ());
        ULONG                buffer_size    = m_safeVolume->getBytesPerSector ();
        ptr_to_byte_array    buffer (new byte [buffer_size]);
        
        if (NULL != buffer.get ())
        {
            NTSTATUS        status;
            ULONG           number_bytes_to_io = buffer_size;
            LARGE_INTEGER   offset;
            
            if (NULL != m_logger.get ())
                m_logger->log (Severe, 0, L"VolumeRequestDispatcher::onShutdown (): bootstat offset = %I64d, size = %I64d", fci.m_offset, fci.m_size);
            
            offset.QuadPart = fci.m_offset;
            
            if (STATUS_SUCCESS == (status = m_safeVolume->read (buffer.get (), number_bytes_to_io, offset, NULL)))
            {
                buffer.get () [0x0a] = 0x01;// 1;
                buffer.get () [0x0b] = 0x01;
                buffer.get () [0x18] = 0x00;// 0;
                
                number_bytes_to_io  = buffer_size;
                offset.QuadPart     = fci.m_offset;
                if (STATUS_SUCCESS == (status = m_safeVolume->write (buffer.get (), number_bytes_to_io, offset, NULL)))
                {
                    if (NULL != m_logger.get ())
                        m_logger->log (Severe, 0, L"VolumeRequestDispatcher::onShutdown (): write bootstat OK");
                }
                else
                {
                    if (NULL != m_logger.get ())
                        m_logger->log (Severe, 0, L"VolumeRequestDispatcher::onShutdown (): write bootstat error = %08x", status);
                }
            }
            else
            {
                if (NULL != m_logger.get ())
                    m_logger->log (Severe, 0, L"VolumeRequestDispatcher::onShutdown (): read bootstat error = %08x", status);
            }
        }
        else
        {
            if (NULL != m_logger.get ())
                m_logger->log (Severe, 0, L"VolumeRequestDispatcher::onShutdown (): no memory");
        }
    }
    
    return STATUS_SUCCESS;
} // onShutdown

ControlParameters::Mode::mode_t VolumeRequestDispatcher::getCurrentMode () const
{
  return m_mode;
} // getCurrentMode

ControlParameters::Mode::mode_t VolumeRequestDispatcher::getMode () const
{
    return m_ctrlParams.m_mode;
} // getMode

ControlParameters::Action::action_t VolumeRequestDispatcher::getStartAction () const
{
    return m_ctrlParams.m_startAction;
} // getStartAction

unsigned long VolumeRequestDispatcher::getPassiveCounter () const
{
    return m_ctrlParams.m_passiveCounter;
} // getPassiveCounter

size_t VolumeRequestDispatcher::getSizeAdminArea () const
{
    return m_ctrlParams.m_sizeofAdminArea;
} // getSizeAdminArea

void VolumeRequestDispatcher::getVolumeInfo (VolumePair& volumeInfo) const
{
    kassert (true == IsValidSPtr (m_safeVolume));
    if (true == IsValidSPtr (m_safeVolume))
    {
        LARGE_INTEGER size = m_safeVolume->getVolumeSize ();
        volumeInfo.m_safeVolume.m_size = size.QuadPart;

        wstring name_w;
        m_safeVolume->getTargetDeviceName (name_w);

        for (int i=0; i<name_w.size (); ++i)
            volumeInfo.m_safeVolume.m_name += (static_cast <char> (name_w [i]));
    }
  
    kassert (true == IsValidSPtr (m_journalVolume));
    if (true == IsValidSPtr (m_journalVolume))
    {
        LARGE_INTEGER size = m_journalVolume->getVolumeSize ();
        volumeInfo.m_journalVolume.m_size = size.QuadPart;

        const wstring& name_w = m_journalVolume->getName ();

        for (int i=0; i<name_w.size (); ++i)
            volumeInfo.m_journalVolume.m_name += (static_cast <char> (name_w [i]));
    }
} // getVolumeInfo

void VolumeRequestDispatcher::getGuardInfo (GuardPair& guardInfo) const
{
    kassert (true == IsValidSPtr (m_safeVolume));
    if (true == IsValidSPtr (m_safeVolume))
    {
        ptr_to_disk_guard disk_guard = m_disk_guard_manager.get_disk_guard (m_safeVolume->getName ());
        
        if (NULL != disk_guard.get ())
        {
            wstring name_w;
            disk_guard->getTargetDeviceName (name_w);
            
            for (int i=0; i<name_w.size (); ++i)
                guardInfo.m_safeDiskGuard.m_name += (static_cast <char> (name_w [i]));
        }
    }

    kassert (true == IsValidSPtr (m_journalVolume));
    if (true == IsValidSPtr (m_journalVolume))
    {
        ptr_to_disk_guard disk_guard = m_disk_guard_manager.get_disk_guard (m_journalVolume->getName ());
        
        if (NULL != disk_guard.get ())
        {
            wstring name_w;
            disk_guard->getTargetDeviceName (name_w);
            
            for (int i=0; i<name_w.size (); ++i)
                guardInfo.m_journalDiskGuard.m_name += (static_cast <char> (name_w [i]));
        }
    }
} // getGuardInfo


void VolumeRequestDispatcher::getJournalInfo (JournalInfo& journalInfo) const
{
    kassert (true == IsValidSPtr (m_journal));
    if (true == IsValidSPtr (m_journal))
    {
        LARGE_INTEGER size;

        size = m_journal->systemSize ();
        journalInfo.m_systemSize = size.QuadPart;

        size = m_journal->size ();
        journalInfo.m_size = size.QuadPart;

        size = m_journal->freeSize ();
        journalInfo.m_freeSize = size.QuadPart;

        journalInfo.m_type = m_journal_factory.getJournalType ();
    }
} // getJournalInfo

#ifndef _UD_FREEWARE_
size_t VolumeRequestDispatcher::getTrialCounter () const
{
    return m_trial_counter;
} // getTrialCounter

bool VolumeRequestDispatcher::isLicenseValid () const
{
    return m_is_license_valid;
} // isLicenseValid
#endif // _UD_FREEWARE_

void VolumeRequestDispatcher::getCtrlParams (ControlParameters& params) const
{
DbgPrintMain (("\nVolumeRequestDispatcher::getCtrlParams (): m_state = %d, m_state_err = %d\n", m_ctrlParams.m_state, m_ctrlParams.m_state_error));
    params = m_ctrlParams;
    
    memset (params.m_passwordHash, 0, sizeof (PASSWORD_HASH_LENGTH));
    
DbgPrintMain (("\nVolumeRequestDispatcher::getCtrlParams (): state = %d, state_err = %d\n", params.m_state, params.m_state_error));    
} // getCtrlParams
            
bool VolumeRequestDispatcher::setMode (ControlParameters::Mode::mode_t mode, const AuthenticationInfo& authInfo)
{
    KLocker locker (&m_sync);
  
    ULONG j_bytesPerSector = 0;

    kassert (true == IsValidSPtr (m_journalVolume));
    kassert (0 != m_offsetToControlArea.QuadPart);
    kassert (0 != m_journalVolume->getBytesPerSector ());
  
    if (
           true == isAuthorizationPassed (m_ctrlParams, authInfo)
        && true == IsValidSPtr (m_journalVolume) 
        && 0 != m_offsetToControlArea.QuadPart 
        && 0 != (j_bytesPerSector = m_journalVolume->getBytesPerSector ())
        && (ControlParameters::Mode::ModeMin < mode && ControlParameters::Mode::ModeMax > mode)
       )
    {
        ControlParameters paramsSave (m_ctrlParams);

        m_ctrlParams.m_mode = mode;

        if (ControlParameters::Mode::Passive == m_mode)
            m_ctrlParams.m_startAction = ControlParameters::Action::Rollback;

        if (true == save_and_check_control_params (j_bytesPerSector))
            return true;

        m_ctrlParams = paramsSave;
    }
  
    return false;
} // setMode

bool VolumeRequestDispatcher::setStartAction (ControlParameters::Action::action_t action, const AuthenticationInfo& authInfo)
{
    KLocker locker (&m_sync);

    ULONG                               j_bytesPerSector = 0;
    ControlParameters::Action::action_t actionMin        = ControlParameters::Action::ActionMin;
    ControlParameters::Action::action_t actionMax        = ControlParameters::Action::ActionMax;

#ifndef _UD_FREEWARE_
    if (ControlParameters::Mode::Passive == m_mode)
    {
        actionMin = ControlParameters::Action::Continue;
        actionMax = ControlParameters::Action::Commit;
    }  
#else // freeware version support rallback action only
    actionMin = ControlParameters::Action::Continue;
    actionMax = ControlParameters::Action::Commit;
#endif // _UD_FREEWARE_
  
    if (
           true == isAuthorizationPassed (m_ctrlParams, authInfo)
        && true == IsValidSPtr (m_journalVolume) 
        && 0 != m_offsetToControlArea.QuadPart 
        && 0 != (j_bytesPerSector = m_journalVolume->getBytesPerSector ())
        && (actionMin < action && actionMax > action)
       )
    {
        ControlParameters::Action::action_t actionSave = m_ctrlParams.m_startAction;

        m_ctrlParams.m_startAction = action;

        if (true == save_and_check_control_params (j_bytesPerSector))
            return true;

        m_ctrlParams.m_startAction = actionSave;  
    }

    return false;
} // setStartAction

bool VolumeRequestDispatcher::setPassiveCounter (unsigned long counter, const AuthenticationInfo& authInfo)
{
    KLocker locker (&m_sync);

    ULONG j_bytesPerSector = 0;
  
    if (
           true == isAuthorizationPassed (m_ctrlParams, authInfo)
        && true == IsValidSPtr (m_journalVolume) 
        && 0 != m_offsetToControlArea.QuadPart 
        && 0 != (j_bytesPerSector = m_journalVolume->getBytesPerSector ())
       )
    {
        unsigned long counterSave = m_ctrlParams.m_passiveCounter;

        m_ctrlParams.m_passiveCounter = counter;

        if (true == save_and_check_control_params (j_bytesPerSector))
            return true;

        m_ctrlParams.m_passiveCounter = counterSave;  
    }

    return false;
} // setPassiveCounter

bool VolumeRequestDispatcher::setSizeAdminArea (size_t sizeofAdminArea, const AuthenticationInfo& authInfo)
{
    KLocker locker (&m_sync);

    size_t        j_bytesPerSector = 0;
    LARGE_INTEGER j_volumeSize;
  
    if (
           true == isAuthorizationPassed (m_ctrlParams, authInfo)
        && true == IsValidSPtr (m_journalVolume) 
        && 0 != m_offsetToAdminArea.QuadPart 
        && 0 != (j_bytesPerSector = m_journalVolume->getBytesPerSector ())
       )
    {
        sizeofAdminArea = VRD_ROUND_TO_ALIGN (sizeofAdminArea, j_bytesPerSector);
        j_volumeSize = m_journalVolume->getVolumeSize ();
        if ((m_offsetToAdminArea.QuadPart + sizeofAdminArea) <= j_volumeSize.QuadPart)
        {
            size_t sizeSave = m_ctrlParams.m_sizeofAdminArea;

            m_ctrlParams.m_sizeofAdminArea = sizeofAdminArea;

            if (true == save_and_check_control_params (j_bytesPerSector))
                return true;

            m_ctrlParams.m_sizeofAdminArea = sizeSave;
        }
    }

    return false;
} // setSizeAdminArea

size_t VolumeRequestDispatcher::readAdminArea (void* data, size_t size, const AuthenticationInfo& authInfo)
{
  KLocker locker (&m_sync);
  
  size_t        j_bytesPerSector = 0;
  ULONG         readBytes        = 0;
  
  if (
/*         true == isAuthorizationPassed (m_ctrlParams, authInfo)
      &&*/ NULL != data
      && 0 != size
      && true == IsValidSPtr (m_journalVolume) 
      && 0 != m_offsetToAdminArea.QuadPart 
      && 0 != (j_bytesPerSector = m_journalVolume->getBytesPerSector ())
     )
  {
    size_t sizeAlloc = VRD_ROUND_TO_ALIGN (size, j_bytesPerSector);
    if (sizeAlloc > m_ctrlParams.m_sizeofAdminArea)
      sizeAlloc = m_ctrlParams.m_sizeofAdminArea;
      
    void* buffer = new char [sizeAlloc];
    kassert (NULL != buffer);
    if (NULL != buffer)
    {
      readBytes = static_cast <ULONG> (sizeAlloc);
      if (STATUS_SUCCESS != m_journalVolume->read (buffer, readBytes, m_offsetToAdminArea, NULL))
      {
        readBytes = 0;
      }  
      else
      {  
        readBytes = ((size < readBytes) ? size : readBytes);
        memcpy (data, buffer, readBytes);  
      }  
      
      delete[] reinterpret_cast <char*> (buffer);
    }
  }
  
  return readBytes;
} // readAdminArea

size_t VolumeRequestDispatcher::writeAdminArea (void* data, size_t size, const AuthenticationInfo& authInfo)
{
  KLocker locker (&m_sync);
  
  size_t        j_bytesPerSector = 0;
  ULONG         writeBytes       = 0;
  
  if (
         true == isAuthorizationPassed (m_ctrlParams, authInfo)
      && NULL != data
      && 0 != size
      && true == IsValidSPtr (m_journalVolume) 
      && 0 != m_offsetToAdminArea.QuadPart 
      && 0 != (j_bytesPerSector = m_journalVolume->getBytesPerSector ())
     )
  {
    size_t sizeAlloc = VRD_ROUND_TO_ALIGN (size, j_bytesPerSector);
    if (sizeAlloc > m_ctrlParams.m_sizeofAdminArea)
      sizeAlloc = m_ctrlParams.m_sizeofAdminArea;
      
    void* buffer = new char [sizeAlloc];
    kassert (NULL != buffer);
    if (NULL != buffer)
    {
      memcpy (buffer, data, (size < sizeAlloc) ? size : sizeAlloc);
      
      writeBytes = static_cast <ULONG> (sizeAlloc);
      if (STATUS_SUCCESS != m_journalVolume->write (buffer, writeBytes, m_offsetToAdminArea, NULL))
        writeBytes = 0;
        
      if (writeBytes > size)
        writeBytes = static_cast <ULONG> (size);
      
      delete[] reinterpret_cast <char*> (buffer);
    }
  }
  
  return writeBytes;
} // writeAdminArea

#ifndef _UD_FREEWARE_
bool VolumeRequestDispatcher::changePassword (const string& password, const AuthenticationInfo& authInfo)
{
//m_logger->log (Severe, "changePassword (): [0]");

  KLocker locker (&m_sync);
  
  ULONG         j_bytesPerSector = 0;
  
  if (
         true == isAuthorizationPassed (m_ctrlParams, authInfo)
      && true == IsValidSPtr (m_journalVolume) 
      && 0 != m_offsetToControlArea.QuadPart 
      && 0 != (j_bytesPerSector = m_journalVolume->getBytesPerSector ())  
     )
  {
    unsigned char passwordHash [PASSWORD_HASH_LENGTH];
  
    memcpy (passwordHash, m_ctrlParams.m_passwordHash, PASSWORD_HASH_LENGTH);
    int size = password.size ();
    if (0 < size)
    {
      memset (m_ctrlParams.m_passwordHash, 0, PASSWORD_HASH_LENGTH);
      memcpy (m_ctrlParams.m_passwordHash, password.c_str (), (PASSWORD_HASH_LENGTH > size) ? size : PASSWORD_HASH_LENGTH);
      calculatePasswordHash (m_ctrlParams.m_passwordHash);
    }
    else
    {
      memset (m_ctrlParams.m_passwordHash, 0, PASSWORD_HASH_LENGTH);
    }
    
    if (true == save_and_check_control_params (j_bytesPerSector))
        return true;
    
    memcpy (m_ctrlParams.m_passwordHash, passwordHash, PASSWORD_HASH_LENGTH);
  }

  return false;
} // changePassword


bool VolumeRequestDispatcher::online_commit (const AuthenticationInfo& authInfo, kclass::callback::callback<void> const& cb) // commit_changes_and_disable_protection
{
DbgPrintMain (("\nVolumeRequestDispatcher::online_commit (): start\n"));    

    if (0 == m_dispatcher_ready_flag)
    {
DbgPrintMain (("\nVolumeRequestDispatcher::online_commit (): error - dispatcher is not ready\n"));        
        return false;  
    }    
    
    if (false == m_online_commit_pending.CompareExchange (0, 1))
    {
DbgPrintMain (("\nVolumeRequestDispatcher::online_commit (): commit already started\n"));
        return true; // ??? commit already started
    }    
    
    scope_guard commit_pending_guard = make_guard (&m_online_commit_pending, std::mem_fun (&KInterlockedCounter::Decrement));

    KLocker locker (&m_sync);
    
    if (
            ControlParameters::Mode::Active != m_mode
         || false == isAuthorizationPassed (m_ctrlParams, authInfo) 
         || false == IsValidSPtr (m_journal)
       )
    {
DbgPrintMain (("\nVolumeRequestDispatcher::online_commit (): check params error - m_mode = %u, m_jounal = %08x\n", m_mode, m_journal.get ()));
        return false;
    }
    
    m_online_commit_callback = cb;
    m_online_commit_thread   = ptr_to_online_commit_thread_t(new online_commit_thread_t (make_thread_stub (this, &VolumeRequestDispatcher::online_commit_thread)));
    if (NULL == m_online_commit_thread.get () || false == m_online_commit_thread->is_created ())
    {
DbgPrintMain (("\nVolumeRequestDispatcher::online_commit (): error creation thread\n"));    
        return false;
    }

DbgPrintMain (("\nVolumeRequestDispatcher::online_commit (): start thread success\n"));        
    commit_pending_guard.release ();
    
    return true;
} // online_commit

online_commit::state_t VolumeRequestDispatcher::get_online_commit_state () const
{
    return m_online_commit_state;
} // get_online_commit_state 
            
void VolumeRequestDispatcher::online_commit_thread ()
{
DbgPrintMain (("\nVolumeRequestDispatcher::online_commit_thread (): start\n"));

    m_online_commit_state = online_commit::state::started;
    
    scope_guard commit_pending_guard = make_guard (&m_online_commit_pending, std::mem_fun (&KInterlockedCounter::Decrement));
    
    if (false == pause_dispatch ())
    {
DbgPrintMain (("\nVolumeRequestDispatcher::online_commit (): pause_dispatch error\n"));
        m_online_commit_state = online_commit::state::finished_error;
        return;
    }
    
    LARGE_INTEGER timeout;
    
DbgPrintMain (("\nVolumeRequestDispatcher::online_commit (): start wait of finish requests dispatching - read_pending = %u, write_pending = %u\n", m_read_busy_counter.Value (), m_write_busy_counter.Value ()));

    int i = 0;
    while (0 != m_read_busy_counter.Value () || 0 != m_write_busy_counter.Value ())    
    {
        ++i;
        
        timeout.QuadPart = 1I64 * ((10I64*1000I64)*1000I64); // (1 * 1) second
        timeout.QuadPart = -timeout.QuadPart;
        
        //if (STATUS_SUCCESS != m_dispatcher_ready_event.Wait (&timeout))
        //    break;
        m_dispatcher_ready_event.Wait (&timeout);
            
        if (0 == (i % 10))
            DbgPrintMain (("\nVolumeRequestDispatcher::online_commit (): waiting read_pending = %u, write_pending = %u\n", m_read_busy_counter.Value (), m_write_busy_counter.Value ()));
    }

DbgPrintMain (("\nVolumeRequestDispatcher::online_commit (): end wait of finish requests dispatching - read_pending = %u, write_pending = %u\n", m_read_busy_counter.Value (), m_write_busy_counter.Value ()));    
    
    if (true == m_journal->commit ())
    { // commented. restore this block after successful call m_journal->commit () 
DbgPrintMain (("\nVolumeRequestDispatcher::online_commit (): journal commit success\n"));
        
        m_online_commit_state = online_commit::state::finished_success;
        
        KLocker locker (&m_sync);
        m_mode = ControlParameters::Mode::Passive;
    }
    else
    {
DbgPrintMain (("\nVolumeRequestDispatcher::online_commit (): journal commit error\n"));
        m_online_commit_state = online_commit::state::finished_error;
    }
    
    resume_dispatch ();
    
    kclass::callback::invoke (m_online_commit_callback, this);
} // online_commit_thread
#endif // _UD_FREEWARE_

//
// protected methods
//            

bool VolumeRequestDispatcher::pause_dispatch ()
{
    if (0 == m_initDisable)
        return false;
    
    if (true == m_dispatcher_ready_flag.CompareExchange (1, 2))
    {
        if (true == m_dispatcher_ready_event.Clear ())
        {
            m_dispatcher_ready_flag = 0;
            return true;
        }
        else
        {
            m_dispatcher_ready_flag = 1;
        }
    }
    
    return false;
} // pause_dispatch

bool VolumeRequestDispatcher::resume_dispatch ()
{
    if (0 == m_initDisable)
        return false;
    
    m_dispatcher_ready_flag.Exchange (1);
    return m_dispatcher_ready_event.Set (0, false);
} // resume_dispatch

void VolumeRequestDispatcher::onStart ()
{
    if (1 != m_initDisable.Increment ())
    {
        set_state (ControlParameters::State::error, ControlParameters::State::err_init_timeout);
        return;
    } 
		
	//unsigned long long old_system_size_from_factory = 0;
	bool shrink_enabled = false;
	unsigned long long shrink_size = 0;

#ifdef __SHRINK_LIMITED__

	UNICODE_STRING     uniName;
    OBJECT_ATTRIBUTES  objAttr;

    RtlInitUnicodeString(&uniName, L"\\DosDevices\\C:\\example.txt");  // or L"\\SystemRoot\\example.txt"
    InitializeObjectAttributes(&objAttr, &uniName,
                               OBJ_CASE_INSENSITIVE | OBJ_KERNEL_HANDLE,
                               NULL, NULL);

	HANDLE   handle;
    NTSTATUS ntstatus;
    IO_STATUS_BLOCK    ioStatusBlock;

    // Do not try to perform any file operations at higher IRQL levels.
    // Instead, you may use a work item or a system worker thread to perform file operations.

    //if(KeGetCurrentIrql() != PASSIVE_LEVEL)
	//	return;// STATUS_INVALID_DEVICE_STATE; 

    ntstatus = ZwCreateFile(&handle,
                            GENERIC_WRITE,
                            &objAttr, &ioStatusBlock, NULL,
                            FILE_ATTRIBUTE_NORMAL,
                            0,
                            FILE_OVERWRITE_IF, 
                            FILE_SYNCHRONOUS_IO_NONALERT,
                            NULL, 0);

	#define  BUFFER_SIZE 30
    CHAR     buffer[BUFFER_SIZE];
    size_t  cb;

    if(NT_SUCCESS(ntstatus)) {
        ntstatus = RtlStringCbPrintfA(buffer, sizeof(buffer), "This is %d test\r\n", 0x0);
    	if(NT_SUCCESS(ntstatus)) {
      	    ntstatus = RtlStringCbLengthA(buffer, sizeof(buffer), &cb);
       	    if(NT_SUCCESS(ntstatus)) {
                ntstatus = ZwWriteFile(handle, NULL, NULL, NULL, &ioStatusBlock,
	          		       buffer, cb, NULL, NULL);
       	    }
    	}
        ZwClose(handle);
    }


	KFile file; 
	wstring dev_name(L"\\DosDevices\\C:\\WINDOWS\\kfile.log");
	NTSTATUS status = file.create(dev_name.c_str(), NULL,  
		FILE_ALL_ACCESS, OBJ_CASE_INSENSITIVE | OBJ_KERNEL_HANDLE, 0, 0, 
		FILE_OPEN_IF, FILE_SYNCHRONOUS_IO_NONALERT, NULL);
	ULONG written = 0;
DbgPrintMain(("VRD::onStart(): file.create() status  = %08x", status));
	status = file.write(L"Data", 4, &written, 0);
DbgPrintMain(("VRD::onStart(): file.write() status = %08x", status));
	file.close();

	KFile file2; 
	wstring dev_name2(L"\\DosDevices\\C:\\WINDOWS\\kfile2.log");
	status = file2.create(dev_name2.c_str(), NULL,  
		FILE_ALL_ACCESS, OBJ_CASE_INSENSITIVE, 0, 0, 
		FILE_CREATE, FILE_SYNCHRONOUS_IO_NONALERT, NULL);
	written = 0;
DbgPrintMain(("VRD::onStart(): file2.create() status  = %08x", status));
	status = file2.write(L"Data", 4, &written, 0);
DbgPrintMain(("VRD::onStart(): file2.write() status = %08x", status));
	file2.close();

	char message[1024] = {0};
	//Get journal type.
	JournalInfo journalInfo;
	journalInfo.m_type = m_journal_factory.getJournalType ();
	
DbgPrintMain(("VolumeRequestDispatcher::onStart(): Shrink: JournalInfo::JournalType is %s\n"
				, JournalInfo::decodeType(journalInfo.m_type)));
/*KFile file; SECURITY_DESCRIPTOR Sec = {0};
file.create(L"c:\\log_boot.txt", NULL, STANDARD_RIGHTS_ALL);

sprintf(message, "VolumeRequestDispatcher::onStart(): Shrink: JournalInfo::JournalType is %s"
				, JournalInfo::decodeType(journalInfo.m_type));
ULONG count = 1;
file.write(message, strlen(message), &count);
file.close();*/
	
	// journal shrinking does apply to Limited Journal only. File journal is out of this feature.
	if (JournalInfo::JournalType::Limited_v1  == journalInfo.m_type)
	{
		//Creating "fake" journal
		PtrToIJournal old_journal = PtrToIJournal(m_journal_factory.createJournal (m_journalVolume, m_safeVolume));
		
		//... to get free size (from data area)
		LARGE_INTEGER size = old_journal->freeSize();
DbgPrintMain(("VRD::onStart(): old_journal->size() = %I64d\n", old_journal->size().QuadPart));
DbgPrintMain(("VRD::onStrat(): old_journal->systemSize() = %I64d\n", old_journal->systemSize().QuadPart));
DbgPrintMain(("VRD::onStart(): old_journal->freeSize() = %I64d\n", size.QuadPart));

		shrink_size = 3000000000LL; //Shrink by ~3GB
		shrink_size = VRD_ROUND_TO_ALIGN_BELOW(shrink_size, m_journalVolume->getBytesPerSector ());
		
		status = STATUS_INSUFFICIENT_RESOURCES;
		if (size.QuadPart > shrink_size) //check we have enough space for shrinking
		{
			unsigned long long system_size = m_journal_factory.getJournalSize();
DbgPrintMain(("VRD::onStart(): m_journal_factory.getJOurnalSize() = %I64d\n", system_size));
			//old_system_size_from_factory = system_size;
			//copying...

			//This only should apply to limited journal
			status = old_journal->shrink(shrink_size);
			kassert (status == STATUS_SUCCESS);
			if (STATUS_SUCCESS == status)
			{
				system_size -= shrink_size; //current system_size
				m_journal_factory.setJournalSize(system_size);
				shrink_enabled = true;
			}
		}
DbgPrintMain(("VolumeRequestDispatcher::onStart(): Shrink 3-rd and 4-th area status = %08x\n", status));
sprintf(message, "VolumeRequestDispatcher::onStart(): Shrink 3-rd and 4-th area status = %08x\n", status);
	}

#endif

#if __JOURNAL_HISTORY__

	if (m_ctrlParams.m_historySystemSize == 1) // simple case: single history;
	{
		m_ctrlParams.m_historyCounter = 1;
	}
	else if (m_ctrlParams.m_historySystemSize > 1) // when we have some histories
	{
		if (m_ctrlParams.m_historyCounter >= m_ctrlParams.m_historySystemSize)
		{
			// _TODO_ : ShowMessage("History limit exceeded. The last history was rewritten.");
			m_ctrlParams.m_historyCounter = m_ctrlParams.m_historySystemSize - 1;	
			// _TODO_ : actually we should do here rollback ();
		}
	}

	m_history = reinterpret_cast<PtrToIHistory&>(m_journal_factory.createJournal (
			m_journalVolume,
			m_safeVolume,
			m_ctrlParams.m_historyCounter,
			m_ctrlParams.m_historySystemSize
			));
		
	//_TODO_ proper packing and unpacking (serializing) 
	// m_ctrlParams.m_historyCounter and m_ctrlParams.m_historySystemSize
	//++(m_ctrlParams.m_historyCounter); //FirstJournal History have initialized
	//_TODO_ trait m_history like m_journal.
	m_journal = reinterpret_cast<PtrToIJournal&>(m_history);
#else
	m_journal = PtrToIJournal (m_journal_factory.createJournal (m_journalVolume, m_safeVolume));
	unsigned long long bits_offset = 0;
	unsigned long long addr_offset = 0;
	m_journal->debug(bits_offset, addr_offset);
DbgPrintMain (("vrd::onStart(): m_journal->debug(): bits_offset = %I64d; addr_offset = %I64d; \n", bits_offset, addr_offset));
#endif

    kassert (true == IsValidSPtr (m_journal) && true == m_journal->isReady ());
    if (false == IsValidSPtr (m_journal) || false == m_journal->isReady ())
    {
        if (true == IsValidSPtr (m_logger))
            m_logger->log (Severe, "onStart (): open m_journal invalid");

        m_ctrlParams.m_mode = ControlParameters::Mode::Passive;
        m_journal           = PtrToIJournal (NULL);
        m_mode              = m_ctrlParams.m_mode;

        set_state (ControlParameters::State::error, ControlParameters::State::err_journal_not_ready);

        //m_dispatcher_ready_flag.Increment ();
        //m_dispatcher_ready_event.Set (0, false);
        resume_dispatch ();
        return;
    }  
  
    LARGE_INTEGER journalSize      = m_journal->systemSize ();

    LARGE_INTEGER j_volumeSizeRequired; 
    LARGE_INTEGER j_volumeSize     = m_journalVolume->getVolumeSize ();
    LARGE_INTEGER s_volumeSize     = m_safeVolume->getVolumeSize ();
    size_t        j_bytesPerSector = m_journalVolume->getBytesPerSector ();
    size_t        s_bytesPerSector = m_safeVolume->getBytesPerSector ();
    char          buf [212];
  
    kassert (j_bytesPerSector == s_bytesPerSector);

#ifdef __SHRINK_LIMITED__
	status = STATUS_INSUFFICIENT_RESOURCES;
	
	if (shrink_enabled)
	{
		ULONG control_area_size = sizeOfSerializedCtrlParams ();
		control_area_size = VRD_ROUND_TO_ALIGN (control_area_size, j_bytesPerSector);

	DbgPrintMain (("VolumeRequestDispatcher::onStart (): Shrink: non-aligned control_area_size = %I64d; aligned = %I64d\n",
			sizeOfSerializedCtrlParams(), control_area_size));

	sprintf(message, "VolumeRequestDispatcher::onStart (): Shrink: non-aligned control_area_size = %I64d; aligned = %I64d\n",
			sizeOfSerializedCtrlParams(), control_area_size);
	/*file = fopen("c:\\log_boot.txt", "a");
	fwrite(message, strlen(message), 1, file);
	fclose(file);*/

		byte *control_area = new byte[control_area_size];
		LARGE_INTEGER new_offset;
		new_offset.QuadPart = journalSize.QuadPart + shrink_size; // the place where Control Area was in past...

		status = m_journalVolume->read((void*)control_area, control_area_size,
			new_offset, NULL);

		if (STATUS_SUCCESS == status)
		{
			new_offset = journalSize;
			status = m_journalVolume->write ((void*)control_area, control_area_size, new_offset, NULL);
		}

		delete control_area;	
	}	
DbgPrintMain(("VolumeRequestDispatcher::onStart (): Shrink 5-th area status = %08x\n", status));
	sprintf(message, "VolumeRequestDispatcher::onStart (): Shrink 5-th area status = %08x\n", status);
	/*file = fopen("c:\\log_boot.txt", "a");
	fwrite(message, strlen(message), 1, file);
	fclose(file);*/
#endif

    m_offsetToControlArea.QuadPart = journalSize.QuadPart;
	
    m_ctrlParams.m_installTime  = m_installTime;

    ULONG sizeofControlParams   = sizeOfSerializedCtrlParams ();
    bool  queryCtrlParamsResult = queryControlParameters (m_ctrlParams, m_offsetToControlArea, j_bytesPerSector);
    
    kassert (true == queryCtrlParamsResult);
  
    j_volumeSizeRequired.QuadPart =   
        journalSize.QuadPart 
        + VRD_ROUND_TO_ALIGN (sizeofControlParams, j_bytesPerSector)
        + VRD_ROUND_TO_ALIGN (m_ctrlParams.m_sizeofAdminArea, j_bytesPerSector);

    kassert (j_volumeSize.QuadPart >= j_volumeSizeRequired.QuadPart);    

    bool sizeOK = (
        0 != sizeofControlParams 
        && j_volumeSize.QuadPart >= j_volumeSizeRequired.QuadPart 
        && j_bytesPerSector == s_bytesPerSector
    );
  
    kassert (true == sizeOK);
    if (true == sizeOK)
        m_offsetToAdminArea.QuadPart = journalSize.QuadPart + VRD_ROUND_TO_ALIGN (sizeofControlParams, j_bytesPerSector);

#ifdef __SHRINK_LIMITED__
	
	status = STATUS_INSUFFICIENT_RESOURCES;
	if (shrink_enabled)
	{
		LARGE_INTEGER new_offset;
		new_offset.QuadPart = m_offsetToAdminArea.QuadPart + shrink_size; // the place where admin area was in past
		
		ULONG admin_area_size = m_ctrlParams.m_sizeofAdminArea;
DbgPrintMain(("VRD::onStart() : Shrink sizeOfAdminArea = %I64d\n", m_ctrlParams.m_sizeofAdminArea));
	
	sprintf(message,"VRD::onStart() : Shrink sizeOfAdminArea = %I64d\n", m_ctrlParams.m_sizeofAdminArea);
	/*file = fopen("c:\\log_boot.txt", "a");
	fwrite(message, strlen(message), 1, file);
	fclose(file);*/


		byte *admin_area = new byte [admin_area_size];
				
		status = m_journalVolume->read ((void*)admin_area, admin_area_size, new_offset, NULL);

		if (STATUS_SUCCESS == status)
		{
			new_offset.QuadPart -= shrink_size;
			status = m_journalVolume->write ((void*)admin_area, admin_area_size, new_offset, NULL);
		}
		delete admin_area;
	}
DbgPrintMain(("VolumeRequestDispatcher::onStart() : Shrink 6-th area status = %08x\n", status ));
	
	sprintf(message,"VolumeRequestDispatcher::onStart() : Shrink 6-th area status = %08x\n", status );
	/*file = fopen("c:\\log_boot.txt", "a");
	fwrite(message, strlen(message), 1, file);
	fclose(file);*/
#endif


#ifdef __JOURNAL_HISTORY__
	if (sizeofControlParams > j_bytesPerSector || m_ctrlParams.m_sizeofAdminArea > j_bytesPerSector)
		DbgPrintMain (("onStart (): control params size is > one sector size. \
j_bytesPerSector = %08x; sizeofControlParams = %u\n\t or sizeofAdminArea > one sector size. \
sizeofAdminArea = %08x;", j_bytesPerSector, sizeofControlParams, m_ctrlParams.m_sizeofAdminArea));
#endif

    if (true == m_journal_factory.isActiveFirstStart () && false == queryCtrlParamsResult)
    {
        m_ctrlParams.m_mode        = ControlParameters::Mode::Active;
        m_ctrlParams.m_startAction = ControlParameters::Action::Rollback;
    }
    
    if (true == IsValidSPtr (m_logger))
    {
        sprintf (buf, "onStart (): control params read - %s", (true == queryCtrlParamsResult) ? "SUCCESS" : "ERROR");
        m_logger->log (Severe, buf);

        sprintf (buf, "onStart (): requested mode - %s", CtrlParamSupport::decodeMode (m_ctrlParams.m_mode));
        m_logger->log (Severe, buf);

        sprintf (buf, "onStart (): safe volume size = %08x%08x", s_volumeSize.HighPart, s_volumeSize.LowPart);
        m_logger->log (Severe, buf);

        sprintf (buf, "onStart (): journal volume size = %08x%08x", j_volumeSize.HighPart, j_volumeSize.LowPart);
        m_logger->log (Severe, buf);

        sprintf (buf, "onStart (): journal size = %08x%08x", journalSize.HighPart, journalSize.LowPart);
        m_logger->log (Severe, buf);

        sprintf (buf, "onStart (): journal volume size required = %08x%08x", j_volumeSizeRequired.HighPart, j_volumeSizeRequired.LowPart);
        m_logger->log (Severe, buf);

        sprintf (buf, "onStart (): offset to control area = %08x%08x", m_offsetToControlArea.HighPart, m_offsetToControlArea.LowPart);
        m_logger->log (Severe, buf);

        sprintf (buf, "onStart (): offset to admin area = %08x%08x", m_offsetToAdminArea.HighPart, m_offsetToAdminArea.LowPart);
        m_logger->log (Severe, buf);
    }
  
DbgPrintMain (("\nVolumeRequestDispatcher::onStart (j_bytesPerSector = %08x, s_bytesPerSector = %08x)\n", j_bytesPerSector, s_bytesPerSector));

    kassert (true == queryCtrlParamsResult && true == sizeOK);
    if (
           (true == sizeOK)
        && (true == m_journal_factory.isActiveFirstStart () || true == queryCtrlParamsResult)
       )
    {
        switch (m_ctrlParams.m_startAction)
        { 
#ifdef __JOURNAL_HISTORY__
		  case ControlParameters::Action::ContinueHistory:
			  if (true == IsValidSPtr (m_logger))
				  m_logger->log (Severe, "onStart (): action = ContinueHistory");

			  if (ControlParameters::Mode::Passive == m_ctrlParams.m_mode)
			  {
				  unsigned long toHistory = 0;
				  m_history->rollbackToHistory(toHistory);
			  }
			  else if (ControlParameters::Mode::Active == m_ctrlParams.m_mode)
			  {
					LARGE_INTEGER sizeofSecondJournalGap; //Control params size + Admin Area size;
					sizeofSecondJournalGap.QuadPart = j_volumeSizeRequired.QuadPart - j_volumeSize.QuadPart;

					if (m_ctrlParams.m_historySystemSize > 1) // additional initalization
					{
						m_history->initHistories(m_journalVolume, m_safeVolume, sizeofSecondJournalGap);
						++(m_ctrlParams.m_historyCounter);
					}
			  }
			  break;
		  case ControlParameters::Action::RollbackToHistory:
			  {
				  if (true == IsValidSPtr (m_logger))
					  m_logger->log (Severe, "onStart (): action = RollbackToHistory");

				  unsigned long toHistory = 1; //Need to pass RollBackIndex through the VRD

				  if (false == m_history->rollbackToHistory(toHistory));
				  {
					  m_ctrlParams.m_mode = ControlParameters::Mode::Passive;
				  }
			  }
			  break;
		  case ControlParameters::Action::CommitAllHistory:
			  if (true == IsValidSPtr (m_logger))
				  m_logger->log (Severe, "onStart (): action = CommitAllHistory");
			  
			  if (false == m_history->rollbackToHistory(m_history->getHistoryCounter()));
			  {
				  m_ctrlParams.m_mode = ControlParameters::Mode::Passive;
				  m_history->rollbackToHistory(0);
			  }

			  break;
#endif
          case ControlParameters::Action::Continue:
               if (true == IsValidSPtr (m_logger))
                 m_logger->log (Severe, "onStart (): action = Continue");

               if (ControlParameters::Mode::Passive == m_ctrlParams.m_mode)  
                 m_journal->rollback ();
                 
               if (false == m_journal->continueJournal ())
                 m_ctrlParams.m_mode = ControlParameters::Mode::Passive;
               break;
          case ControlParameters::Action::Rollback:
               if (true == IsValidSPtr (m_logger))
                 m_logger->log (Severe, "onStart (): action = Rollback");

               if (false == m_journal->rollback ())
                 m_ctrlParams.m_mode = ControlParameters::Mode::Passive;
               break;
          case ControlParameters::Action::Commit:
               if (true == IsValidSPtr (m_logger))
                 m_logger->log (Severe, "onStart (): action = Commit");
                 
               if (false == m_journal->commit ())
               {
                 m_ctrlParams.m_mode = ControlParameters::Mode::Passive; 
                 m_journal->rollback ();  
               }  
               break;
          case ControlParameters::Action::PassiveProcessing:
               if (true == IsValidSPtr (m_logger))
                 m_logger->log (Severe, "onStart (): action = PassiveProcessing");

               if (0 != m_ctrlParams.m_passiveCounter)
               {
                 --(m_ctrlParams.m_passiveCounter);
                 m_ctrlParams.m_mode = ControlParameters::Mode::Passive;
               }  
               else  
               {
                 m_ctrlParams.m_startAction = ControlParameters::Action::Rollback;
                 m_ctrlParams.m_mode        = ControlParameters::Mode::Active;
               }  
               
               if (false == m_journal->rollback ()) // clear journal
                 m_ctrlParams.m_mode = ControlParameters::Mode::Passive;
               break;     
          case ControlParameters::Action::OnceCommit:
               if (true == IsValidSPtr (m_logger))
                 m_logger->log (Severe, "onStart (): action = OnceCommit");
                 
               if (false == m_journal->commit ())
               {
                 m_ctrlParams.m_mode = ControlParameters::Mode::Passive;
                 m_journal->rollback ();  
               }  
               else
               {
                 m_ctrlParams.m_startAction = ControlParameters::Action::Rollback;
                 //m_ctrlParams.m_mode        = ControlParameters::Mode::Active;
               }  
               break;
          case ControlParameters::Action::OnceContinue:
               if (true == IsValidSPtr (m_logger))
                 m_logger->log (Severe, "onStart (): action = OnceContinue");
               
               if (false == m_journal->continueJournal ())
               {
                 m_ctrlParams.m_mode = ControlParameters::Mode::Passive;
                 m_journal->rollback ();
               }  
               else
               {
                 m_ctrlParams.m_startAction = ControlParameters::Action::Rollback;
                 //m_ctrlParams.m_mode        = ControlParameters::Mode::Active;
               }  
               break;     
        }

#ifndef _UD_FREEWARE_      
        m_is_license_valid = is_license_valid ();
        if (ControlParameters::Mode::Active == m_ctrlParams.m_mode)
            check_license ();
#endif // _UD_FREEWARE_
      
        set_state (ControlParameters::State::in_work, ControlParameters::State::err_success);    

#ifndef _UD_FREEWARE_      
        m_trial_counter = m_ctrlParams.m_trial_counter;
#endif // _UD_FREEWARE_
        m_mode          = m_ctrlParams.m_mode;
        saveControlParameters (m_ctrlParams, m_offsetToControlArea, j_bytesPerSector);
        
        if (ControlParameters::Mode::Active == m_ctrlParams.m_mode)
        {
            m_disk_guard_manager.add_volume (m_safe_volume_link_name, m_safeVolume->getName ());
            m_disk_guard_manager.add_volume (m_journal_volume_link_name, m_journalVolume->getName ());
            
            m_disk_guard_manager.create_guard (m_safeVolume->getName ());
            m_disk_guard_manager.create_guard (m_journalVolume->getName ());
        }
      
        if (true == IsValidSPtr (m_logger))
        {
            sprintf (buf, "onStart (): init complete, result mode - %s", CtrlParamSupport::decodeMode (m_mode));
            m_logger->log (Severe, buf);
        }
    } // if (true == queryCtrlParamsResult && true == sizeOK)
    else
    {
        if (true == IsValidSPtr (m_logger))
            m_logger->log (Severe, "onStart (): size journal volume or query control params error");
        
        m_ctrlParams.m_mode = ControlParameters::Mode::Passive;
        m_mode              = m_ctrlParams.m_mode;
    
        if (false == sizeOK)
            set_state (ControlParameters::State::error, ControlParameters::State::err_bad_journal_size);
        else
            set_state (ControlParameters::State::error, ControlParameters::State::err_no_control_block);    
    } // else if (true == queryCtrlParamsResult && true == sizeOK)

DbgPrintMain (("\nVolumeRequestDispatcher::onStart (): state = %d, state_err = %d\n", m_ctrlParams.m_state, m_ctrlParams.m_state_error));

    //m_dispatcher_ready_flag.Increment ();
    //m_dispatcher_ready_event.Set (0, false);
    resume_dispatch ();
    
    get_clusters_for_bootstat_file (m_bootstat_file_clusters);
    onShutdown (reinterpret_cast<PDEVICE_OBJECT>(m_safeVolume->systemObject ()), NULL);
} // onStart
 
NTSTATUS VolumeRequestDispatcher::rejectRequest (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, IN NTSTATUS status, IN ULONG info)
{
DbgPrintMain (("\nVolumeRequestDispatcher::rejectRequest (): status = %08x\n", status));
  pIrp->IoStatus.Status      = status;
  pIrp->IoStatus.Information = info;
  IoCompleteRequest (pIrp, IO_DISK_INCREMENT);
  return status;
} // rejectRequest

NTSTATUS VolumeRequestDispatcher::deferWrite (PDEVICE_OBJECT pDeviceObject, PIRP pIrp)
{
#ifndef _FORCE_DEFERRED_IO_
  if (PASSIVE_LEVEL < KeGetCurrentIrql())
#endif // _FORCE_DEFERRED_IO_
  {
    NTSTATUS status = STATUS_INSUFFICIENT_RESOURCES;
    IoWorkItem* pWorkItem = new IoWorkItem (static_cast <IoWorkItem::FUNC_WORK_ITEM_PROC> (DeferredWrite), PtrToDeferredRequest (new DeferredRequest (this, pDeviceObject, pIrp)));
    kassert (NULL != pWorkItem);
    if (NULL != pWorkItem)
    {
      IoMarkIrpPending (pIrp);
      if (true != pWorkItem->queue ())
      {
        delete pWorkItem;  
      }  
      else
      {
        //IoMarkIrpPending (pIrp);
        return STATUS_PENDING;
      }
    } // if (NULL != pWorkItem)
    
    return rejectRequest (pDeviceObject, pIrp, status, 0);
  } // if (PASSIVE_LEVEL >= KeGetCurrentIrql())

#ifndef _FORCE_DEFERRED_IO_
  return dispatchWrite (pDeviceObject, pIrp);
#endif // _FORCE_DEFERRED_IO_
} // deferWrite

void VolumeRequestDispatcher::DeferredWrite (PtrToDeferredRequest& ptrInfo)
{
  ptrInfo->m_dispatcher->dispatchWrite (ptrInfo->m_deviceObject, ptrInfo->m_irp);
} // DeferredWrite

NTSTATUS VolumeRequestDispatcher::deferRead (PDEVICE_OBJECT pDeviceObject, PIRP pIrp)
{
#ifndef _FORCE_DEFERRED_IO_
  if (PASSIVE_LEVEL < KeGetCurrentIrql())
#endif // _FORCE_DEFERRED_IO_
  {
    NTSTATUS status = STATUS_INSUFFICIENT_RESOURCES;
    IoWorkItem* pWorkItem = new IoWorkItem (static_cast <IoWorkItem::FUNC_WORK_ITEM_PROC> (DeferredRead), PtrToDeferredRequest (new DeferredRequest (this, pDeviceObject, pIrp)));
    kassert (NULL != pWorkItem);
    if (NULL != pWorkItem)
    {
      IoMarkIrpPending (pIrp);
      if (true != pWorkItem->queue ())
      {
        delete pWorkItem;  
      }  
      else
      {
        //IoMarkIrpPending (pIrp);
        return STATUS_PENDING;
      }
    } // if (NULL != pWorkItem)
    
    return rejectRequest (pDeviceObject, pIrp, status, 0);
  } // if (PASSIVE_LEVEL >= KeGetCurrentIrql())
  
#ifndef _FORCE_DEFERRED_IO_
  return dispatchRead (pDeviceObject, pIrp);
#endif // _FORCE_DEFERRED_IO_
} // deferRead

void VolumeRequestDispatcher::DeferredRead (PtrToDeferredRequest& ptrInfo)
{
  ptrInfo->m_dispatcher->dispatchRead (ptrInfo->m_deviceObject, ptrInfo->m_irp);
} // DeferredRead

NTSTATUS VolumeRequestDispatcher::deferFlush (PDEVICE_OBJECT pDeviceObject, PIRP pIrp)
{
#ifndef _FORCE_DEFERRED_IO_
  if (PASSIVE_LEVEL < KeGetCurrentIrql())
#endif // _FORCE_DEFERRED_IO_
  {
    NTSTATUS status = STATUS_INSUFFICIENT_RESOURCES;
    IoWorkItem* pWorkItem = new IoWorkItem (static_cast <IoWorkItem::FUNC_WORK_ITEM_PROC> (DeferredFlush), PtrToDeferredRequest (new DeferredRequest (this, pDeviceObject, pIrp)));
    kassert (NULL != pWorkItem);
    if (NULL != pWorkItem)
    {
      IoMarkIrpPending (pIrp);
      if (true != pWorkItem->queue ())
      {
        delete pWorkItem;  
      }  
      else
      {
        //IoMarkIrpPending (pIrp);
        return STATUS_PENDING;
      }
    } // if (NULL != pWorkItem)
    
    return rejectRequest (pDeviceObject, pIrp, status, 0);
  } // if (PASSIVE_LEVEL >= KeGetCurrentIrql())
  
#ifndef _FORCE_DEFERRED_IO_
  return dispatchFlush (pDeviceObject, pIrp);
#endif // _FORCE_DEFERRED_IO_
} // deferFlush

void VolumeRequestDispatcher::DeferredFlush (PtrToDeferredRequest& ptrInfo)
{
  ptrInfo->m_dispatcher->dispatchFlush (ptrInfo->m_deviceObject, ptrInfo->m_irp);
} // DeferredFlush

NTSTATUS VolumeRequestDispatcher::deferWriteBeforeInit (PDEVICE_OBJECT pDeviceObject, PIRP pIrp)
{
#ifndef _FORCE_DEFERRED_IO_
  if (PASSIVE_LEVEL < KeGetCurrentIrql())
#endif // _FORCE_DEFERRED_IO_
  {
    NTSTATUS status = STATUS_INSUFFICIENT_RESOURCES;
    IoWorkItem* pWorkItem = new IoWorkItem (static_cast <IoWorkItem::FUNC_WORK_ITEM_PROC> (DeferredWriteBeforeInit), PtrToDeferredRequest (new DeferredRequest (this, pDeviceObject, pIrp)));
    kassert (NULL != pWorkItem);
    if (NULL != pWorkItem)
    {
      IoMarkIrpPending (pIrp);
      if (true != pWorkItem->queue ())
      {
        delete pWorkItem;  
      }  
      else
      {
        //IoMarkIrpPending (pIrp);
        return STATUS_PENDING;
      }
    } // if (NULL != pWorkItem)
    
    return rejectRequest (pDeviceObject, pIrp, status, 0);
  } // if (PASSIVE_LEVEL >= KeGetCurrentIrql())
  
#ifndef _FORCE_DEFERRED_IO_
  return dispatchWriteBeforeInit (pDeviceObject, pIrp);
#endif // _FORCE_DEFERRED_IO_
} // deferWriteBeforeInit

void VolumeRequestDispatcher::DeferredWriteBeforeInit (PtrToDeferredRequest& ptrInfo)
{
  ptrInfo->m_dispatcher->dispatchWriteBeforeInit (ptrInfo->m_deviceObject, ptrInfo->m_irp);
} // DeferredWriteBeforeInit

NTSTATUS VolumeRequestDispatcher::deferReadBeforeInit (PDEVICE_OBJECT pDeviceObject, PIRP pIrp)
{
#ifndef _FORCE_DEFERRED_IO_
  if (PASSIVE_LEVEL < KeGetCurrentIrql())
#endif // _FORCE_DEFERRED_IO_
  {
    NTSTATUS status = STATUS_INSUFFICIENT_RESOURCES;
    IoWorkItem* pWorkItem = new IoWorkItem (static_cast <IoWorkItem::FUNC_WORK_ITEM_PROC> (DeferredReadBeforeInit), PtrToDeferredRequest (new DeferredRequest (this, pDeviceObject, pIrp)));
    kassert (NULL != pWorkItem);
    if (NULL != pWorkItem)
    {
      IoMarkIrpPending (pIrp);
      if (true != pWorkItem->queue ())
      {
        delete pWorkItem;  
      }  
      else
      {
        //IoMarkIrpPending (pIrp);
        return STATUS_PENDING;
      }
    } // if (NULL != pWorkItem)
    
    return rejectRequest (pDeviceObject, pIrp, status, 0);
  } // if (PASSIVE_LEVEL >= KeGetCurrentIrql())
  
#ifndef _FORCE_DEFERRED_IO_
  return dispatchReadBeforeInit (pDeviceObject, pIrp);
#endif // _FORCE_DEFERRED_IO_
} // deferReadBeforeInit

void VolumeRequestDispatcher::DeferredReadBeforeInit (PtrToDeferredRequest& ptrInfo)
{
  ptrInfo->m_dispatcher->dispatchReadBeforeInit (ptrInfo->m_deviceObject, ptrInfo->m_irp);
} // DeferredReadBeforeInit

NTSTATUS VolumeRequestDispatcher::dispatchRead (PDEVICE_OBJECT pDeviceObject, PIRP pIrp)
{
    scope_guard busy_counter_guard = make_guard (&(++m_read_busy_counter), std::mem_fun (&KInterlockedCounter::Decrement));

    PIO_STACK_LOCATION currentStack = IoGetCurrentIrpStackLocation (pIrp);
    ULONG    numberOfBytesToRead    = currentStack->Parameters.Read.Length;
    void*    buffer                 = NULL;
    NTSTATUS status                 = STATUS_INSUFFICIENT_RESOURCES;

    kassert (NULL != pIrp->MdlAddress);
    if (NULL != pIrp->MdlAddress)
    {
        buffer = ExAllocatePool (NonPagedPoolCacheAligned, numberOfBytesToRead);
        kassert (NULL != buffer);
        if (NULL != buffer)
        {
            status = m_journal->read (buffer, numberOfBytesToRead, currentStack->Parameters.Read.ByteOffset, pIrp);

            if (STATUS_SUCCESS == status)
                numberOfBytesToRead = mem2mdlcpy (pIrp->MdlAddress, buffer, numberOfBytesToRead);

            ExFreePool (buffer);

            pIrp->IoStatus.Status      = status;
            pIrp->IoStatus.Information = numberOfBytesToRead;
            IoCompleteRequest (pIrp, IO_DISK_INCREMENT);
            return status;
        } // if (NULL != buffer)
    } // if (NULL != pIrp->MdlAddress)

    return rejectRequest (pDeviceObject, pIrp, status, 0);
} // dispatchRead

NTSTATUS VolumeRequestDispatcher::dispatchWrite (PDEVICE_OBJECT pDeviceObject, PIRP pIrp)
{
    scope_guard busy_counter_guard = make_guard (&(++m_write_busy_counter), std::mem_fun (&KInterlockedCounter::Decrement));
    
    PIO_STACK_LOCATION currentStack = IoGetCurrentIrpStackLocation (pIrp);
    ULONG    numberOfBytesToWrite   = currentStack->Parameters.Write.Length;
    void*    buffer                 = NULL;
    NTSTATUS status                 = STATUS_INSUFFICIENT_RESOURCES;

    kassert (NULL != pIrp->MdlAddress);
    if (NULL != pIrp->MdlAddress)
    {
        buffer = ExAllocatePool (NonPagedPoolCacheAligned, numberOfBytesToWrite);
        kassert (NULL != buffer);
        if (NULL != buffer)
        {
            numberOfBytesToWrite = mdl2memcpy (buffer, pIrp->MdlAddress, numberOfBytesToWrite);

            status = m_journal->write (buffer, numberOfBytesToWrite, currentStack->Parameters.Write.ByteOffset, pIrp);

            //      m_journalVolume->flush (NULL);

            //DbgPrintMain (("\nVolumeRequestDispatcher::dispatchWrite (): status = %08x, length = %u (%u)\n", status, currentStack->Parameters.Write.Length, numberOfBytesToWrite));      

            ExFreePool (buffer);

            pIrp->IoStatus.Status      = status;
            pIrp->IoStatus.Information = numberOfBytesToWrite;
            IoCompleteRequest (pIrp, IO_DISK_INCREMENT);
            return status;
        } // if (NULL != buffer)
    } // if (NULL != pIrp->MdlAddress)

    return rejectRequest (pDeviceObject, pIrp, status, 0);
} // dispatchWrite

NTSTATUS VolumeRequestDispatcher::dispatchFlush (PDEVICE_OBJECT pDeviceObject, PIRP pIrp)
{
  NTSTATUS status            = m_journalVolume->flush (pIrp);
//  NTSTATUS status            = STATUS_SUCCESS;

  pIrp->IoStatus.Status      = status;
  pIrp->IoStatus.Information = 0;
  IoCompleteRequest (pIrp, IO_DISK_INCREMENT);

  //return m_safeVolume->continueFlush (pDeviceObject, pIrp);
  return status;
} // dispatchFlush

NTSTATUS VolumeRequestDispatcher::dispatchWriteBeforeInit (PDEVICE_OBJECT pDeviceObject, PIRP pIrp)
{
m_logger->log (Severe, "VolumeRequestDispatcher::dispatchWriteBeforeInit (): start wait");

  m_dispatcher_ready_event.Wait ();

m_logger->log (Severe, "VolumeRequestDispatcher::dispatchWriteBeforeInit (): end wait");

  if (ControlParameters::Mode::Passive == m_mode)
  {
    return m_safeVolume->continueWrite (pDeviceObject, pIrp);
  }  
  else
  {
    if (true == IsValidSPtr (m_journalVolume))
      return dispatchWrite (pDeviceObject, pIrp);
  }

  return rejectRequest (pDeviceObject, pIrp, STATUS_INSUFFICIENT_RESOURCES, 0);
} // dispatchWriteBeforeInit

NTSTATUS VolumeRequestDispatcher::dispatchReadBeforeInit (PDEVICE_OBJECT pDeviceObject, PIRP pIrp)
{
m_logger->log (Severe, "VolumeRequestDispatcher::dispatchReadBeforeInit (): start wait");

  m_dispatcher_ready_event.Wait ();

m_logger->log (Severe, "VolumeRequestDispatcher::dispatchReadBeforeInit (): end wait");

  if (ControlParameters::Mode::Passive == m_mode)
  {
    return m_safeVolume->continueRead (pDeviceObject, pIrp);
  }  
  else
  {
    if (true == IsValidSPtr (m_journalVolume))
      return dispatchRead (pDeviceObject, pIrp);
  }

  return rejectRequest (pDeviceObject, pIrp, STATUS_INSUFFICIENT_RESOURCES, 0);
} // dispatchReadBeforeInit

ULONG VolumeRequestDispatcher::sizeOfSerializedCtrlParams ()
{
  ULONG                             size = 0;
  MemoryOutputStream<unsigned char> mem_out;
  ObjectOutputStream                obj_out (mem_out);
  ControlParameters                 ctrlParams (m_installTime);
  
  if (true == obj_out.writeObject (ctrlParams))
    size = obj_out.size ();

  return size;
} // sizeOfSerializedCtrlParams

bool VolumeRequestDispatcher::queryControlParameters (ControlParameters& ctrlParams, LARGE_INTEGER& offset, size_t bytesPerSector)
{
  bool           result = false;
  ULONG          size   = static_cast<ULONG> (VRD_ROUND_TO_ALIGN (sizeOfSerializedCtrlParams (), bytesPerSector));
  unsigned char* buffer = new unsigned char [size];
  NTSTATUS       status;

  kassert (NULL != buffer);
  if (NULL != buffer)
  {
    status = m_journalVolume->read (buffer, size, offset, NULL);
    kassert (STATUS_SUCCESS == status);
    if (STATUS_SUCCESS == status)
    {
      MemoryInputStream<unsigned char> mem_in (buffer, size);
      ObjectInputStream obj_in (mem_in);
      result = obj_in.readObject (ctrlParams);
    }
    
    delete [] buffer;
  } // if (NULL != buffer)
  
  return result;
} // queryControlParameters

bool VolumeRequestDispatcher::saveControlParameters (ControlParameters& ctrlParams, LARGE_INTEGER& offset, size_t bytesPerSector)
{
  bool               result = false;
  ULONG              size   = 0;
  unsigned char*     buffer = NULL;
  MemoryOutputStream<unsigned char> mem_out;
  ObjectOutputStream obj_out (mem_out);
  
  if (true == obj_out.writeObject (ctrlParams))
  {
    size   = VRD_ROUND_TO_ALIGN (obj_out.size (), bytesPerSector);

    buffer = new unsigned char [size];
    kassert (NULL != buffer);
    if (NULL != buffer)
    {
      obj_out.toArray (buffer, static_cast <int> (size));
      
      NTSTATUS status;
      if (STATUS_SUCCESS == (status = m_journalVolume->write (buffer, size, offset, NULL)))
        result = true;
      
      delete[] buffer;
    }
  } // if (true = ctrlParams.writeObject (obj_out))

  return result;
} // saveControlParameters

bool VolumeRequestDispatcher::isAuthorizationPassed (const ControlParameters& ctrlParams, const AuthenticationInfo& authInfo)
{
DbgPrintMain (("\nVolumeRequestDispatcher::isAuthorizationPassed (): %s (%u)\n", authInfo.m_password.c_str (), authInfo.m_password.size ()));
  unsigned char passwordHash [PASSWORD_HASH_LENGTH + 1];
  
  memset (passwordHash, 0, PASSWORD_HASH_LENGTH + 1);
  
  int size = authInfo.m_password.size ();
  if (0 < size)
  {
    memcpy (passwordHash, authInfo.m_password.c_str (), (PASSWORD_HASH_LENGTH > size) ? size : PASSWORD_HASH_LENGTH);
    calculatePasswordHash (passwordHash);
  }

  bool authorization_result = (0 == memcmp (passwordHash, ctrlParams.m_passwordHash, PASSWORD_HASH_LENGTH));
  kassert (true == authorization_result);
  
  return authorization_result;
} // isAuthorizationPassed

void VolumeRequestDispatcher::calculatePasswordHash (unsigned char* password)
{
//DbgPrintMain (("\nVolumeRequestDispatcher::calculatePasswordHash (%s), hash = ", password));
  for (int i=0; 0 != *password, i<PASSWORD_HASH_LENGTH; ++i, ++password)
  {
    *password ^= 0x55;
//DbgPrintMain (("%02x", *(password-1)));
  }
//DbgPrintMain (("\n"));
} // calculatePasswordHash

bool VolumeRequestDispatcher::save_and_check_control_params (ULONG j_bytesPerSector)
{
    bool save_result = saveControlParameters (m_ctrlParams, m_offsetToControlArea, j_bytesPerSector);
    kassert (true == save_result);  
    if (true == save_result)
    {
        ControlParameters params (m_installTime);
        queryControlParameters (params, m_offsetToControlArea, j_bytesPerSector);
      
        bool cmp_params_result = params.compare (m_ctrlParams);
        kassert (true == cmp_params_result);  
        if (true == cmp_params_result)
            return true;
    }

    return false;
} // save_and_check_control_params

#ifndef _UD_FREEWARE_
bool VolumeRequestDispatcher::is_license_valid ()
{
    return license::is_license_valid (m_license.get (), m_license_length, m_user_id.get (), m_user_id_length);
} // is_license_valid

void VolumeRequestDispatcher::check_license ()
{
    if (false == m_is_license_valid)
    {
        if (0 < m_ctrlParams.m_trial_counter)
            --m_ctrlParams.m_trial_counter;
        else    
            m_ctrlParams.m_mode = ControlParameters::Mode::Passive;
            
DbgPrintMain (("\nVolumeRequestDispatcher::check_license (): license invalid, trial counter = %u, mode = %u", m_ctrlParams.m_trial_counter, m_ctrlParams.m_mode));
    }    
} // check_license
#endif // _UD_FREEWARE_

void VolumeRequestDispatcher::set_state (ControlParameters::State::state_t state, ControlParameters::State::state_error_t state_error)
{
    m_ctrlParams.m_state       = state;
    m_ctrlParams.m_state_error = state_error;
} // set_state

void VolumeRequestDispatcher::get_state (ControlParameters::State::state_t& state, ControlParameters::State::state_error_t& state_error) const
{
    state       = m_ctrlParams.m_state;
    state_error = m_ctrlParams.m_state_error;
} // get_state

void VolumeRequestDispatcher::get_clusters_for_bootstat_file (file_clusters_t& file_clusters)
{
DbgPrintMain (("\nVolumeRequestDispatcher::get_clusters_for_bootstat_file () - start\n"));

    wstring             volume_name;
    wstring             file_name;
    wstring             system_root_link    = KQuerySymLinkTargetName (L"\\SystemRoot");
    wstring::size_type  pos                 = wstring::npos;
    
    while (wstring::npos != (pos = system_root_link.rfind (L'\\', pos)) && 0 != pos)
    {
DbgPrintMain (("\nVolumeRequestDispatcher::get_clusters_for_bootstat_file () - parse[1] %ws\n", wstring (system_root_link.c_str (), pos).c_str ()));

        wstring obj = KQuerySymLinkTargetName (wstring (system_root_link.c_str (), pos));
        if (0 < obj.size ())
        {
            system_root_link = obj.append (system_root_link.c_str () + pos, system_root_link.size () - pos);
            pos              = wstring::npos;
DbgPrintMain (("\nVolumeRequestDispatcher::get_clusters_for_bootstat_file () - parse[2] %ws\n", system_root_link.c_str ()));
        }
        else
        {
            --pos;
        }
    } // while (...)
    
    m_safeVolume->getTargetDeviceName (volume_name);
    
    if (wstring::npos == system_root_link.find (volume_name))
    {
        if (NULL != m_logger.get ())
            m_logger->log (Severe, 0, L"VolumeRequestDispatcher::get_clusters_for_bootstat_file (): bootstat file not found on volume %ws", volume_name.c_str ());
        return;
    }
    
    file_name.assign (system_root_link);
    if (0 < file_name.size () && L'\\' == file_name [file_name.size () - 1])
        file_name.append (L"bootstat.dat");
    else
        file_name.append (L"\\bootstat.dat");
        
    if (NULL != m_logger.get ())
        m_logger->log (Severe, 0, L"VolumeRequestDispatcher::get_clusters_for_bootstat_file (): bootstat file name %ws", file_name.c_str ());
    
    unsigned __int64 clusters_count = 
        file_space::get_file_clusters (
            volume_name, 
            file_name, 
            file_clusters
        );

    if (NULL != m_logger.get ())
        m_logger->log (Severe, 0, L"VolumeRequestDispatcher::get_clusters_for_bootstat_file () - end, clusters_count = %I64d", clusters_count);
} // get_clusters_for_bootstat_file
