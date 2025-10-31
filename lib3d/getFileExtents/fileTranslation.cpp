///////////////////////////////////////////////////////////////////////////////
//
//	(C) Copyright 2003 Hollis Technology Solutions
//	All Rights Reserved
//
//	Hollis Technology Solutions
//	94 Dow Road
//	Hollis, NH 03049
//	info@hollistech.com
//
//! @file
//
///////////////////////////////////////////////////////////////////////////////
#include "stdafx.h"
#include "fileTranslation.h"

//
// internal data structures
//

typedef struct {
    VOLUME_DISK_EXTENTS volExtents;
    DISK_EXTENT extent;
} MIRRORED_DISK_EXTENT;

enum SupportedFileSystems {
    FAT32,
    NTFS,
    FAT
};

typedef struct {
    HANDLE fileHandle;
    HANDLE hVolume;
    MIRRORED_DISK_EXTENT volumeExtents;
    NTFS_VOLUME_DATA_BUFFER volumeData;
    LONGLONG volStartSector;
    STARTING_VCN_INPUT_BUFFER inputVcn;
    RETRIEVAL_POINTERS_BUFFER rpBuf;
    BOOLEAN verify;
    SupportedFileSystems fileSystemType;
    DWORD rootStart;
    DWORD clusterStart;
} TRANSLATION_RECORD;

//
// FAT32 clusters do not start relative to volume
// sector zero, so we have to grovel through the
// FAT32 ondisk metadata to figure out where they
// really start.
//

//
// template for creating aligned data structures
// for unaligned arrays of bytes.
//
template <typename T> struct UNPACK_TYPE {
    union {
        UCHAR byteArray[sizeof(T)];
        T     alignedType;
    };
};
//
// macro to instantiate an instance of an UNPACK_TYPE
// type and use it to copy from an unaligned array of bytes
// to an aligned integral type
//
#define COPY_OP(U_T, DST, SRC) \
    U_T * ucD = reinterpret_cast<U_T *>(DST);               \
    const U_T * ucS = reinterpret_cast<const U_T *>(SRC);   \
    *ucD = *ucS;
//
// template function to perform a copy from an unaligned array of
// bytes into an integral type.
//
template <typename T> void unalignedCopy(T * Dst, const UCHAR* Src)
{
    COPY_OP(UNPACK_TYPE<T>, Dst, Src);
}
//
// This is the on disk layout of the FAT32 BPB. You can find
// many versions of it defined on the web. I think this one is
// correct. Too bad there doesn't appear to be a spec for this.
//
struct OndiskFat32Bpb {
    UCHAR   BytesPerSector[2];
    UCHAR   SectorsPerCluster[1]; 
    UCHAR   ReservedSectors[2]; 
    UCHAR   NumberOfFats[1];
    UCHAR   RootEntries[2];
    UCHAR   NumberOfSectors[2];
    UCHAR   MediaDescriptor[1];
    UCHAR   SectorsPerFat[2];
    UCHAR   SectorsPerTrack[2]; 
    UCHAR   HeadsPerCylinder[2];
    UCHAR   HiddenSectors[4];
    UCHAR   BigNumberOfSectors[4];
    UCHAR   BigSectorsPerFat[4];
    UCHAR   ExtFlags[2];
    UCHAR   FsVersion[2];
    UCHAR   RootDirectoryStart[4];
    UCHAR   FsInfoSector[2];
    UCHAR   BackupBootSector[2];
    UCHAR   Reserved[12];                
};
//
// this is a processor friendly version of the FAT32 BPB
//
struct Fat32Bpb {
    USHORT  BytesPerSector;
    UCHAR   SectorsPerCluster; 
    USHORT  ReservedSectors; 
    UCHAR   NumberOfFats;
    USHORT  RootEntries;
    USHORT  NumberOfSectors;
    UCHAR   MediaDescriptor;
    USHORT  SectorsPerFat;
    USHORT  SectorsPerTrack; 
    USHORT  HeadsPerCylinder;
    ULONG   HiddenSectors;
    ULONG   BigNumberOfSectors;
    ULONG   BigSectorsPerFat;
    USHORT  ExtFlags;
    USHORT  FsVersion;
    ULONG   RootDirectoryStart;
    USHORT  FsInfoSector;
    USHORT  BackupBootSector;
    //
    // copy constructor from ondisk format to in-memory format
    //
    Fat32Bpb(const OndiskFat32Bpb& rhs)
    {
        unalignedCopy( &BytesPerSector,     rhs.BytesPerSector );
        unalignedCopy( &SectorsPerCluster,  rhs.SectorsPerCluster );
        unalignedCopy( &ReservedSectors,    rhs.ReservedSectors );
        unalignedCopy( &NumberOfFats,       rhs.NumberOfFats );
        unalignedCopy( &RootEntries,        rhs.RootEntries);
        unalignedCopy( &NumberOfSectors,    rhs.NumberOfSectors);
        unalignedCopy( &MediaDescriptor,    rhs.MediaDescriptor);
        unalignedCopy( &SectorsPerFat,      rhs.SectorsPerFat);
        unalignedCopy( &SectorsPerTrack,    rhs.SectorsPerTrack);
        unalignedCopy( &HeadsPerCylinder,   rhs.HeadsPerCylinder);
        unalignedCopy( &HiddenSectors,      rhs.HiddenSectors);
        unalignedCopy( &BigNumberOfSectors, rhs.BigNumberOfSectors);
        unalignedCopy( &BigSectorsPerFat,   rhs.BigSectorsPerFat);
        unalignedCopy( &ExtFlags,           rhs.ExtFlags);
        unalignedCopy( &FsVersion,          rhs.FsVersion);
        unalignedCopy( &RootDirectoryStart, rhs.RootDirectoryStart);
        unalignedCopy( &FsInfoSector,       rhs.FsInfoSector);
        unalignedCopy( &BackupBootSector,   rhs.BackupBootSector);
    }
};
//
// this provides a sector sized object
// for reading the boot sector off of the volume,
// and getting access to the OndiskFat32Bpb.
//
struct FAT32_BOOT_SECTOR {
    union {
        UCHAR sector[512];
        struct {
            UCHAR reserved[11];
            OndiskFat32Bpb ondiskBpb;
        } bpb;
    };
};


