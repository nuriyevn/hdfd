
//#define WIN32_NO_STATUS
//#include <windows.h>
//#undef WIN32_NO_STATUS

//#undef PSLIST_ENTRY
//#define PSLIST_ENTRY ::PSINGLE_LIST_ENTRY

extern "C" {

#pragma warning (push)
#pragma warning (disable:4103)
#pragma pack (push)

#include <ntddk.h>

#pragma pack (pop)
#pragma warning (pop)
}

namespace NT {

extern "C" {

//#pragma warning(disable: 4005)  // macro redefinition
//#include <ntddk.h>
//#pragma warning(default: 4005)

typedef struct _OBJECT_NAMETYPE_INFO 
{               
  UNICODE_STRING ObjectName;
  UNICODE_STRING ObjectType;
} OBJECT_NAMETYPE_INFO, *POBJECT_NAMETYPE_INFO;   

typedef enum _DIRECTORYINFOCLASS 
{
  ObjectArray,
  ObjectByOne
} DIRECTORYINFOCLASS, *PDIRECTORYINFOCLASS;
    
NTSYSAPI
NTSTATUS 
NTAPI
NtOpenDirectoryObject (
  PHANDLE DirectoryHandle, 
  ACCESS_MASK DesiredAccess, 
  POBJECT_ATTRIBUTES ObjectAttributes
  );

NTSYSAPI
NTSTATUS 
NTAPI
NtQueryDirectoryObject (
  HANDLE DirectoryObjectHandle, 
  PVOID ObjectInfoBuffer, 
  ULONG ObjectInfoBufferLength, 
  DIRECTORYINFOCLASS DirectoryInformationClass, 
  BOOLEAN First, 
  PULONG ObjectIndex, 
  PULONG LengthReturned
  );

NTSYSAPI
NTSTATUS
NTAPI
NtOpenSymbolicLinkObject(
    OUT PHANDLE LinkHandle,
    IN ACCESS_MASK DesiredAccess,
    IN POBJECT_ATTRIBUTES ObjectAttributes
    );

NTSYSAPI
NTSTATUS
NTAPI
NtQuerySymbolicLinkObject(
    IN HANDLE LinkHandle,
    IN OUT PUNICODE_STRING LinkTarget,
    OUT PULONG ReturnedLength OPTIONAL
    );

} // extern "C" {

} //namespace NT {

#pragma comment(lib, "ntdll.lib")

#include "queryobjectstree.h"

#include <algorithm>

using namespace std;

namespace ntobj {

using namespace NT;

size_t QueryXxx (const wstring& rootDir, StringList& objectNameList, const ObjectTypeIndex typeIndex, TransformType transformType)
{
  return QueryXxx (rootDir, objectNameList, ObjectType[static_cast <int> (typeIndex)], transformType);
} // QueryXxx

size_t QueryXxx (const wstring& rootDir, StringList& objectNameList, const wchar_t* type, TransformType transformType)
{
  if (true == rootDir.empty ())
    return 0;
    
  wstring               strPath        = rootDir;
  size_t                initialSizeList = objectNameList.size ();
  /*NT::*/UNICODE_STRING    dirString;
  /*NT::*/OBJECT_ATTRIBUTES dirAttr;
  /*NT::*/NTSTATUS          NtStatus;
  /*NT::*/HANDLE            hDir;
  char                  buf[1024];
  NT::POBJECT_NAMETYPE_INFO pObjName   = (NT::POBJECT_NAMETYPE_INFO) buf;
  /*NT::*/ULONG             objectIndex    = 0; 
  /*NT::*/ULONG             lengthReturned = 0;
  /*NT::*/ULONG             index          = 0;
  /*NT::*/BOOLEAN           bFirst         = TRUE;
  bool                  bAddSlash;
  
  bAddSlash = (strPath.c_str () [strPath.size () - 1] != L'\\');
  /*NT::*/RtlInitUnicodeString (&dirString, strPath.c_str ());
  InitializeObjectAttributes (&dirAttr, &dirString, OBJ_CASE_INSENSITIVE, NULL, NULL);
  NtStatus = NT::NtOpenDirectoryObject (&hDir, DIRECTORY_QUERY, &dirAttr);
  if (STATUS_SUCCESS == NtStatus)
  {
    if (true == bAddSlash)
      strPath.append (L"\\");
    while (NT::NtQueryDirectoryObject (hDir, buf, sizeof (buf), NT::ObjectArray, bFirst, &objectIndex, &lengthReturned) >= 0)
    {
      bFirst = FALSE;
      for (int i=0; index<objectIndex; ++index, ++i)
      {
        if (!wcsncmp (pObjName[i].ObjectType.Buffer, L"Directory", pObjName[i].ObjectType.Length/sizeof(/*NT::*/WCHAR)))
        {
          QueryXxx (strPath + wstring (pObjName[i].ObjectName.Buffer, pObjName[i].ObjectName.Length/sizeof(/*NT::*/WCHAR)), objectNameList, type);
        }
        else
        {
          if (NULL == type || !wcsncmp (pObjName[i].ObjectType.Buffer, type, pObjName[i].ObjectType.Length/sizeof(/*NT::*/WCHAR)))
          {
            wstring name = strPath + wstring (pObjName[i].ObjectName.Buffer, pObjName[i].ObjectName.Length/sizeof(/*NT::*/WCHAR));
            switch (transformType)
            {
              case Toupper:
                   transform (name.begin (), name.end (), name.begin (), toupper);
                   break;
              case Tolower:
                   transform (name.begin (), name.end (), name.begin (), tolower);
                   break;     
            }
            objectNameList.push_back (name);
          }  
        }
      }
    }
    
    /*NT::*/ZwClose (hDir);
  } // if (STATUS_SUCCESS == NtStatus)
  
  return objectNameList.size () - initialSizeList;
} // QueryXxx

wstring QuerySymLinkTarget (const wstring& symLinkFullName, TransformType transformType)
{
  wstring                   targetName;
  /*NT::*/ULONG                 dwSizeSymLinkObj = 0;
  /*NT::*/UNICODE_STRING        SymLinkString;
  /*NT::*/OBJECT_ATTRIBUTES     SymAttr;
  /*NT::*/HANDLE                hSymLink;
  /*NT::*/WCHAR                 buffer [1024];
  
  /*NT::*/RtlInitUnicodeString (&SymLinkString, symLinkFullName.c_str ());
  InitializeObjectAttributes (&SymAttr, &SymLinkString, OBJ_CASE_INSENSITIVE, NULL, NULL);
  if (STATUS_SUCCESS == NT::NtOpenSymbolicLinkObject (&hSymLink, SYMBOLIC_LINK_QUERY, &SymAttr))
  {
    SymLinkString.Buffer = buffer;
    SymLinkString.Length = 0;
    SymLinkString.MaximumLength = sizeof (buffer);

    if (STATUS_SUCCESS == NT::NtQuerySymbolicLinkObject (hSymLink, &SymLinkString, &dwSizeSymLinkObj))
    {
      targetName.append (buffer, SymLinkString.Length / sizeof (/*NT::*/WCHAR));
      switch (transformType)
      {
        case Toupper:
             transform (targetName.begin (), targetName.end (), targetName.begin (), toupper);
             break;
        case Tolower:
             transform (targetName.begin (), targetName.end (), targetName.begin (), tolower);
             break;     
      }
    }
    /*NT::*/ZwClose (hSymLink);
  }
  
  return targetName;
} // QuerySymLinkTarget

} // namespace ntobj


