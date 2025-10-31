//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kbase.cpp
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

#include "kbase.h"
#include "kinitterm.h"

using namespace kclass;

//
// msvc 7.x rtti support
//
//$(VCInstallDir) = E:\DevNet\Vc7
//$(VCInstallDir)\crt\src\intel\st_lib\eh.lib
//$(VCInstallDir)\crt\src\intel\st_lib\exsup.obj
//$(VCInstallDir)\crt\src\intel\st_lib\sehprolg.obj

//
// msvc 6.x rtti support
//
//$(VCInstallDir) = D:\DevStudio\VC98
//$(VCInstallDir)\crt\src\intel\st_lib\ehprolog.obj 
//$(VCInstallDir)\crt\src\intel\st_lib\ehvecctr.obj 
//$(VCInstallDir)\crt\src\intel\st_lib\ehveccvb.obj 
//$(VCInstallDir)\crt\src\intel\st_lib\ehvecdtr.obj 
//$(VCInstallDir)\crt\src\intel\st_lib\exsup.obj 
//$(VCInstallDir)\crt\src\intel\st_lib\frame.obj 
//$(VCInstallDir)\crt\src\intel\st_lib\hooks.obj 
//$(VCInstallDir)\crt\src\intel\st_lib\lowhelpr.obj 
//$(VCInstallDir)\crt\src\intel\st_lib\rtti.obj 
//$(VCInstallDir)\crt\src\intel\st_lib\stdexcpt.obj 
//$(VCInstallDir)\crt\src\intel\st_lib\throw.obj 
//$(VCInstallDir)\crt\src\intel\st_lib\trnsctrl.obj 
//$(VCInstallDir)\crt\src\intel\st_lib\typinfo.obj 
//$(VCInstallDir)\crt\src\intel\st_lib\typname.obj 
//$(VCInstallDir)\crt\src\intel\st_lib\undname.obj 
//$(VCInstallDir)\crt\src\intel\st_lib\unhandld.obj 
//$(VCInstallDir)\crt\src\intel\st_lib\user.obj 
//$(VCInstallDir)\crt\src\intel\st_lib\validate.obj 


#ifdef __cplusplus
extern "C"
#endif
NTSTATUS DriverEntry(IN PDRIVER_OBJECT DriverObject, IN PUNICODE_STRING RegistryPath);

#ifdef __cplusplus
extern "C"
#endif
VOID DriverUnload(IN PDRIVER_OBJECT DriverObject);

extern NTSTATUS OnDriverEntry(IN PDRIVER_OBJECT DriverObject, IN PUNICODE_STRING RegistryPath, IN OUT bool* pbUninit);
extern VOID OnDriverUnload(IN PDRIVER_OBJECT DriverObject, IN OUT bool* pbUninit);

static PDRIVER_OBJECT saveDriverObject = NULL;

void EnableUnload ()
{
  if (NULL != saveDriverObject)
    saveDriverObject->DriverUnload = DriverUnload;
} // EnableUnload

void DisableUnload ()
{
  if (NULL != saveDriverObject)
    saveDriverObject->DriverUnload = NULL;
} // DisableUnload 

#ifdef __cplusplus
extern "C"
#endif
NTSTATUS
DriverEntry (
  IN PDRIVER_OBJECT DriverObject,
  IN PUNICODE_STRING RegistryPath
  )
{
  saveDriverObject = DriverObject;
  
  NTSTATUS NtStatus;
DbgPrint("\nDriverEntry: start\n");
  
  EnableUnload ();

  MmQuerySystemSize();
  pBaseHeap = new(BASE_HEAP_SIZE, BASE_HEAP_POOL_TYPE) KHeap();
  if (pBaseHeap == NULL)
  {
DbgPrintMain(("\nDriverEntry: new(...) KHeap() - ERROR\n"));
DbgPrint("\nDriverEntry: new(...) KHeap() - ERROR\n");
    return STATUS_UNSUCCESSFUL;
  }
  
  // set up our minimal cheezy atexit table
  _atexit_init ();

  // Call C++ constructors
  _initterm ( __xc_a, __xc_z );

  bool bUninit = true;
  NtStatus = OnDriverEntry(DriverObject, RegistryPath, &bUninit);
  if (NtStatus != STATUS_SUCCESS && bUninit == true)
  {
    _DoExit ();
    if (pBaseHeap != NULL)
    {
      pBaseHeap->Destroy();
      pBaseHeap = NULL;
    }
  }

DbgPrintMain (("\nDriverEntry: Exit - %08x\n", NtStatus));
DbgPrint ("\nDriverEntry: Exit - %08x\n", NtStatus);
  return NtStatus;
} // DriverEntry

#ifdef __cplusplus
extern "C"
#endif
VOID
DriverUnload (
  IN PDRIVER_OBJECT DriverObject
  )
{
DbgPrint ("\nDriverUnload: Start\n");
  bool bUninit = true;
  OnDriverUnload(DriverObject, &bUninit);

  if (bUninit == true)
  {
    _DoExit ();
    if (pBaseHeap != NULL)
      pBaseHeap->Destroy();
    pBaseHeap = NULL;
  }
DbgPrint ("\nDriverUnload: End\n");
} // DriverUnload