struct FAT_PACKED_BIOS_PARAMETER_BLOCK {
    UCHAR  BytesPerSector[2];                       // offset = 0x000  0
    UCHAR  SectorsPerCluster[1];                    // offset = 0x002  2
    UCHAR  ReservedSectors[2];                      // offset = 0x003  3
    UCHAR  Fats[1];                                 // offset = 0x005  5
    UCHAR  RootEntries[2];                          // offset = 0x006  6
    UCHAR  Sectors[2];                              // offset = 0x008  8
    UCHAR  Media[1];                                // offset = 0x00A 10
    UCHAR  SectorsPerFat[2];                        // offset = 0x00B 11
    UCHAR  SectorsPerTrack[2];                      // offset = 0x00D 13
    UCHAR  Heads[2];                                // offset = 0x00F 15
    UCHAR  HiddenSectors[4];                        // offset = 0x011 17
    UCHAR  LargeSectors[4];                         // offset = 0x015 21
};                                                  // sizeof = 0x019 25

struct FAT_BIOS_PARAMETER_BLOCK {
    USHORT BytesPerSector;
    UCHAR  SectorsPerCluster;
    USHORT ReservedSectors;
    UCHAR  NumberOfFats;
    USHORT RootEntries;
    USHORT NumberOfSectors;
    UCHAR  MediaDescriptor;
    USHORT SectorsPerFat;
    USHORT SectorsPerTrack;
    USHORT HeadsPerCylinder;
    ULONG  HiddenSectors;
    ULONG  BigNumberOfSectors;
    
    FAT_BIOS_PARAMETER_BLOCK(const FAT_PACKED_BIOS_PARAMETER_BLOCK& rhs)
    {
        unalignedCopy( &BytesPerSector,     rhs.BytesPerSector );
        unalignedCopy( &SectorsPerCluster,  rhs.SectorsPerCluster );
        unalignedCopy( &ReservedSectors,    rhs.ReservedSectors );
        unalignedCopy( &NumberOfFats,       rhs.Fats );
        unalignedCopy( &RootEntries,        rhs.RootEntries);
        unalignedCopy( &NumberOfSectors,    rhs.Sectors);
        unalignedCopy( &MediaDescriptor,    rhs.Media);
        unalignedCopy( &SectorsPerFat,      rhs.SectorsPerFat);
        unalignedCopy( &SectorsPerTrack,    rhs.SectorsPerTrack);
        unalignedCopy( &HeadsPerCylinder,   rhs.Heads);
        unalignedCopy( &HiddenSectors,      rhs.HiddenSectors);
        unalignedCopy( &BigNumberOfSectors, rhs.LargeSectors);
    }
};

