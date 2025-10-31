#include <windows.h>

/*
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

        volumeGeometry = ptr_to_disk_geometry_ex 
			(reinterpret_cast <DISK_GEOMETRY_EX*> (new unsigned char [size]));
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
*/
DWORD _DeviceIoControl (PSTORAGE_ACCESS_ALIGNMENT_DESCRIPTOR paaDescriptor)
{
	HANDLE hFile = CreateFile (L"\\\\.\\PhysicalDrive0", STANDARD_RIGHTS_READ , FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	if (INVALID_HANDLE_VALUE == hFile)
	{
		//Klogger
		MessageBox (NULL, L"CreateFile Failed ", L"DiskSectorFormat.lib", MB_OK);
		return GetLastError ();
	}

	STORAGE_PROPERTY_QUERY Query;
	ZeroMemory (&Query, sizeof(STORAGE_PROPERTY_QUERY));

	Query.PropertyId = StorageAccessAlignmentProperty;
	Query.QueryType  = PropertyExistsQuery;
	Query.AdditionalParameters[0] = (BYTE)0;

	STORAGE_DESCRIPTOR_HEADER storageDescriptorHeader;
	ZeroMemory (&storageDescriptorHeader, sizeof(STORAGE_DESCRIPTOR_HEADER));

	DWORD dwBytesReturned = 0;
	BOOL result = ::DeviceIoControl (
		hFile,
		IOCTL_STORAGE_QUERY_PROPERTY, 
		(void*)&Query, 
		sizeof(STORAGE_PROPERTY_QUERY),
		(void*)paaDescriptor,
		0,
		(LPDWORD)&dwBytesReturned,
		NULL
		);

	if (result == FALSE)
	{
		MessageBox (NULL, L"Preliminary call Storage_query_property using DeviceIoControl failed", L"DiskSectorFormat.lib", MB_OK);
		return GetLastError ();
	}

	Query.QueryType = PropertyStandardQuery;
	
	result = ::DeviceIoControl (
		hFile,
		IOCTL_STORAGE_QUERY_PROPERTY,
		(void*)&Query,
		sizeof(STORAGE_PROPERTY_QUERY),
		(void*)paaDescriptor,
		sizeof(STORAGE_ACCESS_ALIGNMENT_DESCRIPTOR),
		(LPDWORD)&dwBytesReturned,
		NULL		
		);
	if (result ==FALSE)
	{
		MessageBox (NULL, L"Call Storage_query_property using DeviceIoControl failed", L"DiskSectorFormat.lib", MB_OK);
		return GetLastError ();
	}

	return 0;
}

int main()
{
	wchar_t volume_name[] = L"\Device\HarddiskVolume1";
	
	STORAGE_ACCESS_ALIGNMENT_DESCRIPTOR aaDescriptor = {0};
	DWORD dwRet = _DeviceIoControl (&aaDescriptor);
	return (int)dwRet;
}