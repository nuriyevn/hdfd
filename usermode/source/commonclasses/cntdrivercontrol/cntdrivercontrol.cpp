//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     cntdrivercontrol.cpp
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:11:57 2004
//  
// Revision History:
//  
////

#define STRICT
//#define UNICODE
//#define _UNICODE

#include "CNtDriverControl.h"
#include "../CLocker/CLocker.h"

CNtDriverControl::CNtDriverControl()
{
  m_hDrv = INVALID_HANDLE_VALUE;
  m_pszDriverFileName = NULL;
  m_pszDriverName = NULL;
}

CNtDriverControl::~CNtDriverControl(void)
{
  Close();
}

bool CNtDriverControl::SendCommand(USER_COMMAND *pUserCommand)
{
  //CLocker locker(&m_SynchroObject);

  m_SynchroObject.Lock();

  if (m_hDrv == INVALID_HANDLE_VALUE || pUserCommand == NULL)
  {
    m_SynchroObject.UnLock();
    return false;
  }

  __try
  {
    if (!DeviceIoControl(m_hDrv, pUserCommand->m_dwCommand,
                         pUserCommand->m_pInBuffer, pUserCommand->m_dwInBufferSize,
                         pUserCommand->m_pOutBuffer, pUserCommand->m_dwOutBufferSize,
                         &pUserCommand->m_dwBytesReturned,
                         NULL                                     // lpOverlapped
                        )
      )
    {
      //DriverErrorMessage();
      m_SynchroObject.UnLock();
      return false;
    }
  }
  __except(EXCEPTION_EXECUTE_HANDLER)
  {
    _DebugMessage("bool DriverControl::SendCommand(USER_COMMAND *lpUserCommand)");
    m_SynchroObject.UnLock();
    return false;
  }

  m_SynchroObject.UnLock();

  return true;
}

bool CNtDriverControl::IsWindowsNt()
{
  OSVERSIONINFO  OSVer;

  OSVer.dwOSVersionInfoSize = sizeof(OSVERSIONINFO);

  if (!GetVersionEx(&OSVer))
  {
//    DriverErrorMessage();
    return false;
  }

  if (
      OSVer.dwPlatformId == VER_PLATFORM_WIN32s ||
      OSVer.dwPlatformId == VER_PLATFORM_WIN32_WINDOWS
     )
  {
//    MessageBox (GetForegroundWindow(), 
//               _T("Kernel mode driver supported only WinNT !"), _T("Information"), MB_OK);
    return false;
  }

  return true;
}

bool CNtDriverControl::Open(const TCHAR* pszDriverFileName, const TCHAR* pszDriverName)
{
  CLocker locker(&m_SynchroObject);

  if (IsWindowsNt() == false)
    return false;

  if (!Close())
    return false;

  int Length;
  
  if (pszDriverFileName != NULL)
  {
    Length = lstrlen(pszDriverFileName);
    if (Length != 0)
    {
      m_pszDriverFileName = new TCHAR[Length+sizeof(TCHAR)];
      if (m_pszDriverFileName == NULL)  
        return false;
      lstrcpy(m_pszDriverFileName, pszDriverFileName);
    }
  }

  if (pszDriverName != NULL)
  {
    Length = lstrlen(pszDriverName);
    if (Length != 0)
    {
      m_pszDriverName = new TCHAR[Length+sizeof(TCHAR)];
      if (m_pszDriverName == NULL)  
      {
        if (m_pszDriverFileName != NULL)
          delete[] m_pszDriverFileName;
        m_pszDriverFileName = NULL;
        return false;
      }
      lstrcpy(m_pszDriverName, pszDriverName);
    }
  }

  return true;
}

bool CNtDriverControl::Close()
{
  CLocker locker(&m_SynchroObject);

  CloseDevice();

  if (m_pszDriverFileName)
    delete[] m_pszDriverFileName;
  m_pszDriverFileName = NULL;
  if (m_pszDriverName)
    delete[] m_pszDriverName;
  m_pszDriverName = NULL;

  return true;
}

