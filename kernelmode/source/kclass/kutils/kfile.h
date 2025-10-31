//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kfile.h
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:15:03 2004
//  
// Revision History:
//  
////

#ifndef _KERNEL_MODE_FILE_
 #define _KERNEL_MODE_FILE_

#include "../kbase.h"
#include "../ksyncobjects/kmutex.h"

namespace kclass {

class KFile;
//******************************************************************//

class KFile 
{
  public:
            KFile();
   virtual ~KFile();

  public:
   NTSTATUS create(PCWSTR pwszName, PSECURITY_DESCRIPTOR pSec, ACCESS_MASK Access, 
                   ULONG ObjFlags = OBJ_CASE_INSENSITIVE, 
                   ULONG FileFlags = FILE_ATTRIBUTE_NORMAL, 
                   ULONG ShareDisposition = FILE_SHARE_READ, 
                   ULONG CreateDisposition = FILE_OPEN_IF, 
                   ULONG Options = FILE_SYNCHRONOUS_IO_NONALERT, 
                   PLARGE_INTEGER pInitialAlloc = NULL);
   NTSTATUS close();

   NTSTATUS read(PVOID pData, ULONG nSize, PULONG pnRead, PLARGE_INTEGER pOffset = NULL);
   NTSTATUS write(PVOID pData, ULONG nSize, PULONG pnWritten, PLARGE_INTEGER pOffset = NULL);
   
   NTSTATUS query(PFILE_BASIC_INFORMATION pBasicInfo);
   NTSTATUS query(PFILE_STANDARD_INFORMATION pStdInfo);
   NTSTATUS query(PFILE_POSITION_INFORMATION pPosInfo);

   NTSTATUS query(PFILE_ALIGNMENT_INFORMATION pAlignInfo);

   NTSTATUS seek(LARGE_INTEGER ByteOffset);
   NTSTATUS setAttributes(PFILE_BASIC_INFORMATION pBasicInfo);
   NTSTATUS markForDeletion();
   NTSTATUS setEOF(LARGE_INTEGER ByteOffset);

   HANDLE   handle () { return m_hFile; }

//   NTSTATUS GetStatus();

   operator HANDLE () { return m_hFile; }

  private:
   KFile(const KFile&);
   KFile& operator=(const KFile& /*right*/) { return *this; };


  protected:
   IO_STATUS_BLOCK m_IoStatus;
   HANDLE          m_hFile;
   KMutex          m_SynchObject;
};

}; //namespace kclass {

#endif //_KERNEL_MODE_FILE_