#if DBG && defined(_X86_)

//Entry:
//       EAX = size of local frame
//
//Exit:
//       ESP = new stackframe, if successful

#ifdef __cplusplus
extern "C"
#endif
void __declspec(naked) __cdecl _chkesp()
{
#ifndef _PAGESIZE_
    #define _PAGESIZE_ 1000h
#endif //_PAGESIZE_

    __asm
    {
        push    ecx                     // save ecx
        cmp     eax, _PAGESIZE_         // more than one page requested?
        lea     ecx, [esp] + 8          // compute new stack pointer in ecx
                                        // correct for return address and
                                        // saved ecx
        jb      short lastpage          // no


probepages:

        sub     ecx, _PAGESIZE_         // yes, move down a page
        sub     eax, _PAGESIZE_         // adjust request and...

        test    dword ptr [ecx], eax    // ...probe it

        cmp     eax, _PAGESIZE_         // more than one page requested?
        jae     short probepages        // no


lastpage:

        sub     ecx, eax                // move stack down by eax
        mov     eax, esp                // save current tos and do a...

        test    dword ptr [ecx], eax    // ...probe in case a page was crossed

        mov     esp, ecx                // set the new stack pointer

        mov     ecx, dword ptr [eax]    // recover ecx
        mov     eax, dword ptr [eax + 4]// recover return address

        push    eax                     // prepare return address
                                        // ...probe in case a page was crossed
        ret
    }
}

#endif // DBG


#ifdef __cplusplus
extern "C" {
#endif

NTSYSAPI
VOID
NTAPI
RtlRaiseException (
    IN PEXCEPTION_RECORD ExceptionRecord
    );

/*
 * The statement:
 *
 *   throw E();
 *
 * will be translated by the compiler to:
 *
 *   E e = E();
 *   _CxxThrowException(&e, ...);
 *
 * and _CxxThrowException is implemented as:
 *
 *   #define CXX_FRAME_MAGIC 0x19930520
 *   #define CXX_EXCEPTION   0xe06d7363
 *
 *   void _CxxThrowException(void *object, cxx_exception_type *type)
 *   {
 *       ULONG args[3];
 *
 *       args[0] = CXX_FRAME_MAGIC;
 *       args[1] = (ULONG) object;
 *       args[2] = (ULONG) type;
 *
 *       RaiseException(CXX_EXCEPTION, EXCEPTION_NONCONTINUABLE, 3, args);
 *   }
 *
 * so whats left for us to implement is RaiseException
 *
 */
VOID
NTAPI
RaiseException (
    ULONG   ExceptionCode,
    ULONG   ExceptionFlags,
    ULONG   NumberParameters,
    PULONG  ExceptionInformation
    )
{
  EXCEPTION_RECORD ExceptionRecord = {
      ExceptionCode,
      ExceptionFlags & EXCEPTION_NONCONTINUABLE,
      NULL,
      RaiseException,
      NumberParameters > EXCEPTION_MAXIMUM_PARAMETERS ? EXCEPTION_MAXIMUM_PARAMETERS : NumberParameters
  };

  RtlCopyMemory (
      ExceptionRecord.ExceptionInformation,
      ExceptionInformation,
      ExceptionRecord.NumberParameters * sizeof(ULONG)
      );

  RtlRaiseException(&ExceptionRecord);
} // RaiseException

//
// Internal function to probe memory.
//
static ULONG NTAPI probe (const PVOID Buffer, ULONG Length, LOCK_OPERATION Operation)
{
  PMDL    Mdl;
  ULONG   IsBadPtr;

  Mdl = IoAllocateMdl (Buffer, Length, FALSE, FALSE, 0);

  __try
  {
      MmProbeAndLockPages (Mdl, KernelMode, Operation);
      MmUnlockPages (Mdl);
      IsBadPtr = FALSE;
  }
  __except (EXCEPTION_EXECUTE_HANDLER)
  {
      IsBadPtr = TRUE;
  }

  IoFreeMdl (Mdl);

  return IsBadPtr;
} // probe

//
// Used by the run-time support for exception handling.
//

ULONG NTAPI IsBadReadPtr (const PVOID Buffer, ULONG Length)
{
  return probe (Buffer, Length, IoReadAccess);
} // IsBadReadPtr

ULONG NTAPI IsBadWritePtr (PVOID Buffer, ULONG Length)
{
  return probe (Buffer, Length, IoWriteAccess);
} // IsBadWritePtr

ULONG NTAPI IsBadCodePtr (const PVOID Buffer)
{
  return probe (Buffer, 1, IoReadAccess);
} // IsBadCodePtr

//
// When using exception handling the compiler will generate a call to
// SetUnhandledExceptionFilter to install a function that calls abort.
// In a driver there is no top level C++ exception handler to catch an
// unhandled exception so we ignore these but dummy functions must be
// included to link the driver.
//

void __cdecl abort (void)
{
  ASSERT (false);
} // abort

PVOID NTAPI SetUnhandledExceptionFilter (PVOID p)
{
  return 0;
} // SetUnhandledExceptionFilter

#ifdef __cplusplus
} // extern "C"
#endif