bool CNtDriverControl::OpenDevice(const TCHAR *pszDeviceName)
{
  CLocker locker(&m_SynchroObject);

  if (pszDeviceName == NULL)
    return false;

  TCHAR    completeDeviceName[2048];
  HANDLE   hDevice;

  wsprintf(completeDeviceName, TEXT("\\\\.\\%s"), pszDeviceName);

  hDevice = CreateFile( completeDeviceName,
                        GENERIC_READ | GENERIC_WRITE,
                        0,
                        NULL,
                        OPEN_EXISTING,
                        FILE_ATTRIBUTE_NORMAL,
                        NULL
                        );
  if ( hDevice == ((HANDLE)INVALID_HANDLE_VALUE) )
    return false;

  // If user wants handle, give it to them.  Otherwise, just close it.
  m_hDrv = hDevice;

  return true;
}

bool CNtDriverControl::CloseDevice()
{
  CLocker locker(&m_SynchroObject);

  if (m_hDrv != INVALID_HANDLE_VALUE)
    CloseHandle(m_hDrv);

  m_hDrv = INVALID_HANDLE_VALUE;

  return true;
}

bool CNtDriverControl::Start()
{
  CLocker locker(&m_SynchroObject);

  if (m_pszDriverName == NULL)
    return false;

  SC_HANDLE  schService;
  bool       ret;
  SC_HANDLE  schSCManager;

  schSCManager = OpenSCManager(NULL, NULL, SC_MANAGER_ALL_ACCESS);
  if (schSCManager == NULL)
    return false;
    
//  SC_LOCK sclLock = LockServiceDatabase (schSCManager);    

  schService = OpenService(schSCManager,
                           m_pszDriverName,
                           SERVICE_ALL_ACCESS);
  if (schService == NULL)
  {
//    if (NULL != sclLock)
//      UnlockServiceDatabase (sclLock);
    CloseServiceHandle(schSCManager);
    return false;
  }
  
//  if (NULL != sclLock)
//    UnlockServiceDatabase (sclLock);

  DWORD lastError;
  ret =    (StartService(schService, 0, NULL) == TRUE)
        || ((lastError = GetLastError()) == ERROR_SERVICE_ALREADY_RUNNING);

  if (false == ret)
    DriverErrorMessage (lastError, _T("CNtDriverControl::Start(): "));
    
  CloseServiceHandle(schService);
  CloseServiceHandle(schSCManager);

  return ret;
} // Start

bool CNtDriverControl::Stop()
{
  CLocker locker(&m_SynchroObject);

  if (m_pszDriverName == NULL)
    return false;

  SC_HANDLE       schService;
  bool            ret;
  SERVICE_STATUS  serviceStatus;
  SC_HANDLE       schSCManager;

  schSCManager = OpenSCManager(NULL, NULL, SC_MANAGER_ALL_ACCESS);
  if (schSCManager == NULL)
    return false;
    
//  SC_LOCK sclLock = LockServiceDatabase (schSCManager);    

  schService = OpenService(schSCManager, m_pszDriverName, SERVICE_ALL_ACCESS);
  if (schService == NULL)
  {
//    if (NULL != sclLock)
//      UnlockServiceDatabase (sclLock);
    CloseServiceHandle(schSCManager);
    return false;
  }

  ret = ControlService(schService, SERVICE_CONTROL_STOP, &serviceStatus) == TRUE;
  if (false == ret)
    DriverErrorMessage (GetLastError (), _T("CNtDriverControl::Stop(): "));

  CloseServiceHandle(schService);
  
//  if (NULL != sclLock)
//    UnlockServiceDatabase (sclLock);
  CloseServiceHandle(schSCManager);

  return ret;
} // Stop