struct FAT_BOOT_SECTOR {
    union {
        UCHAR sector[512];
        struct {
            UCHAR reserved[11];
            FAT_PACKED_BIOS_PARAMETER_BLOCK ondiskBpb;
        } bpb;
    };
};

typedef void (*IterateAction)(LONGLONG vcn, 
                              LONGLONG lcn, 
                              LONGLONG clusters);

//
// internal function headers
//

//
// compute the FAT32 cluster offset
//
BOOL getFat32Offsets(
        TRANSLATION_RECORD * translation,
        HANDLE hVolume);

BOOL getFatOffsets(
        TRANSLATION_RECORD * translation,
        HANDLE hVolume);

//
// this reads one cluster of data from both 
// the file, using the file offset, and the physical disk, using
// the startSector, and compares them.
//
// validateTranslation returns true if the first clusters of the 
// disk and the file are identical, otherwise it returns false.
//
BOOL validateTranslation(
    TRANSLATION_RECORD * translation, 
    LONGLONG& fileOffset, 
    LONGLONG& startSector);
//
// a test interface to iterate across all VCN->LCN mappings
//
BOOL iterateAllClusters(
        HANDLE fileHandle, 
        IterateAction callback);

//
// implementation
//

///
/// call initFileTranslation once before calling any other translation functions
/// returns a translation token which must be used for all calls to the other
/// apis.
///
PVOID initFileTranslation(char * filename,
                          BOOL verify)
{
    TRANSLATION_RECORD * record = NULL; 
    BOOL result = true;

    do {

        record = new TRANSLATION_RECORD;
        if (!record) {
            result = false;
            break;
        }

        record->verify = verify;
        record->fileHandle = INVALID_HANDLE_VALUE;
        
        DWORD Attributes = GetFileAttributes(filename);
        
        if  (Attributes == INVALID_FILE_ATTRIBUTES) {
            result = false;
            break;
        }
        
        if (Attributes & (FILE_ATTRIBUTE_COMPRESSED|FILE_ATTRIBUTE_ENCRYPTED)) {
            SetLastError(ERROR_INVALID_PARAMETER);
            result = false;
            break;
        }
        
        record->fileHandle = CreateFile(filename,
            verify ? GENERIC_READ : FILE_READ_ATTRIBUTES,
            FILE_SHARE_READ|FILE_SHARE_WRITE,
            0,
            OPEN_EXISTING,
            FILE_FLAG_NO_BUFFERING, // use FILE_FLAG_NO_BUFFERING
            0);
        
        if (record->fileHandle == INVALID_HANDLE_VALUE) {
            result = false;
            break;
        }
        //
        // get volume information
        //
        char volumeName[MAX_PATH];        
        result = GetVolumePathName(filename, volumeName, sizeof(volumeName));
        
        if (!result) {
            break;
        }
        //
        // use the crappy-ass win32 GetDiskFreeSpace to query the volume information
        //
        DWORD SectorsPerCluster;
        DWORD NumberOfFreeClusters;
        DWORD TotalNumberOfClusters;
        result = GetDiskFreeSpace(volumeName, 
                    &SectorsPerCluster,
                    &record->volumeData.BytesPerSector,
                    &NumberOfFreeClusters,
                    &TotalNumberOfClusters);

        if (!result) {
            break;
        }
        record->volumeData.BytesPerCluster = record->volumeData.BytesPerSector * SectorsPerCluster;
        record->volumeData.NumberSectors.QuadPart = TotalNumberOfClusters;
        record->volumeData.NumberSectors.QuadPart *= SectorsPerCluster;

        char fileSystemName[MAX_PATH];
        DWORD maxNameLength;
        DWORD fileSystemFlags;
        result =  GetVolumeInformation(volumeName,
                        NULL, 0,    // don't care about volume name
                        NULL,
                        &maxNameLength,
                        &fileSystemFlags,
                        fileSystemName,
                        sizeof(fileSystemName));
        if (!result) {
            break;
        }

        if (0 == _stricmp(fileSystemName, "FAT32")) {
            record->fileSystemType = FAT32;
        } else if (0 == _stricmp(fileSystemName, "NTFS")) {
            record->fileSystemType = NTFS;
        } else if (0 == _stricmp(fileSystemName, "FAT")) {
            record->fileSystemType = FAT;
        } else {
            result = FALSE;
            SetLastError(ERROR_NOT_SUPPORTED);
            break;
        }

        char * lastSlash = strrchr(volumeName, '\\');
        
        if (lastSlash) {
            *lastSlash = '\0';
        }
        
        char fullVolName[MAX_PATH];
        _snprintf(fullVolName, sizeof(fullVolName), "\\\\.\\%s", volumeName);
        
        record->hVolume = CreateFile(fullVolName,
            GENERIC_READ,
            FILE_SHARE_READ | FILE_SHARE_WRITE,
            NULL, OPEN_EXISTING,
            FILE_ATTRIBUTE_NORMAL, NULL);
        
        if (record->hVolume == INVALID_HANDLE_VALUE) {
            result = false;
            break;
        }
        
        DWORD dwBytesReturned = 0;
        
        result = DeviceIoControl(record->hVolume,
            IOCTL_VOLUME_GET_VOLUME_DISK_EXTENTS,
            NULL, 0, 
            &record->volumeExtents,
            sizeof(record->volumeExtents),
            &dwBytesReturned,
            NULL);
        
        if (!result) {

            if (GetLastError() != ERROR_MORE_DATA) {
                result = false;
                break;
            }
        }

        if (record->fileSystemType == FAT32) {
            //
            // setup FAT32 offsets
            //
            result = getFat32Offsets(record, record->hVolume);

        } if (record->fileSystemType == FAT) {
            //
            // setup FAT32 offsets
            //
            result = getFatOffsets(record, record->hVolume);

        } else {

            record->clusterStart = 0;
            record->rootStart = 0;
        }

        // CloseHandle(hVolume);

        if (!result) {
            break;
        }

        LONGLONG volumeLength= record->volumeData.NumberSectors.QuadPart * record->volumeData.BytesPerSector;

        if (record->volumeExtents.volExtents.NumberOfDiskExtents > 1) {

            if ((record->volumeExtents.volExtents.NumberOfDiskExtents > 2) ||
                (record->volumeExtents.volExtents.Extents[0].StartingOffset.QuadPart !=
                 record->volumeExtents.volExtents.Extents[1].StartingOffset.QuadPart) ||
                (record->volumeExtents.volExtents.Extents[0].ExtentLength.QuadPart !=
                record->volumeExtents.volExtents.Extents[1].ExtentLength.QuadPart) ||
                (record->volumeExtents.volExtents.Extents[0].ExtentLength.QuadPart <
                 volumeLength) ||
                 (record->volumeExtents.volExtents.Extents[1].ExtentLength.QuadPart <
                 volumeLength)) {
                //
                // don't support striped volumes!
                // NB: don't support compressed volumes either!
                //
                SetLastError(ERROR_NOT_SUPPORTED);
                result = false;
                break;
            }
        }
        
        record->volStartSector = record->volumeExtents.volExtents.Extents[0].StartingOffset.QuadPart /
            record->volumeData.BytesPerSector;
        
        memset(&record->inputVcn, 0, sizeof(STARTING_VCN_INPUT_BUFFER));
        
        memset(&record->rpBuf, 0, sizeof(RETRIEVAL_POINTERS_BUFFER));
        
    } while(0);
    
    if (!result) {

        if (record) {

            if (record->fileHandle != INVALID_HANDLE_VALUE) {

                CloseHandle(record->fileHandle);
                record->fileHandle = INVALID_HANDLE_VALUE;
            }

            if (record->hVolume != INVALID_HANDLE_VALUE) {

                CloseHandle(record->hVolume);
                record->hVolume = INVALID_HANDLE_VALUE;

            }
            delete record;
            record = NULL;
        }

    } 
    return record;
}


