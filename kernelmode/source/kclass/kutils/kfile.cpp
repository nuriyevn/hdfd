//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kfile.cpp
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

#include "kfile.h"
#include "../ksyncobjects/klocker.h"

using namespace kclass;

KFile::KFile()
     : m_hFile (NULL)
{

} // KFile

KFile::~KFile()
{
  close();
} // ~KFile

/*!
    открывает или создает файл.

    \param pwszName          - указатель на имя файла в WCHAR-ах (строка заканчивающаяся 0).
    \param pSec              - указатель на SECURITY_DESCRIPTOR для OBJECT_ATTRIBUTES.
    \param Access            - ACCESS_MASK.
    \param ObjFlags          - флаги для OBJECT_ATTRIBUTES.
    \param FileFlags         - аттрибуты файла.
    \param ShareDisposition  - тип совместного доступа к файлу.
    \param CreateDisposition - тип создания/открытия файла.
    \param Options           - различные опции создания/открытия файла.
    \param pInitialAlloc     - указатель на размер файла.
    
    \return NTSTATUS.
*/
NTSTATUS KFile::create (PCWSTR pwszName, PSECURITY_DESCRIPTOR pSec, ACCESS_MASK Access, ULONG ObjFlags, ULONG FileFlags, ULONG ShareDisposition, ULONG CreateDisposition, ULONG Options, PLARGE_INTEGER pInitialAlloc)
{
  KLocker locker(&m_SynchObject);

  if (pwszName == NULL || KeGetCurrentIrql() != PASSIVE_LEVEL)
    return STATUS_UNSUCCESSFUL;

  close();

  OBJECT_ATTRIBUTES oa;
  UNICODE_STRING    uniFileName;

  RtlInitUnicodeString(&uniFileName, pwszName);
  InitializeObjectAttributes(&oa, &uniFileName, ObjFlags, NULL, pSec);

  NTSTATUS NtStatus = ZwCreateFile(&m_hFile, Access, &oa,
                                   &m_IoStatus, pInitialAlloc,
                                   FileFlags, ShareDisposition,
                                   CreateDisposition, Options,
                                   NULL, NULL);

  return NtStatus;
} // Create

/*!
    закрывает ранее открытый файл.

    \return NTSTATUS.
*/
NTSTATUS KFile::close ()
{
  KLocker locker(&m_SynchObject);

  NTSTATUS NtStatus = STATUS_SUCCESS;

  if (m_hFile != NULL)
  {
    if (KeGetCurrentIrql() != PASSIVE_LEVEL)
      return STATUS_UNSUCCESSFUL;
       
    NtStatus = ZwClose(m_hFile);
    m_hFile = NULL;
  }

  return NtStatus;
} // Close

/*!
    производит чтение из файла.

    \param pData   - указатель на буфер куда будут прочитаны данные.
    \param nSize   - количество запрашиваемых данных в байтах.
    \param pnRead  - указатель на переменную принимающую количество реально прочитанных
                     байт.
    \param pOffset - указатель на переменную содержащую смещение от начала файла начиная
                     с которого необходимо производить чтение.
    \return NTSTATUS.
*/
NTSTATUS KFile::read(PVOID pData, ULONG nSize, PULONG pnRead, PLARGE_INTEGER pOffset)
{
  KLocker locker(&m_SynchObject);

  if (m_hFile == NULL || KeGetCurrentIrql() != PASSIVE_LEVEL)
    return STATUS_UNSUCCESSFUL;

  NTSTATUS NtStatus;

  if (pnRead != NULL)
    *pnRead = 0;

  NtStatus = ZwReadFile(m_hFile, NULL, NULL, NULL, &m_IoStatus, pData, nSize, pOffset, NULL);

  if (NtStatus == STATUS_SUCCESS)
    *pnRead = (ULONG) m_IoStatus.Information;
            
  return NtStatus;
}

/*!
    производит запись в файл.

    \param pData     - указатель на данные для записи.
    \param nSize     - количество данных в байтах.
    \param pnWritten - указатель на переменную принимающую количество реально записанных
                       байт.
    \param pOffset   - указатель на переменную содержащую смещение от начала файла начиная
                       с которого необходимо производить запись.
    
    \return NTSTATUS.
*/
NTSTATUS KFile::write(PVOID pData, ULONG nSize, PULONG pnWritten, PLARGE_INTEGER pOffset)
{
  KLocker locker(&m_SynchObject);

  if (m_hFile == NULL || KeGetCurrentIrql() != PASSIVE_LEVEL)
    return STATUS_UNSUCCESSFUL;

  NTSTATUS NtStatus;

  if (pnWritten != NULL)
    *pnWritten = 0;

  NtStatus = ZwWriteFile(m_hFile, NULL, NULL, NULL, &m_IoStatus, pData, nSize, pOffset, NULL);

  if (NtStatus == STATUS_SUCCESS)
    *pnWritten = (ULONG) m_IoStatus.Information;

  return NtStatus;
}

/*!
    возвращает информацию о файле.

    pBasicInfo - указатель на структуру принимающую запрашиваемую информацию
                 о файле.
    \return NTSTATUS.
*/
NTSTATUS KFile::query(PFILE_BASIC_INFORMATION pBasicInfo)
{
  KLocker locker(&m_SynchObject);

  if (
      m_hFile == NULL ||
      pBasicInfo == NULL ||
      KeGetCurrentIrql() != PASSIVE_LEVEL
     )
    return STATUS_UNSUCCESSFUL;

  return ZwQueryInformationFile(m_hFile, &m_IoStatus, pBasicInfo, sizeof(FILE_BASIC_INFORMATION), FileBasicInformation);
}

