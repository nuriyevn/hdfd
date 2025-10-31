//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kutils.cpp
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:14:57 2004
//  
// Revision History:
//  
////

#include "kutils.h"
#include "kfile.h"

#include <list>


namespace kclass {

void 
KDbgPrintW (
   IN PWSTR pwszString,
   IN bool bAddEndOfLine
   )
{
  ANSI_STRING    AnsiString;
  UNICODE_STRING UnicodeString;
  
  if (pwszString != NULL)
  {
    if (KeGetCurrentIrql() != PASSIVE_LEVEL)
    {
      if (bAddEndOfLine == true)
        DbgPrint ("KeGetCurrentIrql() != PASSIVE_LEVEL\n");  
      else  
        DbgPrint ("KeGetCurrentIrql() != PASSIVE_LEVEL");  
    }
    else
    {
      RtlInitUnicodeString(&UnicodeString, pwszString);
      RtlUnicodeStringToAnsiString(&AnsiString, &UnicodeString, TRUE);
      if (strlen(AnsiString.Buffer))
      {
        if (bAddEndOfLine == true)
          DbgPrint ("%s \n", AnsiString.Buffer);
        else
          DbgPrint ("%s", AnsiString.Buffer);  
      }  
      RtlFreeAnsiString(&AnsiString);
    }
  }
} // KDbgPrintW

#if (VER_PRODUCTBUILD < 2195) // (VER_PRODUCTBUILD >= 2195) for win2k and above
NTSTATUS
SeQueryInformationToken (
    IN PACCESS_TOKEN            Token,
    IN TOKEN_INFORMATION_CLASS  TokenInformationClass,
    OUT PVOID*                  TokenInformation
    )
{
  kassert (NULL != TokenInformation);
  kassert (PASSIVE_LEVEL == KeGetCurrentIrql());
  
  if (NULL == TokenInformation)
    return STATUS_UNSUCCESSFUL;
    
  if (PASSIVE_LEVEL != KeGetCurrentIrql())
    return STATUS_UNSUCCESSFUL;
    
  NTSTATUS     NtStatus;  
  ACCESS_MASK  accessMask = TOKEN_QUERY;
  HANDLE       hToken     = NULL;
  
  if (TokenSource == TokenInformationClass)
    accessMask = TOKEN_QUERY_SOURCE;
  
  NtStatus = ObOpenObjectByPointer (Token, 0, 0, accessMask, 0, KernelMode, &hToken);
  if (NT_SUCCESS(NtStatus)) 
  {
    ULONG dwSizeOfToken = 0;
    NtStatus = ZwQueryInformationToken (hToken, TokenInformationClass, NULL, 0, &dwSizeOfToken);
    if (STATUS_BUFFER_TOO_SMALL == NtStatus)
    {
      void* pTokenInfo = ::ExAllocatePool (PagedPool, dwSizeOfToken);
      if (NULL != pTokenInfo)
      {
        NtStatus = ZwQueryInformationToken (hToken, TokenInformationClass, pTokenInfo, dwSizeOfToken, &dwSizeOfToken);
        if (NT_SUCCESS(NtStatus)) 
          *TokenInformation = pTokenInfo;
        else
          ExFreePool (pTokenInfo);
      } // if (NULL != pTokenInfo)
      else
      {
        NtStatus = STATUS_NO_MEMORY;
      }
    } // if (STATUS_BUFFER_TOO_SMALL == NtStatus)
    ZwClose (hToken);
  } // if (NT_SUCCESS(NtStatus)) 
  
  return NtStatus;
} // SeQueryInformationToken
#endif // #if (VER_PRODUCTBUILD >= 2195)

ULONG 
KQuerySidFromToken (
   IN void*         pSid, 
   IN ULONG         dwSidLength,
   IN PACCESS_TOKEN pToken
   )
{
  kassert (NULL != pToken);
  kassert (PASSIVE_LEVEL == KeGetCurrentIrql());

  if (
      NULL == pToken ||
      PASSIVE_LEVEL != KeGetCurrentIrql()
     )
    return 0;

  ULONG       dwSidLengthReal = 0;
  PTOKEN_USER pTokenUser      = NULL;
  NTSTATUS    NtStatus;

  NtStatus = SeQueryInformationToken (pToken, TokenUser, reinterpret_cast <PVOID*> (&pTokenUser));
  if (NT_SUCCESS(NtStatus)) 
  {
    if (TRUE == RtlValidSid (pTokenUser->User.Sid))
    {
      dwSidLengthReal = RtlLengthSid (pTokenUser->User.Sid);
      if (0 != dwSidLengthReal && dwSidLengthReal <= dwSidLength && NULL != pSid)
      {
        RtlCopySid (dwSidLengthReal, pSid, pTokenUser->User.Sid);
      }
    }
    ExFreePool (pTokenUser);
  } // if (NT_SUCCESS(NtStatus)) 

  return dwSidLengthReal;
} // KQuerySidFromToken

NTSTATUS 
KQueryObjectName (
   IN  void* pObjectObject, 
   OUT PWSTR pwstrObjectName, 
   IN  ULONG nObjectNameNameSize
   )
{
  NTSTATUS                 NtStatus = STATUS_UNSUCCESSFUL;

  if (
      DISPATCH_LEVEL <= KeGetCurrentIrql() ||
      NULL == pObjectObject ||
      NULL == pwstrObjectName ||
      0 == nObjectNameNameSize
     )
    return NtStatus;
  
  POBJECT_NAME_INFORMATION pObjectNameInfo;
  ULONG                    pathLen;
  ULONG                    dwObjectNameLen = 0;
    
  __try
  {
    pwstrObjectName[0] = 0;  
    pObjectNameInfo = (POBJECT_NAME_INFORMATION)pwstrObjectName;
    pObjectNameInfo->Name.MaximumLength = (USHORT)(nObjectNameNameSize*sizeof(WCHAR) - sizeof(OBJECT_NAME_INFORMATION));

    NtStatus = ObQueryNameString (pObjectObject, pObjectNameInfo, pObjectNameInfo->Name.MaximumLength, &pathLen);
    if (!NT_SUCCESS(NtStatus))
    {
      DbgPrintMain (("KQueryObjectName (): ObQueryNameString() error => %08x\n", NtStatus));
      return NtStatus;
    }

    dwObjectNameLen = pObjectNameInfo->Name.Length;
    memmove (pwstrObjectName, pObjectNameInfo->Name.Buffer, dwObjectNameLen);
    pwstrObjectName[dwObjectNameLen/sizeof(WCHAR)] = 0;
  }
  __except(EXCEPTION_EXECUTE_HANDLER)
  {
    DbgPrint (("KQueryObjectName(): EXCEPTION into block ObQueryNameString()\n"));
    NtStatus = STATUS_UNSUCCESSFUL;
  }
  return NtStatus;
} // KQueryObjectName

std::wstring KQueryObjectName (void* pObject)
{
  std::wstring strObjectName;
  KQueryObjectName (pObject, strObjectName);
  return strObjectName;
} // KQueryObjectName

NTSTATUS KQueryObjectName (void* pObject, std::wstring& strDeviceName)
{
  NTSTATUS NtStatus = STATUS_UNSUCCESSFUL;
  
  if (NULL != pObject && DISPATCH_LEVEL > KeGetCurrentIrql())
  {
    POBJECT_NAME_INFORMATION pObjectNameInfo;
    int                      size = 128;
    ULONG                    pathLen;
    
    do
    {
      pObjectNameInfo = reinterpret_cast <POBJECT_NAME_INFORMATION> (new char[size]);
      if (NULL != pObjectNameInfo)
      {
        pObjectNameInfo->Name.MaximumLength = (USHORT)(size - sizeof(OBJECT_NAME_INFORMATION));
        NtStatus = ObQueryNameString (pObject, pObjectNameInfo, pObjectNameInfo->Name.MaximumLength, &pathLen);
        if (STATUS_SUCCESS == NtStatus)
        {
          strDeviceName.append (pObjectNameInfo->Name.Buffer, pObjectNameInfo->Name.Length / sizeof (WCHAR));
//DbgPrintMain (("\nkclass::queryDeviceName(%08x): %ws\n", pObject, strDeviceName.c_str ()));
        }  
        
        delete[] reinterpret_cast <char*> (pObjectNameInfo);
      }
      else
      {
        break;
      }
      size *= 2;
    }
    while (STATUS_INFO_LENGTH_MISMATCH == NtStatus);
  } // if (PASSIVE_LEVEL >= KeGetCurrentIrql())
  
  return NtStatus;
} // KQueryObjectName

size_t mem2mdlcpy (PMDL mdlDest, void* source, size_t numberOfBytes)
{
  kassert (NULL != mdlDest && NULL != source && 0 != numberOfBytes);
  if (NULL == mdlDest || NULL == source || 0 == numberOfBytes)
    return 0;
    
  size_t copyLength  = 0;
  char*  buf         = static_cast <char*> (source);
  do
  {
    size_t mdlLength = MmGetMdlByteCount (mdlDest);
#if (_WIN32_WINNT<0x0500)
    void* destBuffer = MmGetSystemAddressForMdl (mdlDest);
#else
    void* destBuffer = MmGetSystemAddressForMdlSafe (mdlDest, HighPagePriority);
#endif
    copyLength = (numberOfBytes > mdlLength) ? mdlLength : numberOfBytes;
    memcpy (destBuffer, buf, copyLength);
    numberOfBytes -= copyLength;
    buf += copyLength;
  }  
  while (NULL != (mdlDest = mdlDest->Next) && 0 != numberOfBytes);  
  
  return (buf - (static_cast <char*> (source)));
} // mem2mdlcpy

size_t mdl2memcpy (void* dest, PMDL mdlSource, size_t numberOfBytes)
{
  kassert (NULL != mdlSource && NULL != dest && 0 != numberOfBytes);
  if (NULL == mdlSource || NULL == dest || 0 == numberOfBytes)
    return 0;
    
  size_t copyLength  = 0;
  char*  buf         = static_cast <char*> (dest);
  do
  {
    size_t mdlLength = MmGetMdlByteCount (mdlSource);
#if (_WIN32_WINNT<0x0500)
    void* sourceBuffer = MmGetSystemAddressForMdl (mdlSource);
#else
    void* sourceBuffer = MmGetSystemAddressForMdlSafe (mdlSource, HighPagePriority);
#endif
    copyLength = (numberOfBytes > mdlLength) ? mdlLength : numberOfBytes;
    memcpy (buf, sourceBuffer, copyLength);
    numberOfBytes -= copyLength;
    buf += copyLength;
  }  
  while (NULL != (mdlSource = mdlSource->Next) && 0 != numberOfBytes);  
  
  return (buf - (static_cast <char*> (dest)));
} // mdl2memcpy

void* KGetObject (PCWSTR pwszName)
{
  PDEVICE_OBJECT pObject     = NULL;
  PFILE_OBJECT   pFileObject = NULL;
  NTSTATUS       NtStatus;

  if (NULL == pwszName || PASSIVE_LEVEL < KeGetCurrentIrql())
    return pObject;

  KFile file;

  if (STATUS_SUCCESS == (NtStatus = file.create (pwszName, NULL, FILE_READ_ATTRIBUTES, OBJ_CASE_INSENSITIVE, 0, 0, FILE_OPEN, FILE_SYNCHRONOUS_IO_NONALERT, NULL)))
  {
    if (STATUS_SUCCESS == (NtStatus = ObReferenceObjectByHandle (file.handle (), 0, /*reinterpret_cast<POBJECT_TYPE> (IoFileObjectType)*/NULL, KernelMode, reinterpret_cast<PVOID*> (&pFileObject), NULL)))
    {
      if (NULL != pFileObject)
      {
        pObject = IoGetBaseFileSystemDeviceObject (pFileObject);
DbgPrintMain(("IoGetBaseFileSystemDeviceObject () = %08x, pFileObject->DeviceObject = %08x\n", pObject, pFileObject->DeviceObject));
        if (NULL == pObject)
          pObject = pFileObject->DeviceObject;
DbgPrintMain(("pObject = %08x\n", pObject));        
      }  
      else
      {
DbgPrintMain(("ObReferenceObjectByHandle (%ws) - OK, pFileObject = %08x\n", pwszName, pFileObject));
      }
      ObDereferenceObject ((PVOID)pFileObject);
    } // if (STATUS_SUCCESS == ObReferenceObjectByHandle ())
    else
    {
DbgPrintMain(("ObReferenceObjectByHandle (%ws) - ERROR, %08x\n", pwszName, NtStatus));    
    }
    
    file.close ();
  } // if (STATUS_SUCCESS == file.Create (pwszName, NULL, FILE_READ_ATTRIBUTES))
  else
  {
DbgPrintMain(("file.Create (%ws) - ERROR, %08x\n", pwszName, NtStatus));  
  }

  return pObject;
} // KGetObject

std::wstring 
    KQuerySymLinkTargetName (
        const std::wstring& symLinkFullName,
        string_transform::type_t   transformType
    )
{
    std::wstring          targetName;

    if (PASSIVE_LEVEL < KeGetCurrentIrql())
        return targetName;

    UNICODE_STRING        SymLinkString;
    OBJECT_ATTRIBUTES     SymAttr;
    HANDLE                hSymLink;
    int                   buffer_size = 128;
    ptr_to_wchar_array    buffer (new wchar_t[buffer_size]);
    NTSTATUS              status;

    if (NULL == buffer.get ())
        return targetName;

    RtlInitUnicodeString (&SymLinkString, symLinkFullName.c_str ());
    InitializeObjectAttributes (&SymAttr, &SymLinkString, OBJ_CASE_INSENSITIVE, NULL, NULL);
  
    status = ZwOpenSymbolicLinkObject (&hSymLink, SYMBOLIC_LINK_QUERY, &SymAttr);
  
DbgPrintMain(("\nKQuerySymLinkTargetName (%ws) open symlink result = %08x\n", symLinkFullName.c_str (), status));  
  
    if (STATUS_SUCCESS == status)
    {
        SymLinkString.Buffer        = buffer.get ();
        SymLinkString.Length        = 0;
        SymLinkString.MaximumLength = buffer_size * sizeof (wchar_t);
        
        while (
                NULL != buffer.get ()
                && STATUS_BUFFER_TOO_SMALL == (status = ZwQuerySymbolicLinkObject (hSymLink, &SymLinkString, NULL))
              )
              
        {
            buffer_size *= 2;
            buffer      = ptr_to_wchar_array (new wchar_t[buffer_size]);

            SymLinkString.Buffer        = buffer.get ();
            SymLinkString.Length        = 0;
            SymLinkString.MaximumLength = buffer_size * sizeof (wchar_t);
        }

//DbgPrintMain(("\nKQuerySymLinkTargetName (%ws) query symlink result = %08x\n", symLinkFullName.c_str (), status));  
    
        if (STATUS_SUCCESS == status)
        {
            targetName.append (buffer.get (), SymLinkString.Length / sizeof (WCHAR));
            
            switch (transformType)
            {
                case string_transform::toupper:
                     std::transform (targetName.begin (), targetName.end (), targetName.begin (), toupper<std::wstring::value_type>);
                     break;
                case string_transform::tolower:
                     std::transform (targetName.begin (), targetName.end (), targetName.begin (), tolower<std::wstring::value_type>);
                     break;     
            }
        } // if (STATUS_SUCCESS == status)
        
        ZwClose (hSymLink);
    }

DbgPrintMain(("\nKQuerySymLinkTargetName (%ws) => %ws\n", symLinkFullName.c_str (), targetName.c_str ()));  
  
    return targetName;
} // KQuerySymLinkTargetName 

bool isalnum (int c)
{
    return 
        ('a' <= c && c <='z')
        || ('A' <= c && c <='Z')
        || ('0' <= c && c <='9');
} // isalnum

std::wstring& string2wstring (std::wstring& result, const std::string& source)
{
  std::string::const_iterator it (source.begin ());
  std::string::const_iterator end (source.end ());

  for (; it != end; ++it)
  {
    result.append (1, static_cast<wchar_t> (*it));
  }    

  return result;
} // string2wstring

std::string& wstring2string (std::string& result, const std::wstring& source)
{
  //result.assign(source.begin(), source.end());
  std::wstring::const_iterator it (source.begin ());
  std::wstring::const_iterator end (source.end ());

  for (; it != end; ++it)
  {
    result.append (1, static_cast<char> (*it));
  }
  
  return result;
} // wstring2string

typedef 
    std::list<std::wstring>  
        string_list_t;

size_t 
    QueryXxx (
        const std::wstring& rootDir, 
        string_list_t&      objectNameList, 
        const wchar_t*      type, 
        string_transform::type_t   transformType
    )
{
//DbgPrintMain((
//    "\nQueryXxx ():"
//    "\n   root = %ws"
//    "\n   type = %ws"
//    "\n", 
//    rootDir.c_str (),
//    type
//));

    if (true == rootDir.empty ())
        return 0;

    std::wstring            strPath         = rootDir;
    size_t                  initialSizeList = objectNameList.size ();
    UNICODE_STRING          dirString;
    OBJECT_ATTRIBUTES       dirAttr;
    NTSTATUS                NtStatus;
    HANDLE                  hDir;
    char                    buf[1024];
    POBJECT_NAMETYPE_INFO   pObjName        = (POBJECT_NAMETYPE_INFO) buf;
    ULONG                   objectIndex     = 0; 
    ULONG                   lengthReturned  = 0;
    ULONG                   index           = 0;
    BOOLEAN                 bFirst          = TRUE;
    bool                    bAddSlash;

    bAddSlash = (strPath.c_str () [strPath.size () - 1] != L'\\');
    RtlInitUnicodeString (&dirString, strPath.c_str ());
    InitializeObjectAttributes (&dirAttr, &dirString, OBJ_CASE_INSENSITIVE, NULL, NULL);
    NtStatus = ZwOpenDirectoryObject (&hDir, DIRECTORY_QUERY, &dirAttr);

//DbgPrintMain(("\nQueryXxx () open dir result = %08x\n", NtStatus));  
    
    if (STATUS_SUCCESS == NtStatus)
    {
        if (true == bAddSlash)
            strPath.append (L"\\");
            
        while (ZwQueryDirectoryObject (hDir, buf, sizeof (buf), ObjectArray, bFirst, &objectIndex, &lengthReturned) >= 0)
        {
            bFirst = FALSE;
            for (int i = 0; index < objectIndex; ++index, ++i)
            {
                if (!wcsncmp (pObjName[i].ObjectType.Buffer, L"Directory", pObjName[i].ObjectType.Length/sizeof(WCHAR)))
                {
                    QueryXxx (
                        strPath + std::wstring (pObjName[i].ObjectName.Buffer, pObjName[i].ObjectName.Length/sizeof(WCHAR)), 
                        objectNameList, 
                        type, 
                        transformType
                    );
                }
                else
                {
                    if (NULL == type || !wcsncmp (pObjName[i].ObjectType.Buffer, type, pObjName[i].ObjectType.Length/sizeof(WCHAR)))
                    {
                        std::wstring name = strPath + std::wstring (pObjName[i].ObjectName.Buffer, pObjName[i].ObjectName.Length/sizeof(WCHAR));
                        switch (transformType)
                        {
                            case string_transform::toupper:
                                 std::transform (name.begin (), name.end (), name.begin (), toupper<std::wstring::value_type>);
                                 break;
                            case string_transform::tolower:
                                 std::transform (name.begin (), name.end (), name.begin (), tolower<std::wstring::value_type>);
                                 break;     
                        }
                        objectNameList.push_back (name);
                    }  
                }
            }
        }

        ZwClose (hDir);
    } // if (STATUS_SUCCESS == NtStatus)

    return objectNameList.size () - initialSizeList;
} // QueryXxx

static const wchar_t* ObjectTypeName [] = 
{
    NULL,     
    L"Driver",     
    L"Device",
    L"SymbolicLink"
};

size_t 
    QueryXxx (
        const std::wstring& rootDir, 
        string_list_t&      objectNameList, 
        object_info::type_t type, 
        string_transform::type_t   transformType
    )
{
    return 
        QueryXxx (
            rootDir,
            objectNameList,
            ObjectTypeName [static_cast<int> (type)],
            transformType
        );
} // QueryXxx

size_t 
    get_volume_device_names (
        device_names_map_t& device_names, 
        bool scan_all_dos_dirs
    )
{
    size_t              map_length = device_names.size ();
    
    std::wstring        rootDir (L"\\Device\\Harddisk");
    wchar_t             number [16];
    string_list_t       deviceList;
    
    device_names_map_t  device_names_map_tmp;

    for (int ind = 0; ; ++ind)
    {
        swprintf (number, L"%u", ind);
        deviceList.clear ();
        size_t result = QueryXxx (rootDir + std::wstring (number), deviceList, object_info::symbolic_link, string_transform::tolower);
        if (0 != result)
        {
            for (string_list_t::iterator i = deviceList.begin (); i != deviceList.end (); ++i)
            {
                if (std::wstring::npos == (*i).find (L"\\partition0"))
                {
                    std::wstring targetName = KQuerySymLinkTargetName ((*i), string_transform::tolower);
                    
                    if (true == scan_all_dos_dirs)
                        device_names_map_tmp [(*i)] = targetName;
                    device_names_map_tmp [targetName] = (*i);
                }  
            }
        }
        else
        {
            break;
        }
    }   

    std::wstring        dos2kRootDir (L"\\GLOBAL??");
    //wstring             dosNtRootDir (L"\\??");
    string_list_t       dosDeviceList;

    QueryXxx (dos2kRootDir, dosDeviceList, object_info::symbolic_link, string_transform::tolower);
    //ntobj::QueryXxx (wstring (dosNtRootDir), dosDeviceList, ntobj::SymbolicLink);
//DbgPrintMain(("\nget_volume_device_names () dos device count = %u\n", dosDeviceList.size ()));
    if (0 < dosDeviceList.size ())
    {
        for (int ind = 'a'; ind <= 'z'; ++ind)
        {
            swprintf (number, L"%c:", ind);
//DbgPrintMain(("\nget_volume_device_names () number = %ws\n", number));
            for (string_list_t::iterator i = dosDeviceList.begin (); i != dosDeviceList.end (); ++i)
            {
//DbgPrintMain(("\nget_volume_device_names () dos dev = %ws\n", (*i).c_str ()));

                //if (std::wstring::npos != (*i).find (number) || std::wstring::npos != (*i).find (_wcsupr (number))) 
                if (std::wstring::npos != (*i).find (number))
                {
                    std::wstring targetName = KQuerySymLinkTargetName ((*i), string_transform::tolower);

                    if (std::wstring::npos != (*i).find (L"\\global??\\"))
                    {
                        //wprintf (L"\n%s => %s", (*i).c_str () + (sizeof (L"\\global??\\") - sizeof (wchar_t)) / sizeof (wchar_t), targetName.c_str ());
                        std::wstring dos_name_short ((*i).c_str () + (sizeof (L"\\global??\\") - sizeof (wchar_t)) / sizeof (wchar_t));
                        
                        if (true == scan_all_dos_dirs)
                        {
                            device_names [targetName] = dos_name_short;
                            device_names [dos_name_short] = dos_name_short;
                        }
                        
                        if (device_names_map_tmp.find (targetName) != device_names_map_tmp.end ())
                            device_names [device_names_map_tmp [targetName]] = dos_name_short;
                    }    
                    else
                    {
                        //wprintf (L"\n%s => %s", (*i).c_str (), targetName.c_str ());
                        std::wstring& dos_name_short = (*i);
                        
                        if (true == scan_all_dos_dirs)
                        {
                            device_names [targetName] = dos_name_short;
                            device_names [dos_name_short] = dos_name_short;
                        }    
                        
                        if (device_names_map_tmp.find (targetName) != device_names_map_tmp.end ())
                            device_names [device_names_map_tmp [targetName]] = dos_name_short;
                    }    
                }  
            }
        }
    }
    
    return device_names.size () - map_length;
} // get_volume_device_names

} // namespace kclass {