/****************************************************************************
*
*    FUNCTION: Install(IN SC_HANDLE)
*
*    PURPOSE: Creates a driver service.
*
****************************************************************************/
bool CNtDriverControl::Install()
{
  CLocker locker(&m_SynchroObject);

  if (m_pszDriverName == NULL || m_pszDriverFileName == NULL)
    return false;
  
  SC_HANDLE       schSCManager;

  schSCManager = OpenSCManager(NULL, NULL, SC_MANAGER_ALL_ACCESS);
  if (schSCManager == NULL)
    return false;
    
//  SC_LOCK sclLock = LockServiceDatabase (schSCManager);  

  SC_HANDLE  schService;

  schService = CreateService(schSCManager,          // SCManager database
                             m_pszDriverName,       // name of service
                             m_pszDriverName,       // name to display
                             SERVICE_ALL_ACCESS,    // desired access
                             SERVICE_KERNEL_DRIVER, // service type
                             SERVICE_DEMAND_START,  // start type
                             SERVICE_ERROR_NORMAL,  // error control type
                             m_pszDriverFileName,   // service's binary
                             NULL,                  // no load ordering group
                             NULL,                  // no tag identifier
                             NULL,                  // no dependencies
                             NULL,                  // LocalSystem account
                             NULL                   // no password
                             );
  if (schService == NULL)
  {
//    if (NULL != sclLock)
//      UnlockServiceDatabase (sclLock);
    CloseServiceHandle(schSCManager);
    return false;
  }

  CloseServiceHandle(schService);
  
//  if (NULL != sclLock)
//    UnlockServiceDatabase (sclLock);
  CloseServiceHandle(schSCManager);

  return true;
}

/****************************************************************************
*
*    FUNCTION: Remove(IN SC_HANDLE)
*
*    PURPOSE: Deletes the driver service.
*
****************************************************************************/
bool CNtDriverControl::Remove()
{
  CLocker locker(&m_SynchroObject);

  if (m_pszDriverName == NULL)
    return false;

  SC_HANDLE       schSCManager;

  schSCManager = OpenSCManager(NULL, NULL, SC_MANAGER_ALL_ACCESS);
  if (schSCManager == NULL)
    return false;

//  SC_LOCK sclLock = LockServiceDatabase (schSCManager);
  
  SC_HANDLE  schService;
  bool       ret;

  schService = OpenService(schSCManager,
                           m_pszDriverName,
                           SERVICE_ALL_ACCESS);

  if (schService == NULL)
  {
//    if (NULL != sclLock)
//      UnlockServiceDatabase (sclLock);
    CloseServiceHandle(schSCManager);
    return false;
  }

  ret = DeleteService(schService) == TRUE;
  if (false == ret)
    DriverErrorMessage (GetLastError (), _T("CNtDriverControl::Remove(): "));
    
  CloseServiceHandle(schService);
  
//  if (NULL != sclLock)
//      UnlockServiceDatabase (sclLock);
  CloseServiceHandle(schSCManager);

  return ret; 
} // Remove

bool CNtDriverControl::RemoveForce ()
{
  if (false == Remove())
  {
    Sleep (1000);
    return Remove();
  }  
  return true;  
} // RemoveForce

/****************************************************************************
*
*    FUNCTION: Unload()
*
*    PURPOSE: Stops the driver and has the configuration manager unload it.
*
****************************************************************************/
bool CNtDriverControl::Unload()
{
  CloseDevice();
  Stop();
  Remove();

  return true;
}



/****************************************************************************
*
*    FUNCTION: Load()
*
*    PURPOSE: Registers a driver with the system configuration manager 
*        and then loads it.
*
****************************************************************************/
bool CNtDriverControl::Load(const TCHAR *pszDeviceName)
{
  bool            okay;

  // Remove previous instance
  Remove();

  // Ignore success of installation: it may already be installed.
  Install();

  // Ignore success of start: it may already be started.
  Start();

  // Do make sure we can open it.
  okay = OpenDevice(pszDeviceName);

  return okay;
}





