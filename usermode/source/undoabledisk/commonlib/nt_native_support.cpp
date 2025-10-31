
#include "nt_native_support.h"

namespace NT {

NTSTATUS adjust_privilege (ULONG Privilege, BOOLEAN Enable)
{

    NTSTATUS status;
    TOKEN_PRIVILEGES privSet;
    HANDLE tokenHandle;
//    TOKEN_PRIVILEGES tokenPriv;

    // Open current process token
    status = NtOpenProcessToken (NtCurrentProcess(), TOKEN_ALL_ACCESS, &tokenHandle);

    if (!NT_SUCCESS(status))
        return status;

    // Set up the information about the privilege we are adjusting
    privSet.PrivilegeCount = 1;
    privSet.Privileges[0].Luid = RtlConvertUlongToLuid (Privilege);
    
    if (Enable)
        privSet.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;
    else
        privSet.Privileges[0].Attributes = 0;

    status = NtAdjustPrivilegesToken(tokenHandle,
                                     FALSE, // don't disable all privileges
                                     &privSet,
                                     sizeof(privSet),
                                     NULL, // old privileges - don't care
                                     NULL); // returned length

    // Close the process token handle
    (void) ZwClose(tokenHandle);
    return status;
} // adjust_privilege

} // namespace NT {

#pragma comment(lib, "ntdll.lib")

