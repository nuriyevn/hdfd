//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     udiskcontrolstub.cpp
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

#include <windows.h>

#include "udiskcontrolstub.h" 

#include "udiskcontrol.h"

extern "C" {

BOOL WINAPI DllMain (HINSTANCE hinstDLL, DWORD dwReason, LPVOID lpvReserved)
{
  switch (dwReason)
  {
    case DLL_PROCESS_ATTACH:
         break;
    case DLL_PROCESS_DETACH:
         break;
  }
  return TRUE;
}

UDC_DLL_EXPORT 
HANDLE_UDC UDC_CALL_TYPE UDC_CreateObject ()
{
  HANDLE_UDC result = NULL;

  UDiskControl* diskCtl = new UDiskControl ();
  if (NULL != diskCtl)
  {
    diskCtl->Open ();
    if (true == diskCtl->OpenDevice (SYS_NAME_ASCII))
      result = static_cast <HANDLE_UDC> (diskCtl);
    else
      delete diskCtl;
  }

  return result;
} // CreateObject

UDC_DLL_EXPORT 
void UDC_CALL_TYPE UDC_DestroyObject (HANDLE_UDC handle)
{
  if (NULL != handle)
    delete static_cast <UDiskControl*> (handle);
} // DestroyObject
                                       
UDC_DLL_EXPORT 
bool UDC_CALL_TYPE UDC_GetVersion (HANDLE_UDC handle, DWORD& rdwVersion)
{
  if (NULL != handle)
    return static_cast <UDiskControl*> (handle)->getVersion (rdwVersion);
  return false;
} // GetVersion

}
