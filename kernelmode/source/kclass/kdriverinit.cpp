//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kdriverinit.cpp
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:14:54 2004
//  
// Revision History:
//  
////

#ifdef _KCLASS_USE_DEFAULT_KDRIVER_CREATION_

#include "kbase.h"
#include "kiomanagerobjects/kdriver.h"
#include "klogging/klogger.h"
#include "klogging/kconsoleloghandler.h"

using namespace kclass;

//*********************************************************************************//

//
// default OnDriverEntry & OnDriverUnload for usage class KDriver
//
extern void create_kdriver_object (PDRIVER_OBJECT pDriverObject, PUNICODE_STRING pRegistryPath);

NTSTATUS
OnDriverEntry (
  IN PDRIVER_OBJECT DriverObject,
  IN PUNICODE_STRING RegistryPath,
  IN OUT bool* bUninit
  )
{
DbgPrintMain(("\nOnDriverEntry - Start\n"));
  kassert (PASSIVE_LEVEL >= KeGetCurrentIrql());

  NTSTATUS       NtStatus = STATUS_UNSUCCESSFUL;

  //
  // create logger instance
  //
#if DBG  
  KLogger::Instance <KLogger> (All);
#else
  KLogger::Instance <KLogger> (Severe);
#endif // DBG  
#if DBG
  if (true == IsValidSPtr (KLogger::Instance ()))
  {
    KLogger::Instance ()->addHandler (KLogHandler::PtrToKLogHandler (new KConsoleLogHandler ()));
    KLogger::Instance ()->log (Finest, "Logger started\n");
  }
#endif // DBG
  
  //
  // create driver instance
  //
  create_kdriver_object (DriverObject, RegistryPath);
  //KDriver::PtrToKDriver (KDriver::Instance <TDriver> (DriverObject, RegistryPath));
  //KDriver::PtrToKDriver (KDriver::Instance <SysBlocker> (DriverObject, RegistryPath, KRequestDispatcher::PtrToKHandlerResolver (PtrToKDevlockResolver (NULL))));
  //KDriver::PtrToKDriver (KDriver::Instance <SysBlocker> (DriverObject, RegistryPath, PtrToKDevlockResolver (NULL)));
  
  kassert (true == IsValidSPtr (KDriver::Instance ()));
  if (false == IsValidSPtr (KDriver::Instance ()))
  {
DbgPrintMain(("\nOnDriverEntry - end NtStatus = %08x\n", NtStatus));    
    return NtStatus;
  }  
    
  NtStatus = KDriver::Instance ()->onDriverEntry ();
  if (STATUS_SUCCESS != NtStatus)
  {
    KDriver::Instance ()->destroy ();
  } // if (STATUS_SUCCESS != NtStatus)

DbgPrintMain(("\nOnDriverEntry - end NtStatus = %08x\n", NtStatus));
  return NtStatus;  
} // OnDriverEntry

VOID
OnDriverUnload (
  IN  PDRIVER_OBJECT  DriverObject,
  IN OUT bool* pbUninit
  )
{
  kassert (PASSIVE_LEVEL >= KeGetCurrentIrql());

  if (true == IsValidSPtr (KDriver::Instance ()))
  {
    KDriver::Instance ()->onDriverUnload ();
    KDriver::Instance ()->destroy ();
  }  
  
  return;
} // OnDriverUnload

#endif //_KCLASS_USE_DEFAULT_KDRIVER_CREATION_
//
//
//