BOOL getFat32Offsets(
        TRANSLATION_RECORD * translation,
        HANDLE hVolume)
{
    LARGE_INTEGER offset;
    offset.QuadPart = 0;
    BOOL result = SetFilePointerEx(hVolume, offset, NULL, FILE_BEGIN);

    do {
        if (!result) {
            break;
        }

        FAT32_BOOT_SECTOR bootSector;
        DWORD bytesRead = 0;
        result = ReadFile(hVolume, &bootSector, 
            sizeof(bootSector), &bytesRead, NULL);
        if (!result) {
            break;
        }

        Fat32Bpb bpb(bootSector.bpb.ondiskBpb);
        //
        // ok now figure the offset to the first data cluster
        //
        translation->rootStart = bpb.ReservedSectors + (bpb.NumberOfFats * bpb.BigSectorsPerFat);
        translation->clusterStart = translation->rootStart + ((bpb.RootEntries * 32) / 512);
        if ((bpb.RootEntries * 32) % 512) {
            translation->clusterStart++;
        }
    } while (0);

    return result;
}

BOOL getFatOffsets(
        TRANSLATION_RECORD * translation,
        HANDLE hVolume)
{
    LARGE_INTEGER offset;
    offset.QuadPart = 0;
    BOOL result = SetFilePointerEx(hVolume, offset, NULL, FILE_BEGIN);

    do {
        if (!result) {
            break;
        }

        FAT_BOOT_SECTOR bootSector;
        DWORD bytesRead = 0;
        result = ReadFile(hVolume, &bootSector, 
            sizeof(bootSector), &bytesRead, NULL);
        if (!result) {
            break;
        }

        FAT_BIOS_PARAMETER_BLOCK bpb(bootSector.bpb.ondiskBpb);
        //
        // ok now figure the offset to the first data cluster
        //
        translation->rootStart = (bpb.ReservedSectors) + (bpb.NumberOfFats * bpb.SectorsPerFat);
        translation->clusterStart = translation->rootStart + ((bpb.RootEntries * 32) / 512);
        if ((bpb.RootEntries * 32) % 512) {
            translation->clusterStart++;
        }
    } while (0);

    return result;
}