/*!
    возвращает информацию о файле.

    \param pStdInfo - указатель на структуру принимающую запрашиваемую информацию
                      о файле.
    \return NTSTATUS.
*/
NTSTATUS KFile::query(PFILE_STANDARD_INFORMATION pStdInfo)
{
  KLocker locker(&m_SynchObject);

  if (
      m_hFile == NULL ||
      pStdInfo == NULL ||
      KeGetCurrentIrql() != PASSIVE_LEVEL
     )
    return STATUS_UNSUCCESSFUL;

  return ZwQueryInformationFile(m_hFile, &m_IoStatus, pStdInfo, sizeof(FILE_STANDARD_INFORMATION), FileStandardInformation);
}

/*!
    возвращает информацию о файле.

    \param pPosInfo - указатель на структуру принимающую запрашиваемую информацию
                      о файле.
    \return NTSTATUS.
*/
NTSTATUS KFile::query(PFILE_POSITION_INFORMATION pPosInfo)
{
  KLocker locker(&m_SynchObject);

  if (
      m_hFile == NULL ||
      pPosInfo == NULL ||
      KeGetCurrentIrql() != PASSIVE_LEVEL
     )
    return STATUS_UNSUCCESSFUL;

  return ZwQueryInformationFile(m_hFile, &m_IoStatus, pPosInfo, sizeof(FILE_POSITION_INFORMATION), FilePositionInformation);
}


/*!
    возвращает информацию о файле.

    \param pAlignInfo - указатель на структуру принимающую запрашиваемую информацию
                        о файле.
    \return NTSTATUS.
*/
NTSTATUS KFile::query(PFILE_ALIGNMENT_INFORMATION pAlignInfo)
{
  KLocker locker(&m_SynchObject);

  if (
      m_hFile == NULL ||
      pAlignInfo == NULL ||
      KeGetCurrentIrql() != PASSIVE_LEVEL
     )
    return STATUS_UNSUCCESSFUL;

  return ZwQueryInformationFile(m_hFile, &m_IoStatus, pAlignInfo, sizeof(FILE_ALIGNMENT_INFORMATION), FileAlignmentInformation);
}

/*!
    устанавливает текущее смещение внутри файла от его начала.

    \param ByteOffset - новое смещение в байтах внутри файла.
   
    \return NTSTATUS.
*/
NTSTATUS KFile::seek(LARGE_INTEGER ByteOffset)
{
  KLocker locker(&m_SynchObject);

  if (
      m_hFile == NULL ||
      KeGetCurrentIrql() != PASSIVE_LEVEL
     )
    return STATUS_UNSUCCESSFUL;

  FILE_POSITION_INFORMATION fpi;

  fpi.CurrentByteOffset = ByteOffset;

  return ZwSetInformationFile(m_hFile, &m_IoStatus, &fpi, sizeof(FILE_POSITION_INFORMATION), FilePositionInformation);
}

/*!
    устанавливает новые атрибуты файла.

    \param pBasicInfo - указатель на структуру содержащую новые атрибуты файла.
   
    \return NTSTATUS.
*/
NTSTATUS KFile::setAttributes(PFILE_BASIC_INFORMATION pBasicInfo)
{
  KLocker locker(&m_SynchObject);

  if (
      m_hFile == NULL ||
      pBasicInfo == NULL ||
      KeGetCurrentIrql() != PASSIVE_LEVEL
     )
    return STATUS_UNSUCCESSFUL;

  return ZwSetInformationFile(m_hFile, &m_IoStatus, pBasicInfo, sizeof(FILE_BASIC_INFORMATION), FileBasicInformation);
}

/*!
    помечает файл как готовый для удаления; после закрытия последнего
    открытого описателя на этот файл, он будет удален.

    \return NTSTATUS.
*/
NTSTATUS KFile::markForDeletion()
{
  KLocker locker(&m_SynchObject);

  if (
      m_hFile == NULL ||
      KeGetCurrentIrql() != PASSIVE_LEVEL
     )
    return STATUS_UNSUCCESSFUL;

  FILE_DISPOSITION_INFORMATION fdi;

  fdi.DeleteFile = TRUE;

  return ZwSetInformationFile(m_hFile, &m_IoStatus, &fdi, sizeof(FILE_DISPOSITION_INFORMATION), FileDispositionInformation);
}

/*!
    устанавливает конец файла.

    \param ByteOffset - смещение в байтах от начала файла.

    \return NTSTATUS.
*/
NTSTATUS KFile::setEOF(LARGE_INTEGER ByteOffset)
{
  KLocker locker(&m_SynchObject);

  if (
      m_hFile == NULL ||
      KeGetCurrentIrql() != PASSIVE_LEVEL
     )
    return STATUS_UNSUCCESSFUL;

  FILE_END_OF_FILE_INFORMATION feofi;

  feofi.EndOfFile = ByteOffset;

  return ZwSetInformationFile(m_hFile, &m_IoStatus, &feofi, sizeof(FILE_END_OF_FILE_INFORMATION), FileEndOfFileInformation);
}




