
#ifndef _cb_swdev_common_lib_nt_native_support_h_
 #define _cb_swdev_common_lib_nt_native_support_h_

extern "C" {

#pragma warning (push)
#pragma warning (disable:4103)
#pragma pack (push)

//#include <ntddk.h> 
#include <ntifs.h> 

#pragma pack (pop)
#pragma warning (pop) 

}
 
namespace NT {

extern "C" {

NTSYSAPI
NTSTATUS 
NTAPI
NtFsControlFile ( 
    HANDLE FileHandle,
    HANDLE Event,                   // optional
    PIO_APC_ROUTINE ApcRoutine,     // optional
    PVOID ApcContext,               // optional
    PIO_STATUS_BLOCK IoStatusBlock, 
    ULONG FsControlCode,
    PVOID InputBuffer,              // optional
    ULONG InputBufferLength,
    PVOID OutputBuffer,             // optional
    ULONG OutputBufferLength
    );
    
NTSYSAPI
NTSTATUS 
NTAPI
RtlAdjustPrivilege (
    ULONG Privilege, 
    BOOLEAN Enable, 
    BOOLEAN CurrentThread, 
    BOOLEAN* Enabled
    );   
    
NTSYSAPI
NTSTATUS
NTAPI
NtOpenProcessToken (
    IN HANDLE ProcessHandle,
    IN ACCESS_MASK DesiredAccess,
    OUT PHANDLE TokenHandle
    );
     
     
NTSYSAPI
NTSTATUS
NTAPI
NtWaitForSingleObject(
    IN HANDLE Handle,
    IN BOOLEAN Alertable,
    IN PLARGE_INTEGER Timeout OPTIONAL
    );

}

NTSTATUS adjust_privilege (ULONG Privilege, BOOLEAN Enable);

} // namespace NT

#endif // _cb_swdev_common_lib_nt_native_support_h_