///
/// reset the translation state to its original
/// intialized state.
///
void resetTranslation(
    PVOID translationToken)
{
    TRANSLATION_RECORD * translation = 
        reinterpret_cast<TRANSLATION_RECORD *>(translationToken);

    translation->inputVcn.StartingVcn.QuadPart = 0;
}

///
/// use this to iteratively fetch the disk extents for the file
///
DWORD getNextTranslation(
        PVOID translationToken,
        LONGLONG& fileOffset,
        LONGLONG& startSector,
        LONGLONG& nSectors)
{
    TRANSLATION_RECORD * translation = 
        reinterpret_cast<TRANSLATION_RECORD *>(translationToken);

    DWORD dwBytesReturned;

    BOOL result = DeviceIoControl(translation->fileHandle,
            FSCTL_GET_RETRIEVAL_POINTERS,
            &translation->inputVcn,
            sizeof(STARTING_VCN_INPUT_BUFFER),
            &translation->rpBuf,
            sizeof(RETRIEVAL_POINTERS_BUFFER),
            &dwBytesReturned,
            NULL);

    DWORD  error = GetLastError();

    switch (error) {
    default:
        break;
        
    case ERROR_HANDLE_EOF:
        //
        // UNDOCUMENTED: this indicates, when parsing the extents
        // one record at a time, that there are no more records.
        // Data returned is invalid.
        //
        break;
        
    case ERROR_MORE_DATA:
        translation->inputVcn.StartingVcn = translation->rpBuf.Extents[0].NextVcn;
        //
        // fall through
        //
    case NO_ERROR:
        //
        // this has to be scaled by the cluster factor and offset by
        // the volume extent starting offset, and everything normalized
        // to sectors.
        //
        LONGLONG lengthInClusters = 
            translation->rpBuf.Extents[0].NextVcn.QuadPart - translation->rpBuf.StartingVcn.QuadPart;

        VOLUME_LOGICAL_OFFSET logicalOffset;
        struct {
            VOLUME_PHYSICAL_OFFSETS physical;
            VOLUME_PHYSICAL_OFFSET  plex2;
        } outputBuffer;

        logicalOffset.LogicalOffset = translation->rpBuf.Extents[0].Lcn.QuadPart * translation->volumeData.BytesPerCluster;
        
        result = DeviceIoControl(translation->hVolume,
            IOCTL_VOLUME_LOGICAL_TO_PHYSICAL,
            &logicalOffset,
            sizeof(VOLUME_LOGICAL_OFFSET),
            &outputBuffer,
            sizeof(outputBuffer),
            &dwBytesReturned,
            NULL);

        if (!result) {
            error = GetLastError();
            break;
        }

        startSector = outputBuffer.physical.PhysicalOffset[0].Offset / translation->volumeData.BytesPerSector;

        startSector += translation->clusterStart;
        
        /////
        startSector = logicalOffset.LogicalOffset;
        /////
        
        nSectors = (lengthInClusters * translation->volumeData.BytesPerCluster) /
            translation->volumeData.BytesPerSector;
        
        fileOffset = translation->rpBuf.StartingVcn.QuadPart * translation->volumeData.BytesPerCluster; 
        
        if (translation->verify) {

            BOOL result = validateTranslation(translation, fileOffset, startSector);
            if (!result) {
                error = ERROR_INVALID_DATA;
            }
        }
        break;
    }
    return error;
}
//
// this reads one cluster of data from both 
// the file, using the file offset, and the physical disk, using
// the startSector, and compares them.
//
BOOL validateTranslation(
    TRANSLATION_RECORD * translation, 
    LONGLONG& fileOffset, 
    LONGLONG& startSector)
{

    VOLUME_LOGICAL_OFFSET logicalOffset;

    logicalOffset.LogicalOffset = translation->rpBuf.Extents[0].Lcn.QuadPart * translation->volumeData.BytesPerCluster + translation->clusterStart * translation->volumeData.BytesPerSector;
        

    char physicalDisk[MAX_PATH];
    _snprintf(physicalDisk, sizeof(physicalDisk), "\\\\.\\PhysicalDrive%d", 
        translation->volumeExtents.volExtents.Extents[0].DiskNumber);

    HANDLE hDisk = CreateFile(physicalDisk,
        GENERIC_READ,
        FILE_SHARE_READ | FILE_SHARE_WRITE,
        NULL, OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL, NULL);

    if (hDisk == INVALID_HANDLE_VALUE) {
        return false;
    }

    LARGE_INTEGER offset;
    BOOL result = true;
    DWORD bytesRead;

    char * physicalBuffer = new char[translation->volumeData.BytesPerCluster];
    char * fileBuffer = new char[translation->volumeData.BytesPerCluster];

    if (physicalBuffer == NULL) {
        result = false;
    }

    if (fileBuffer == NULL) {
        result = false;
    }

    do {

        if (!result) {
            break;
        }

        //offset.QuadPart = startSector * translation->volumeData.BytesPerSector;
        //////
        offset.QuadPart = logicalOffset.LogicalOffset;
        result = SetFilePointerEx(translation->hVolume, offset, NULL, FILE_BEGIN);
        //////

        //result = SetFilePointerEx(hDisk, offset, NULL, FILE_BEGIN);

        if (!result) {
            break;
        }

        //result = ReadFile(hDisk, physicalBuffer, 
        //    translation->volumeData.BytesPerCluster, 
        //    &bytesRead, NULL);
        result = ReadFile(translation->hVolume, physicalBuffer, 
            translation->volumeData.BytesPerCluster, 
            &bytesRead, NULL);    

        if (!result) {
            break;
        }

        offset.QuadPart = fileOffset;

        result = SetFilePointerEx(translation->fileHandle, offset, NULL, FILE_BEGIN);

        if (!result) {
            break;
        }

        result = ReadFile(translation->fileHandle, fileBuffer, 
            translation->volumeData.BytesPerCluster, 
            &bytesRead, NULL);

        if (!result) {
            break;
        }

        if (memcmp(physicalBuffer, fileBuffer, translation->volumeData.BytesPerCluster) != 0) {

            result = false;
        }

    } while(0);

    if (physicalBuffer) {

        delete[] physicalBuffer;
    }

    if (fileBuffer) {

        delete[] fileBuffer;
    }

    CloseHandle(hDisk);

    return result;
}
///
/// pass in a file offset (byte offset in file),
/// and the length in bytes of the data at that offset,
/// and get back the physical LBA (sector offset) and
/// byte length of this on disk run.
///
/// returns true if the operation succeeded, false otherwise.
/// if runLength < recordLength, this record is split across more
/// than one physical run. runLength should be added to fileOffset,
/// and subtracted from recordLength, and getLBAandLengthByOffset
/// should be called again to get the next LBA.
/// RecordLength mod BytesPerSector must be zero!
///    
BOOL getLBAandLengthByOffset(
    PVOID translationToken,
    LONGLONG fileOffset,
    LONGLONG recordLength,
    LONGLONG& startSectorLBA,
    LONGLONG& runLength)
{
    TRANSLATION_RECORD * translation = 
        reinterpret_cast<TRANSLATION_RECORD *>(translationToken);

    resetTranslation(translationToken);

    BOOL retval = true;
    BOOL foundRun = FALSE;
    LONGLONG currentRunOffset = 0;
    LONGLONG nextRunOffset = 0;
    LONGLONG startSector;
    LONGLONG nSectors;

    while (!foundRun) {

        DWORD error = getNextTranslation(translationToken,
                    currentRunOffset, startSector,
                    nSectors);

        switch (error) {
        case ERROR_HANDLE_EOF:
            //
            // done, no data.
            //
            retval = FALSE;
            break;

        case NO_ERROR:
        case ERROR_MORE_DATA:
            {
                //
                // compute the record LBA and length
                //
                LONGLONG newRunOffset = currentRunOffset + (nSectors * translation->volumeData.BytesPerSector);
                if (newRunOffset <= nextRunOffset) {
                    //
                    // fileOffset was bogus!
                    //
                    retval = FALSE;
                    SetLastError(ERROR_INVALID_PARAMETER);
                    break;
                }
                nextRunOffset = newRunOffset;

                if ((fileOffset >= currentRunOffset) &&
                    (fileOffset < nextRunOffset)) {
                        //
                        // we found the start of this run;
                        //
                        foundRun = true;
                        //
                        // offset in bytes of record start in this run
                        //
                        LONGLONG recordOffset = fileOffset - currentRunOffset;
                        LONGLONG sectorOffset = recordOffset/translation->volumeData.BytesPerSector;

                        startSectorLBA = startSector + sectorOffset;
                        nSectors -= sectorOffset;
                        runLength = nSectors * translation->volumeData.BytesPerSector;
                        if (runLength > recordLength) {
                            runLength = recordLength;
                        }

                        if (translation->verify) {
                            retval = validateTranslation(translation, fileOffset, startSectorLBA); 
                        }
                    }
            }
            break;

        default:
            //
            // done, failed.
            //
            retval = FALSE;
            break;
        }

        if (!retval) {
            break;
        }
        currentRunOffset = nextRunOffset;
    }                   

    return retval;
}


