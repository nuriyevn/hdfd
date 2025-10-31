//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     volumesupport.cpp
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:13:34 2004
//  
// Revision History:
//  
////

#include "volumesupport.h"

#include <kclass/ksyncobjects.h>
#include <kclass/klogging.h>

#pragma warning(push, 3)
#include <ntddstor.h>
#pragma warning(pop)

#include <string>

#include "file_space/file_space_internal.h"

using namespace kclass;
using namespace std;
using namespace file_space;

namespace volume_support
{

fs_type_t                   get_fs_type (HANDLE volume_handle);

//
// compute the FAT32 cluster offset
//
__int64                     get_fat32_offsets (KFile& volume_handle);

//
// compute the FAT cluster offset
//
__int64                     get_fat_offsets (KFile& volume_handle);



ptr_to_partition_info_ex queryPartitionInfo (PDEVICE_OBJECT volumeDevice)
{
    kassert (NULL != volumeDevice);
    if (NULL == volumeDevice)
        return ptr_to_partition_info_ex ();

    int                       size          = sizeof (PARTITION_INFORMATION_EX);
    ptr_to_partition_info_ex  partitionInfo (new PARTITION_INFORMATION_EX);
    kassert (NULL != partitionInfo.get ());
    if (NULL != partitionInfo.get ())
    {
        NTSTATUS          status;
        PIRP              irp;
        KEvent            event (NotificationEvent, false);
        IO_STATUS_BLOCK   localIosb;

        irp = IoBuildDeviceIoControlRequest (IOCTL_DISK_GET_PARTITION_INFO_EX, volumeDevice, NULL, 0, partitionInfo.get (), size, FALSE, static_cast <KEVENT*> (event.GetSyncObject ()), &localIosb);
        kassert (NULL != irp);
        if (NULL != irp)
        {   
            PIO_STACK_LOCATION irpStack = IoGetNextIrpStackLocation (irp);
            irpStack->Flags = irpStack->Flags | SL_OVERRIDE_VERIFY_VOLUME;

            status = IoCallDriver (volumeDevice, irp);
            if (STATUS_PENDING == status) 
            {
                event.Wait ();  
                status = localIosb.Status;
            }
            kassert (STATUS_SUCCESS == status);

            if (STATUS_SUCCESS == status)
            {
                DbgPrintMain (("\nVolumeSupport::queryPartitionInfo (): length = %08x%08x, number = %d, rw = %d\n", partitionInfo->PartitionLength.HighPart, partitionInfo->PartitionLength.LowPart, partitionInfo->PartitionNumber, partitionInfo->RewritePartition));
            }
            else
            {
                DbgPrintMain (("\nVolumeSupport::queryPartitionInfo (): status = %08x\n", status));    
                partitionInfo = ptr_to_partition_info_ex ();
            }
        }
        else
        {
            partitionInfo = ptr_to_partition_info_ex ();
        }  
    }

    return partitionInfo;
} // queryPartitionInfo

ptr_to_disk_geometry_ex queryVolumeGeometry (PDEVICE_OBJECT volumeDevice)
{
    kassert (NULL != volumeDevice);
    if (NULL == volumeDevice)
        return ptr_to_disk_geometry_ex (NULL);

    ptr_to_disk_geometry_ex volumeGeometry;
    int               size           = sizeof (DISK_GEOMETRY_EX);
    NTSTATUS          status;
    PIRP              irp;
    KEvent            event (NotificationEvent, false);
    IO_STATUS_BLOCK   localIosb;

    do
    {
        localIosb.Information = 0;
        localIosb.Status      = 0;
        event.Reset ();

        volumeGeometry = ptr_to_disk_geometry_ex (reinterpret_cast <DISK_GEOMETRY_EX*> (new unsigned char [size]));
        if (NULL == volumeGeometry.get ())
            break;

        irp = IoBuildDeviceIoControlRequest (IOCTL_DISK_GET_DRIVE_GEOMETRY_EX, volumeDevice, NULL, 0, volumeGeometry.get (), size, FALSE, static_cast <KEVENT*> (event.GetSyncObject ()), &localIosb);
        kassert (NULL != irp);
        if (NULL == irp)
        {
            volumeGeometry = ptr_to_disk_geometry_ex ();
            break;
        }  

        PIO_STACK_LOCATION irpStack = IoGetNextIrpStackLocation (irp);
        irpStack->Flags = irpStack->Flags | SL_OVERRIDE_VERIFY_VOLUME;

        status = IoCallDriver (volumeDevice, irp);
        if (STATUS_PENDING == status) 
        {
            event.Wait ();  
            status = localIosb.Status;
        }
        kassert (STATUS_SUCCESS == status);

        if (STATUS_SUCCESS == status)
        {
            DbgPrintMain (("\nVolumeSupport::queryVolumeInfo (): length = %d, bytesPerSector = %d\n", localIosb.Information, volumeGeometry->Geometry.BytesPerSector));
            //m_initFlag.Increment ();
            break;
        }
        else
        {
            DbgPrintMain (("\nVolumeSupport::queryVolumeInfo (): status = %08x, length = %d\n", status, localIosb.Information));    
            volumeGeometry = ptr_to_disk_geometry_ex ();
            size *= 2;
        }
    }
    while (STATUS_BUFFER_TOO_SMALL == status);

    return volumeGeometry;
} // queryVolumeInfo

#ifdef __ADVANCED_DISK_FORMAT__

ptr_to_alignment_descriptor queryAlignmentDescriptor(PDEVICE_OBJECT volumeDevice)
{
	kassert (NULL != volumeDevice);
	if (NULL == volumeDevice)
		return ptr_to_alignment_descriptor(NULL);
	ptr_to_alignment_descriptor alignmentDescriptor;
	int					size = sizeof (STORAGE_ACCESS_ALIGNMENT_DESCRIPTOR);
	NTSTATUS			status;
	PIRP				irp;
	KEvent				event (NotificationEvent, false);
	IO_STATUS_BLOCK		localIosb;

	do
	{
		localIosb.Information = 0;
		localIosb.Status = 0;
		event.Reset();

		alignmentDescriptor = ptr_to_alignment_descriptor(
			reinterpret_cast <STORAGE_ACCESS_ALIGNMENT_DESCRIPTOR*>
			(new unsigned char [size]));
		if (NULL == alignmentDescriptor.get())
			break;
		irp = IoBuildDeviceIoControlRequest (
			IOCTL_STORAGE_QUERY_PROPERTY,
			volumeDevice, NULL, 0, alignmentDescriptor.get(),
			size, FALSE, 
			static_cast <KEVENT*> (event.GetSyncObject ()),
			&localIosb);

		kassert (NULL != irp);
		if (NULL  == irp)
		{
			alignmentDescriptor = ptr_to_alignment_descriptor ();
			break;
		}
		PIO_STACK_LOCATION irpStack = IoGetNextIrpStackLocation(irp);
		irpStack->Flags = irpStack->Flags | SL_OVERRIDE_VERIFY_VOLUME;
		status = IoCallDriver (volumeDevice, irp);
		if (STATUS_PENDING == status)
		{
			event.Wait();
			status = localIosb.Status;
		}
		kassert (STATUS_SUCCESS == status);
		if(STATUS_SUCCESS == status)
		{
DbgPrintMain(("\nVolumeSupport::queryAlignmentDescriptor (): length = %d, \
bytesPerPhysicalSector = %d, bytesPerLogicalSector = %d\n",
	localIosb.Information, 
	alignmentDescriptor->BytesPerPhysicalSector,
	alignmentDescriptor->BytesPerLogicalSector));
			break;
		}
		else
		{
DbgPrintMain(("\nVolumeSupport::queryAlignmentDescriptor (): status = %08x, \
			  legnth = %d\n", status, localIosb.Information));
			alignmentDescriptor = ptr_to_alignment_descriptor();
			size *= 2;
		}
		
	}
	while (STATUS_BUFFER_TOO_SMALL == status);

	return alignmentDescriptor;
}

bool get_alignment_descriptor_by_storage_property(PDEVICE_OBJECT volumeDevice, byte* buffer, size_t& buffer_length)
{
	kassert (NULL != volumeDevice);
	if (NULL == volumeDevice)
		return false;
	
	NTSTATUS					status;
	PIRP						irp;
	KEvent						event (NotificationEvent, false);
	IO_STATUS_BLOCK				localIosb;
	STORAGE_DESCRIPTOR_HEADER	out_params_fake;
	STORAGE_PROPERTY_QUERY		in_params;

	if (NULL == buffer)
	{
		buffer = reinterpret_cast<byte*> (&out_params_fake);
		buffer_length = sizeof (out_params_fake);
	}
	localIosb.Information	= 0;
	localIosb.Status		= 0;
	event.Reset ();
	memset (&in_params, 0, sizeof (in_params));
	in_params.PropertyId	= StorageAccessAlignmentProperty;
	in_params.QueryType		= PropertyStandardQuery;

	irp = IoBuildDeviceIoControlRequest (IOCTL_STORAGE_QUERY_PROPERTY, 
										 volumeDevice,
										 &in_params,
										 sizeof(in_params),
										 buffer,
										 buffer_length,
										 FALSE,
										 static_cast <KEVENT*> (event.GetSyncObject ()),
										 &localIosb);
	kassert (NULL != irp);
	if (NULL == irp)
		return false;

	PIO_STACK_LOCATION irp_stack = IoGetNextIrpStackLocation(irp);
	status = IoCallDriver(volumeDevice, irp);
	if (STATUS_PENDING == status)
	{
		event.Wait();
		status = localIosb.Status;
	}
DbgPrintMain(("\nVolumeSupport::get_access_alignment_by_storage_property (): status = %08x\n", status));
	kassert (STATUS_SUCCESS == status);
	if (STATUS_SUCCESS != status)
		return false;

	STORAGE_ACCESS_ALIGNMENT_DESCRIPTOR* out_params = reinterpret_cast<STORAGE_ACCESS_ALIGNMENT_DESCRIPTOR*> (buffer);
	buffer_length = out_params->Size;

	return true;
} //get_alignment_descriptor_by_storage_property

ptr_to_alignment_descriptor get_alignment_descriptor_by_storage_property (PDEVICE_OBJECT disk_device_object)
{
	kassert (NULL != disk_device_object);
	if (NULL == disk_device_object)
		return ptr_to_alignment_descriptor ();
	size_t size = 0;
	
	if (false == get_alignment_descriptor_by_storage_property(disk_device_object, NULL, size))
		return ptr_to_alignment_descriptor ();
DbgPrintMain(("\nVolumeSupport::get_alignment_descriptor (): req size = %u\n", size ));
	
	size = sizeof(STORAGE_ACCESS_ALIGNMENT_DESCRIPTOR);
	ptr_to_alignment_descriptor saad;
	saad = ptr_to_alignment_descriptor(
		reinterpret_cast<STORAGE_ACCESS_ALIGNMENT_DESCRIPTOR*> 
		(new unsigned char[size]));

	ptr_to_byte_array buffer (new byte[size]);
	buffer = reinterpret_cast<byte*> (&saad);

/*
	ptr_to_alignment_descriptor saad (new STORAGE_ACCESS_ALIGNMENT_DESCRIPTOR);
	size = sizeof(saad);

	ptr_to_byte_array buffer (new byte[size]);
	buffer = reinterpret_cast<byte*> (&saad);	
*/
	kassert (NULL != buffer.get());
	if (NULL != buffer.get() 
		&& true == get_alignment_descriptor_by_storage_property(disk_device_object, buffer.get(), size))
	{
		char* bytes_per_logical_sector  = 
			(saad->BytesPerLogicalSector > 0 ) ? 
			reinterpret_cast<char*> (&buffer.get () [saad->BytesPerLogicalSector]) : "unknown";
		
		char* bytes_per_physical_sector =
			(saad->BytesPerPhysicalSector > 0) ?
			reinterpret_cast<char*> (&buffer.get () [saad->BytesPerPhysicalSector]) : "unknown";

DbgPrintMain(("\nVolumeSupport::get_alignment_descriptor_by_storage_property ():\n\t\
bytesPerLogicalSector = <%s>, \n\t\
bytesPerPhysicalSector = <%s>\n", 
	bytes_per_logical_sector,
	bytes_per_physical_sector	
));
		return saad;
	}

DbgPrintMain(("\nVolumeSupport::get_alignment_descriptor_by_storage_property (): unknown\n"));
	return ptr_to_alignment_descriptor();
}

#endif

ptr_to_byte_array get_disk_id (PDEVICE_OBJECT disk_device_object, size_t& result_length)
{
    RTL_OSVERSIONINFOW version_info = { 0 };
    
    version_info.dwOSVersionInfoSize = sizeof (version_info);
    
    if (STATUS_SUCCESS != RtlGetVersion (&version_info))
    {
        version_info.dwMajorVersion = 6;
        version_info.dwMinorVersion = 0;
    }
    
    if (6 == version_info.dwMajorVersion && 0 == version_info.dwMinorVersion)
    { // windows vista
        return get_disk_id_by_storage_property (disk_device_object, result_length);
    }
    else if (5 == version_info.dwMajorVersion && 1 == version_info.dwMinorVersion)
    { // windows xp
        return get_disk_id_by_smart (disk_device_object, result_length);
    }
    
    // other
    return get_disk_id_by_storage_property (disk_device_object, result_length);
} // get_disk_id


#pragma pack(push,1)
typedef struct _IDSECTOR 
{
    USHORT  wGenConfig;
    USHORT  wNumCyls;
    USHORT  wReserved;
    USHORT  wNumHeads;
    USHORT  wBytesPerTrack;
    USHORT  wBytesPerSector;
    USHORT  wSectorsPerTrack;
    USHORT  wVendorUnique[3];
    CHAR    sSerialNumber[20];
    USHORT  wBufferType;
    USHORT  wBufferSize;
    USHORT  wECCSize;
    CHAR    sFirmwareRev[8];
    CHAR    sModelNumber[40];
    USHORT  wMoreVendorUnique;
    USHORT  wDoubleWordIO;
    USHORT  wCapabilities;
    USHORT  wReserved1;
    USHORT  wPIOTiming;
    USHORT  wDMATiming;
    USHORT  wBS;
    USHORT  wNumCurrentCyls;
    USHORT  wNumCurrentHeads;
    USHORT  wNumCurrentSectorsPerTrack;
    ULONG   ulCurrentSectorCapacity;
    USHORT  wMultSectorStuff;
    ULONG   ulTotalAddressableSectors;
    USHORT  wSingleWordDMA;
    USHORT  wMultiWordDMA;
    BYTE    bReserved[128];
} IDSECTOR, *PIDSECTOR;
#pragma pack(pop)

char* transform_smart_string (char* first, char* last, char* result)
{
    for ( ; first < last; first+=2, result+=2)
    {
        *(result)    = *(first);
        *(result+1)  = *(first+1);
        
        *(result)   ^= *(result+1);
        *(result+1) ^= *(result);
        *(result)   ^= *(result+1);
        
        if (0 == *(result))
            *(result) = 'o';
        if (0 == *(result+1))
            *(result+1) = 'o';
    }    
    
    return result;
} // transform_smart_string

// return pointer to zero end ascii string.
ptr_to_byte_array get_disk_id_by_smart (PDEVICE_OBJECT disk_device_object, size_t& result_length)
{
    kassert (NULL != disk_device_object);
    if (NULL == disk_device_object)
        return ptr_to_byte_array ();
    
    NTSTATUS          status;
    PIRP              irp;
    KEvent            event (NotificationEvent, false);
    IO_STATUS_BLOCK   localIosb;
    int               size = sizeof(SENDCMDOUTPARAMS) - 1 + 512;
    ptr_to_byte_array buffer (new byte[size]);
    SENDCMDINPARAMS   in_params;
    
    kassert (NULL != buffer.get ());
    if (NULL != buffer.get ())
    {
        localIosb.Information = 0;
        localIosb.Status      = 0;
        event.Reset ();

        in_params.cBufferSize  = sizeof (in_params) - 1;
        in_params.bDriveNumber = 0; // not used???
        in_params.irDriveRegs.bFeaturesReg     = 0;
        in_params.irDriveRegs.bSectorCountReg  = 1;
        in_params.irDriveRegs.bSectorNumberReg = 1;
        in_params.irDriveRegs.bCylLowReg       = 0;
        in_params.irDriveRegs.bCylHighReg      = 0;
        
        in_params.irDriveRegs.bCommandReg      = ID_CMD;
        in_params.irDriveRegs.bDriveHeadReg    = 0xA0 | ((in_params.bDriveNumber & 1) << 4);

        irp = IoBuildDeviceIoControlRequest (SMART_RCV_DRIVE_DATA, disk_device_object, &in_params, in_params.cBufferSize, buffer.get (), size, FALSE, static_cast <KEVENT*> (event.GetSyncObject ()), &localIosb);
        kassert (NULL != irp);
        if (NULL == irp)
            return ptr_to_byte_array ();
            
        
        PIO_STACK_LOCATION irp_stack = IoGetNextIrpStackLocation (irp);    
        
        status = IoCallDriver (disk_device_object, irp);
#ifdef __DEBUG__
		DbgPrintMain(("\nVolumeSupport::get_disk_id_by_smart (): status after IoCallDriver() = %08x\n", status));
#endif
        if (STATUS_PENDING == status) 
        {
            event.Wait ();  
            status = localIosb.Status;
#ifdef __DEBUG__
			DbgPrintMain(("\nVolumeSupport::get_disk_id_by_smart (): status is never pending.\n"));
#endif
        }

DbgPrintMain (("\nVolumeSupport::get_disk_id_by_smart (): status = %08x\n", status));    

        kassert (STATUS_SUCCESS == status);
        if (STATUS_SUCCESS != status)
            return ptr_to_byte_array ();
            
        SENDCMDOUTPARAMS* out_params = reinterpret_cast<SENDCMDOUTPARAMS*> (buffer.get ());    
        IDSECTOR*         id_sector  = reinterpret_cast<IDSECTOR*> (out_params->bBuffer);
        
        transform_smart_string (&id_sector->sSerialNumber[0], &id_sector->sSerialNumber[sizeof (id_sector->sSerialNumber) / sizeof (id_sector->sSerialNumber[0])], &id_sector->sSerialNumber[0]);
        transform_smart_string (&id_sector->sFirmwareRev[0], &id_sector->sFirmwareRev[sizeof (id_sector->sFirmwareRev) / sizeof (id_sector->sFirmwareRev[0])], &id_sector->sFirmwareRev[0]);
        transform_smart_string (&id_sector->sModelNumber[0], &id_sector->sModelNumber[sizeof (id_sector->sModelNumber) / sizeof (id_sector->sModelNumber[0])], &id_sector->sModelNumber[0]);
        
        size = sizeof (id_sector->sSerialNumber) / sizeof (id_sector->sSerialNumber[0]) + sizeof (id_sector->sFirmwareRev) / sizeof (id_sector->sFirmwareRev[0]) + sizeof (id_sector->sModelNumber) / sizeof (id_sector->sModelNumber[0]) + 3;
        ptr_to_byte_array result (new byte[size]);
        kassert (NULL != result.get ());
        if (NULL != result.get ())
        {
            result_length = size - 1;
            unsigned char* ptr = result.get();
            
            size = sizeof (id_sector->sSerialNumber) / sizeof (id_sector->sSerialNumber[0]);
            memcpy (ptr, &id_sector->sSerialNumber[0], size);
            ptr += size;
            
            *ptr++ = ':';
                        
            size = sizeof (id_sector->sFirmwareRev) / sizeof (id_sector->sFirmwareRev[0]);
            memcpy (ptr, &id_sector->sFirmwareRev[0], size);
            ptr += size;
            
            *ptr++ = ':';
            
            size = sizeof (id_sector->sModelNumber) / sizeof (id_sector->sModelNumber[0]);
            memcpy (ptr, &id_sector->sModelNumber[0], size);
            ptr += size;
            
            *ptr++ = '\0';

            for (unsigned char* str = result.get (); '\0' != *str; ++str)
            {
                if (':' != *str && '-' != *str && false == kclass::isalnum (*str))
                    *str = '.';
            }
            
DbgPrintMain (("\nVolumeSupport::get_disk_id_by_smart (): %s, result_length = %u\n", result.get(), result_length));
            
            return result;
        }
    } // if (NULL != buffer.get ())
                
DbgPrintMain (("\nVolumeSupport::get_disk_id_by_smart (): unknown\n"));    
        
    return ptr_to_byte_array ();
} // get_disk_id_by_smart

bool get_disk_id_by_storage_property (PDEVICE_OBJECT disk_device_object, byte* buffer, size_t& buffer_length)
{
    kassert (NULL != disk_device_object);
    if (NULL == disk_device_object)
        return false;
    
    NTSTATUS          status;
    PIRP              irp;
    KEvent            event (NotificationEvent, false);
    IO_STATUS_BLOCK   localIosb;
    STORAGE_DESCRIPTOR_HEADER out_params_fake;
    STORAGE_PROPERTY_QUERY    in_params;
    
    if (NULL == buffer)
    {
        buffer = reinterpret_cast<byte*> (&out_params_fake);
        buffer_length = sizeof (out_params_fake);
    }
    
    localIosb.Information = 0;
    localIosb.Status      = 0;
    event.Reset ();

    memset (&in_params, 0, sizeof (in_params));
        
    in_params.PropertyId = StorageDeviceProperty;
    in_params.QueryType  = PropertyStandardQuery;

    irp = IoBuildDeviceIoControlRequest (IOCTL_STORAGE_QUERY_PROPERTY, disk_device_object, &in_params, sizeof (in_params), buffer, buffer_length, FALSE, static_cast <KEVENT*> (event.GetSyncObject ()), &localIosb);
    kassert (NULL != irp);
    if (NULL == irp)
        return false;
            
    PIO_STACK_LOCATION irp_stack = IoGetNextIrpStackLocation (irp);    
    
    status = IoCallDriver (disk_device_object, irp);
    if (STATUS_PENDING == status) 
    {
        event.Wait ();  
        status = localIosb.Status;
    }

DbgPrintMain (("\nVolumeSupport::get_disk_id_by_storage_property (): status = %08x\n", status));    

    kassert (STATUS_SUCCESS == status);
    if (STATUS_SUCCESS != status)
        return false;
            
    STORAGE_DESCRIPTOR_HEADER* out_params = reinterpret_cast<STORAGE_DESCRIPTOR_HEADER*> (buffer);
    buffer_length = out_params->Size;
                
    return true;
} // get_disk_id_by_storage_property

// return pointer to zero end ascii string.
ptr_to_byte_array get_disk_id_by_storage_property (PDEVICE_OBJECT disk_device_object, size_t& result_length)
{
    kassert (NULL != disk_device_object);
    if (NULL == disk_device_object)
        return ptr_to_byte_array ();
    
    size_t size = 0;
    
    if (false == get_disk_id_by_storage_property (disk_device_object, NULL, size))
        return ptr_to_byte_array ();

DbgPrintMain (("\nVolumeSupport::get_disk_id_by_storage_property (): req size = %u\n", size));
        
    ptr_to_byte_array buffer (new byte[size]);
    
    kassert (NULL != buffer.get ());
    if (NULL != buffer.get () && true == get_disk_id_by_storage_property (disk_device_object, buffer.get (), size))
    {
        STORAGE_DEVICE_DESCRIPTOR* out_params = reinterpret_cast<STORAGE_DEVICE_DESCRIPTOR*> (buffer.get ());    
        size_t                     offset2row = reinterpret_cast<unsigned char*> (&out_params->RawDeviceProperties) - buffer.get ();
        
        char* serial_number    = 
            (offset2row <= out_params->SerialNumberOffset && out_params->SerialNumberOffset < out_params->Size) ? 
                reinterpret_cast<char*> (&buffer.get () [out_params->SerialNumberOffset]) : "unknown";
        char* product_revision = 
            (offset2row <= out_params->ProductRevisionOffset && out_params->ProductRevisionOffset < out_params->Size) ? 
                reinterpret_cast<char*> (&buffer.get () [out_params->ProductRevisionOffset]) : "unknown";
        char* product_id       = 
            (offset2row <= out_params->ProductIdOffset && out_params->ProductIdOffset < out_params->Size) ? 
                reinterpret_cast<char*> (&buffer.get () [out_params->ProductIdOffset]) : "unknown";

DbgPrintMain ((
    "\nVolumeSupport::get_disk_id_by_storage_property ():\n\tsn = <%s>, \n\trev = <%s>, \n\tid = <%s>\n", 
    serial_number,
    product_revision,
    product_id
));        

        if (offset2row <= out_params->SerialNumberOffset && out_params->SerialNumberOffset < out_params->Size)
        {
            serial_number [hex2bin<std::string> (serial_number, reinterpret_cast<byte*> (serial_number), strlen (serial_number))] = 0;
            _strrev (serial_number);
        }
        
        size = 
              strlen (serial_number)
            + strlen (product_revision)
            + strlen (product_id) 
            + 3;
        ptr_to_byte_array result (new byte[size]);
        kassert (NULL != result.get ());
        if (NULL != result.get ())
        {
            result_length = size - 1;
            unsigned char* ptr = result.get();
            
            size = strlen (serial_number);
            memcpy (ptr, serial_number, size);
            ptr += size;
            
            *ptr++ = ':';
                        
            size = strlen (product_revision);
            memcpy (ptr, product_revision, size);
            ptr += size;
            
            *ptr++ = ':';
            
            size = strlen (product_id);
            memcpy (ptr, product_id, size);
            ptr += size;
            
            *ptr++ = '\0';
            
            for (unsigned char* str = result.get (); '\0' != *str; ++str)
            {
                if (':' != *str && '-' != *str && false == kclass::isalnum (*str))
                    *str = '.';
            }
            
DbgPrintMain (("\nVolumeSupport::get_disk_id_by_storage_property (): <%s>, result_length = %u\n", result.get(), result_length));
            
            return result;
        }
    } // if (NULL != buffer.get ())
                
DbgPrintMain (("\nVolumeSupport::get_disk_id_by_storage_property (): unknown\n"));    
        
    return ptr_to_byte_array ();
} // get_disk_id_by_storage_property

bool get_file_area_info (const wstring& volume_name, __int64& file_area_offset, __int64& sectors_per_cluster, __int64& bytes_per_sector)
{
    file_area_offset    = -1;
    sectors_per_cluster = -1;
    bytes_per_sector    = -1;
    
    KFile       volume_file;
    NTSTATUS    status;
    
    status = 
        volume_file.create (
            volume_name.c_str (), 
            NULL, 
            FILE_READ_ACCESS, 
            OBJ_CASE_INSENSITIVE, 
            FILE_ATTRIBUTE_NORMAL, 
            FILE_SHARE_READ | FILE_SHARE_WRITE, // sharing
            FILE_OPEN,
            FILE_SYNCHRONOUS_IO_NONALERT,
            NULL
        );
    kassert (STATUS_SUCCESS == status);
    if (STATUS_SUCCESS != status)
        return false;

    fs_type_t fs_type = get_fs_type (volume_file.handle ());
    if (fs_types::unknown == fs_type)
    {
        if (NULL != KLogger::Instance ().get ())
            KLogger::Instance ()->log (Severe, "VolumeSupport::get_file_area_info (): unknown FS");    
        return false;
    }
    
    switch (fs_type)
    {
        case fs_types::fat:
            file_area_offset = get_fat_offsets (volume_file);
            break;
        case fs_types::fat32:
            file_area_offset = get_fat32_offsets (volume_file);
            break;
        case fs_types::ntfs:
            file_area_offset = 0;
            break;
    }
    
    FILE_FS_SIZE_INFORMATION    file_fs_size;
    IO_STATUS_BLOCK             io_status;
    
    status = 
        ZwQueryVolumeInformationFile(
            volume_file.handle (),
            &io_status,
            &file_fs_size,
            sizeof(file_fs_size),
            FileFsSizeInformation
        );
    if (STATUS_SUCCESS != status)
    {
        if (NULL != KLogger::Instance ().get ())
            KLogger::Instance ()->log (Severe, 0, L"VolumeSupport::get_file_area_info (): ZwQueryVolumeInformationFile = %08x", status);    
        return false;
    }
        
    sectors_per_cluster = file_fs_size.SectorsPerAllocationUnit;
    bytes_per_sector    = file_fs_size.BytesPerSector;
    
    return true;
} // get_file_area_offset

fs_type_t get_fs_type (HANDLE volume_handle)
{
    fs_type_t           fs_type     = fs_types::unknown;
    ULONG               buffer_size = 128;
    ptr_to_byte_array   buffer (new byte[buffer_size]);
    IO_STATUS_BLOCK     status_block;
    NTSTATUS            status;
    
    while (
           NULL != buffer.get () 
           && 
           (
            STATUS_BUFFER_OVERFLOW == (status = ZwQueryVolumeInformationFile (volume_handle, &status_block, buffer.get (), buffer_size, FileFsAttributeInformation))
            || STATUS_BUFFER_TOO_SMALL == status
           )
          )
    {
        if (NULL != KLogger::Instance ().get ())
            KLogger::Instance ()->log (Severe, 0, L"VolumeSupport::get_fs_type (): [0] status = %08x", status);    
        buffer_size *= 2;
        buffer = ptr_to_byte_array (new byte[buffer_size]);
    }
    
    if (NULL != KLogger::Instance ().get ())
        KLogger::Instance ()->log (Severe, 0, L"VolumeSupport::get_fs_type (): status = %08x", status);    
    
    kassert (STATUS_SUCCESS == status);
    if (STATUS_SUCCESS == status)
    {
        PFILE_FS_ATTRIBUTE_INFORMATION fs_info = reinterpret_cast<PFILE_FS_ATTRIBUTE_INFORMATION> (buffer.get ());
        if (0 == _wcsnicmp (fs_info->FileSystemName, L"FAT", fs_info->FileSystemNameLength / sizeof (fs_info->FileSystemName[0]))) 
        {
            fs_type = fs_types::fat;
        } 
        else if (0 == _wcsnicmp (fs_info->FileSystemName, L"FAT32", fs_info->FileSystemNameLength / sizeof (fs_info->FileSystemName[0]))) 
        {
            fs_type = fs_types::fat32;
        } 
        else if (0 == _wcsnicmp (fs_info->FileSystemName, L"NTFS", fs_info->FileSystemNameLength / sizeof (fs_info->FileSystemName[0]))) 
        {
            fs_type = fs_types::ntfs;
        } 
    }
    
    if (NULL != KLogger::Instance ().get ())
        KLogger::Instance ()->log (Severe, 0, L"VolumeSupport::get_fs_type (): fs_type = %u", fs_type);    
    
    return fs_type;
} // get_fs_type

__int64 get_fat32_offsets (KFile& volume_handle)
{
    __int64 result = -1;
    
    NTSTATUS            status;
    FAT32_BOOT_SECTOR   bootSector;
    LARGE_INTEGER       offset      = { 0 };
    ULONG               bytesRead   = 0;
    
    if (STATUS_SUCCESS != (status = volume_handle.read (&bootSector, sizeof(bootSector), &bytesRead, &offset)))
    {
        if (NULL != KLogger::Instance ().get ())
            KLogger::Instance ()->log (Severe, 0, L"VolumeSupport::get_fat32_offsets (): read error = %08x", status);      
        return result;
    }
        
    Fat32Bpb bpb (bootSector.bpb.ondiskBpb);
    
    result = bpb.ReservedSectors + (bpb.NumberOfFats * bpb.BigSectorsPerFat);
    result = result + ((bpb.RootEntries * 32) / 512);
    
    if ((bpb.RootEntries * 32) % 512)
        ++result;
        
    result *= bpb.BytesPerSector; 

    return result;
} // get_fat32_offsets

__int64 get_fat_offsets (KFile& volume_handle)
{
    __int64 result = -1;
    
    NTSTATUS            status;
    FAT_BOOT_SECTOR     bootSector;
    LARGE_INTEGER       offset      = { 0 };
    ULONG               bytesRead   = 0;
    
    if (STATUS_SUCCESS != (status = volume_handle.read (&bootSector, sizeof(bootSector), &bytesRead, &offset)))
    {
        if (NULL != KLogger::Instance ().get ())
            KLogger::Instance ()->log (Severe, 0, L"VolumeSupport::get_fat_offsets (): read error = %08x", status);      
        return result;
    }
        
    FatBpb bpb (bootSector.bpb.ondiskBpb);
    
    result = bpb.ReservedSectors + (bpb.NumberOfFats * bpb.SectorsPerFat);
    result = result + ((bpb.RootEntries * 32) / 512);
    
    if ((bpb.RootEntries * 32) % 512)
        ++result;
        
    result *= bpb.BytesPerSector; 

    return result;
} // get_fat_offsets


//PIRP buildVolumeRequest (ULONG majorFunction, PDEVICE_OBJECT deviceObject, void* buffer, ULONG length, PLARGE_INTEGER startingOffset, KEvent* event, PIO_STATUS_BLOCK ioStatusBlock)
//{
//  PIRP irp = IoAllocateIrp (deviceObject->StackSize, FALSE);
//  kassert (NULL != irp);
//  if (NULL != irp)
//  {
//    irp->MdlAddress = IoAllocateMdl (buffer, length, FALSE, FALSE, NULL);
//    kassert (NULL != irp->MdlAddress);
//    if (NULL != irp->MdlAddress)
//    {
//      __try 
//      {
//        MmProbeAndLockPages (irp->MdlAddress, KernelMode, IoModifyAccess);
//      } 
//      __except (EXCEPTION_EXECUTE_HANDLER) 
//      {
//        IoFreeMdl (irp->MdlAddress);
//        IoFreeIrp (irp);
//        irp = NULL;
//        return irp;
//      }
//
//      irp->UserBuffer = buffer;
//      irp->UserEvent  = static_cast <KEVENT*> (event->GetSyncObject ());
//      irp->UserIosb   = ioStatusBlock;
//      irp->Tail.Overlay.Thread = PsGetCurrentThread ();  
//      
//      irp->RequestorMode = KernelMode;
//      
//      PIO_STACK_LOCATION ioStackLocation = IoGetNextIrpStackLocation (irp);
//      
//      ioStackLocation->MajorFunction = majorFunction;
//      ioStackLocation->MinorFunction = 0;
//      ioStackLocation->DeviceObject  = deviceObject;
//      
//      switch (majorFunction)
//      {
//        case IRP_MJ_READ:
//             irp->Flags                                  = IRP_READ_OPERATION | IRP_NOCACHE;
//             ioStackLocation->Parameters.Read.Length     = length;
//             ioStackLocation->Parameters.Read.ByteOffset = *startingOffset;
//             break;
//        case IRP_MJ_WRITE:
//             irp->Flags                                   = IRP_WRITE_OPERATION | IRP_NOCACHE;
//             ioStackLocation->Parameters.Write.Length     = length;
//             ioStackLocation->Parameters.Write.ByteOffset = *startingOffset;
//             break;     
//      }
//    } // if (NULL != pIrp->MdlAddress)
//    else
//    {
//      IoFreeIrp (irp);
//      irp = NULL;
//    }
//  }
//  return irp;
//} // buildVolumeRequest


} // namespace volume_support
