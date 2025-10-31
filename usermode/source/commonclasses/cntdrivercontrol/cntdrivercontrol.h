//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     cntdrivercontrol.h
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:11:58 2004
//  
// Revision History:
//  
////

#ifndef __NT_DRIVER_CONTROL
 #define __NT_DRIVER_CONTROL

#ifndef STRICT
 #define STRICT
#endif //STRICT

//#ifndef UNICODE
// #define UNICODE 1
//#endif

//#ifndef _UNICODE
// #define _UNICODE 1
//#endif

#include <windows.h>
#include <tchar.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <crtdbg.h>

#include "../CCriticalSection/CCriticalSection.h"

class CNtDriverControl;
//**********************************************************************//

class CNtDriverControl
{
  public:
   typedef  struct _USER_COMMAND
   {
     DWORD     m_dwCommand;
     LPVOID    m_pInBuffer;
     DWORD     m_dwInBufferSize;
     LPVOID    m_pOutBuffer;
     DWORD     m_dwOutBufferSize;
     DWORD     m_dwBytesReturned;
     
     _USER_COMMAND(void)
     {
       memset(this, 0, sizeof(_USER_COMMAND));
     }
   } USER_COMMAND, *PUSER_COMMAND;


   explicit 
   CNtDriverControl();
   virtual ~CNtDriverControl();
   
   virtual    bool       Open(const TCHAR* pszDriverFileName = NULL, const TCHAR* pszDriverName= NULL);
   virtual    bool       Close();
   virtual    bool       OpenDevice(const TCHAR *pszDeviceName);
   virtual    bool       CloseDevice();
   virtual    bool       Start();
   virtual    bool       Stop();
   virtual    bool       Install();
   virtual    bool       Remove();
   virtual    bool       RemoveForce ();
   virtual    bool       Load(const TCHAR *pszDeviceName);
   virtual    bool       Unload();
   virtual    bool       SendCommand(USER_COMMAND *pUserCommand);

              bool       IsWindowsNt();

  protected:
              void       DriverErrorMessage ();
              void       DriverErrorMessage (DWORD dwLastError);
              void       DriverErrorMessage (DWORD dwLastError, const TCHAR* pszHeader);

  private:
   CNtDriverControl(const CNtDriverControl&) {};
   CNtDriverControl& operator=(const CNtDriverControl& right) { return *this; };

  protected:
   HANDLE           m_hDrv;
   TCHAR*           m_pszDriverFileName;
   TCHAR*           m_pszDriverName;
   CCriticalSection m_SynchroObject;
}; // CNtDriverControl

void __inline CNtDriverControl::DriverErrorMessage ()
{
  DriverErrorMessage (GetLastError(), _T("Error"));
} // DriverErrorMessage

void __inline CNtDriverControl::DriverErrorMessage (DWORD dwLastError)
{
  DriverErrorMessage (dwLastError, _T("Error"));
} // DriverErrorMessage

void __inline CNtDriverControl::DriverErrorMessage (DWORD dwLastError, const TCHAR* pszHeader)
{
  TCHAR *MsgBuf;

  FormatMessage(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM,
                NULL,
                dwLastError,
                MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), // Default language
                (LPTSTR) &MsgBuf,
                0,
                NULL
               );
#ifdef _CONSOLE
  wsprintf (_T("%s%s"), pszHeader, MsgBuf);
#else  
  MessageBox(GetForegroundWindow(), MsgBuf, pszHeader, MB_OK);
#endif // _CONSOLE
  LocalFree(MsgBuf);
} // DriverErrorMessage

#ifndef _DebugMessage
 #ifdef _DEBUG
 #define  _DebugMessage(FunctionName)   { _CrtDbgReport(0, __FILE__, __LINE__, NULL, #FunctionName); }
 #else
 #define  _DebugMessage(FunctionName)   { ; }
 #endif
#endif //_DebugMessage(FunctionName)

#endif