void printClusterMap(LONGLONG vcn, LONGLONG lcn, LONGLONG clusters)
{
    printf("VCN: %I64d LCN: %I64d Clusters: %I64d\n",
        vcn, lcn, clusters);
}
///
/// print all clusters for the current translation object.
///
BOOL printAllClusters(
    PVOID translationToken)
{
    TRANSLATION_RECORD * translation = 
        reinterpret_cast<TRANSLATION_RECORD *>(translationToken);

    return iterateAllClusters(translation->fileHandle, printClusterMap);
}
//
// iterate across the VCN -> LCN mapping,
// calling the supplied callback function for each iteration
//
BOOL iterateAllClusters(
        HANDLE fileHandle, 
        IterateAction callback)
{
    STARTING_VCN_INPUT_BUFFER inputVcn;
    RETRIEVAL_POINTERS_BUFFER rpBuf;

    inputVcn.StartingVcn.QuadPart = 0; // start at the beginning

    DWORD error = NO_ERROR;
    BOOL result = false;

    do {

        DWORD dwBytesReturned;

        result = DeviceIoControl(fileHandle,
            FSCTL_GET_RETRIEVAL_POINTERS,
            &inputVcn,
            sizeof(STARTING_VCN_INPUT_BUFFER),
            &rpBuf,
            sizeof(RETRIEVAL_POINTERS_BUFFER),
            &dwBytesReturned,
            NULL);

        error = GetLastError();

        switch (error) {
            case ERROR_HANDLE_EOF:
                //
                // done, no data.
                //
                result = true;
                break;
            
            case ERROR_MORE_DATA:
                //
                // more to do, valid data
                //
                inputVcn.StartingVcn = rpBuf.Extents[0].NextVcn;
                //
                // fall through
                //
            case NO_ERROR:
                //
                // done, valid data
                //
                callback(rpBuf.StartingVcn.QuadPart, rpBuf.Extents[0].Lcn.QuadPart,
                    rpBuf.Extents[0].NextVcn.QuadPart - rpBuf.StartingVcn.QuadPart);   
                result = true;
                break;

            default:
                //
                // user error?
                //
                break;
        }

    } while (error == ERROR_MORE_DATA);

    return result;
}

///
/// end operations on this file.
///
void closeTranslation(PVOID translationToken)
{
    TRANSLATION_RECORD * translation = 
        reinterpret_cast<TRANSLATION_RECORD *>(translationToken);

    CloseHandle(translation->fileHandle);

    CloseHandle(translation->hVolume);

    delete translation;
}
