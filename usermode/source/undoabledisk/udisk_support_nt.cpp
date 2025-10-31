
#include "commonlib/nt_native_support.h"
#include "udisk_support_nt.h"

#include <ntddstor.h>
#include <ntdddisk.h>

namespace udisk { 
namespace NT {

void adjust_privilege ()
{
    BOOLEAN  old_privilege_state = FALSE;
    NTSTATUS privilege_status    = ::NT::RtlAdjustPrivilege (SE_MANAGE_VOLUME_PRIVILEGE, TRUE, FALSE, &old_privilege_state);
}

::HANDLE open_disk (const wchar_t* disk_name)
{
    ::HANDLE          disk_handle = NULL;
    
    OBJECT_ATTRIBUTES oa;
    UNICODE_STRING    uniFileName;
    IO_STATUS_BLOCK   io_status;

    RtlInitUnicodeString (&uniFileName, disk_name);
    InitializeObjectAttributes (&oa, &uniFileName, OBJ_CASE_INSENSITIVE, NULL, NULL);

    NTSTATUS nt_status = 
        NtCreateFile (
            &disk_handle, 
            GENERIC_READ | GENERIC_WRITE/*FILE_READ_ATTRIBUTES*/, 
            &oa,
            &io_status, 
            NULL,
            0, 
            FILE_SHARE_DELETE | FILE_SHARE_READ | FILE_SHARE_WRITE,
            FILE_OPEN, 
            0/*FILE_SYNCHRONOUS_IO_NONALERT*/,
            NULL, 
            NULL
        );
    
    if (STATUS_SUCCESS != nt_status)
        return NULL;
    
    return disk_handle;
} // open_disk

bool get_disk_id_by_storage_property (::HANDLE disk_handle, unsigned char* buffer, size_t& buffer_length)
{
    IO_STATUS_BLOCK           io_status;
    STORAGE_DESCRIPTOR_HEADER out_params_fake;
    STORAGE_PROPERTY_QUERY    in_params;
    ULONG                     length = static_cast <ULONG> (buffer_length);
    
    if (NULL == buffer)
    {
        buffer = reinterpret_cast<unsigned char*> (&out_params_fake);
        length = sizeof (out_params_fake);
    }
    
    io_status.Information = 0;
    io_status.Status      = 0;
    
    memset (&in_params, 0, sizeof (in_params));
        
    in_params.PropertyId = StorageDeviceProperty;
    in_params.QueryType  = PropertyStandardQuery;
    
    NTSTATUS nt_status = 
        NtDeviceIoControlFile (
            disk_handle, 
            NULL, 
            NULL, 
            NULL, 
            &io_status, 
            IOCTL_STORAGE_QUERY_PROPERTY, 
            &in_params, sizeof (in_params), 
            buffer, length
        );
        
    if (STATUS_PENDING == nt_status) 
        ::NT::NtWaitForSingleObject (disk_handle, TRUE, NULL); 
    
    nt_status = io_status.Status;
    
    if (nt_status != STATUS_SUCCESS && nt_status != STATUS_BUFFER_OVERFLOW) 
        return false;
                
    STORAGE_DESCRIPTOR_HEADER* out_params = reinterpret_cast<STORAGE_DESCRIPTOR_HEADER*> (buffer);
    buffer_length = out_params->Size;
    
    return true;
} // get_disk_id_by_storage_property

void get_storage_property_info (unsigned char* buffer, char*& serial_number, char*& product_revision, char*& product_id)
{
    STORAGE_DEVICE_DESCRIPTOR* out_params = reinterpret_cast<STORAGE_DEVICE_DESCRIPTOR*> (buffer);
    size_t                     offset2row = reinterpret_cast<unsigned char*> (&out_params->RawDeviceProperties) - buffer;
    
    if (offset2row <= out_params->SerialNumberOffset && out_params->SerialNumberOffset < out_params->Size)
        serial_number    = reinterpret_cast<char*> (&buffer [out_params->SerialNumberOffset]);
    if (offset2row <= out_params->ProductRevisionOffset && out_params->ProductRevisionOffset < out_params->Size)
        product_revision =  reinterpret_cast<char*> (&buffer [out_params->ProductRevisionOffset]);
    if (offset2row <= out_params->ProductIdOffset && out_params->ProductIdOffset < out_params->Size)
        product_id       = reinterpret_cast<char*> (&buffer [out_params->ProductIdOffset]);
} // get_storage_property_info

bool is_storage_property_serial_number_valid (unsigned char* buffer)
{
    STORAGE_DEVICE_DESCRIPTOR* out_params = reinterpret_cast<STORAGE_DEVICE_DESCRIPTOR*> (buffer);
    size_t                     offset2row = reinterpret_cast<unsigned char*> (&out_params->RawDeviceProperties) - buffer;
    
    return (offset2row <= out_params->SerialNumberOffset && out_params->SerialNumberOffset < out_params->Size);
} // is_storage_property_serial_number_valid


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
    UCHAR   bReserved[128];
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

bool get_disk_id_by_smart (::HANDLE disk_handle, unsigned char* buffer, size_t& buffer_length)
{
    if (NULL == buffer || (sizeof(SENDCMDOUTPARAMS) - 1 + 512) > buffer_length)
    {
        buffer_length = sizeof(SENDCMDOUTPARAMS) - 1 + 512;
        return true;
    }

    IO_STATUS_BLOCK   io_status;
    SENDCMDINPARAMS   in_params = { 0 };
    
    io_status.Information = 0;
    io_status.Status      = 0;

    in_params.cBufferSize                   = sizeof (in_params) - 1;
    in_params.bDriveNumber                  = 0; // not used???
    in_params.irDriveRegs.bFeaturesReg      = 0;
    in_params.irDriveRegs.bSectorCountReg   = 1;
    in_params.irDriveRegs.bSectorNumberReg  = 1;
    in_params.irDriveRegs.bCylLowReg        = 0;
    in_params.irDriveRegs.bCylHighReg       = 0;
    
    in_params.irDriveRegs.bCommandReg       = ID_CMD;
    in_params.irDriveRegs.bDriveHeadReg     = 0xA0 | ((in_params.bDriveNumber & 1) << 4);

    NTSTATUS nt_status = 
        NtDeviceIoControlFile (
            disk_handle, 
            NULL, 
            NULL, 
            NULL, 
            &io_status, 
            SMART_RCV_DRIVE_DATA, 
            &in_params, in_params.cBufferSize, 
            buffer, static_cast<ULONG> (buffer_length)
        );
        
    if (STATUS_PENDING == nt_status) 
        ::NT::NtWaitForSingleObject (disk_handle, TRUE, NULL); 
    
    nt_status = io_status.Status;
    
    if (nt_status != STATUS_SUCCESS) 
        return false;
        
    buffer_length = io_status.Information;
    
    return true;
} // get_disk_id_by_smart

void 
    get_smart_info (
        unsigned char*  buffer, 
        char*&          serial_number, 
        char*&          product_revision, 
        char*&          product_id,
        size_t&         serial_number_length,
        size_t&         product_revision_length,
        size_t&         product_id_length
    )
{  
    SENDCMDOUTPARAMS* out_params = reinterpret_cast<SENDCMDOUTPARAMS*> (buffer);    
    IDSECTOR*         id_sector  = reinterpret_cast<IDSECTOR*> (out_params->bBuffer);

    serial_number           = &id_sector->sSerialNumber[0];
    product_revision        = &id_sector->sFirmwareRev[0];
    product_id              = &id_sector->sModelNumber[0];

    serial_number_length    = sizeof (id_sector->sSerialNumber) / sizeof (id_sector->sSerialNumber[0]);
    product_revision_length = sizeof (id_sector->sFirmwareRev) / sizeof (id_sector->sFirmwareRev[0]);
    product_id_length       = sizeof (id_sector->sModelNumber) / sizeof (id_sector->sModelNumber[0]);

    transform_smart_string (serial_number, &serial_number[serial_number_length], serial_number);
    transform_smart_string (product_revision, &product_revision[product_revision_length], product_revision);
    transform_smart_string (product_id, &product_id[product_id_length], product_id);
} // get_smart_info

} // namespace NT {
} // namespace udisk { 