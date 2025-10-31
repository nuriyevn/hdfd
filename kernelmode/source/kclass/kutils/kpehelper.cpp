
#include "kpehelper.h"

namespace kclass {

void*                      get_section_ptr (void* module_base, int directory_index);
PIMAGE_RESOURCE_DATA_ENTRY scan_resource_directory (DWORD* ids, PIMAGE_RESOURCE_DIRECTORY resource_dir, void* resource_dir_base, DWORD resource_type, int level);
PIMAGE_RESOURCE_DATA_ENTRY scan_resource_entry (DWORD* ids, PIMAGE_RESOURCE_DIRECTORY_ENTRY resource_dir_entry, void* resource_base, int level);

PIMAGE_RESOURCE_DATA_ENTRY find_resource (DWORD res_type, DWORD res_id, void* module_base)
{
    PIMAGE_RESOURCE_DIRECTORY resource_dir = (PIMAGE_RESOURCE_DIRECTORY) get_section_ptr (module_base, IMAGE_DIRECTORY_ENTRY_RESOURCE);
    
    if (NULL == resource_dir)
        return NULL;
        
    PIMAGE_RESOURCE_DIRECTORY_ENTRY resource_dir_entry  = (PIMAGE_RESOURCE_DIRECTORY_ENTRY) (resource_dir + 1);
    PIMAGE_RESOURCE_DATA_ENTRY      resource_data_entry = NULL;
    DWORD                           ids [3]             = { 0, res_type, res_id };
    int                             level               = 0;
    
    resource_data_entry = scan_resource_directory (ids, resource_dir, resource_dir, 0, level);
    
    return resource_data_entry;
} // find_resource

void* get_section_ptr (void* module_base, int directory_index)
{
    void*                    result_section_ptr = NULL;
    
    PIMAGE_DOS_HEADER        dos_header = (PIMAGE_DOS_HEADER) module_base;
    PIMAGE_NT_HEADERS        nt_header  = 0;
    PIMAGE_DATA_DIRECTORY    data_dir   = 0;
    
    if (dos_header->e_magic != IMAGE_DOS_SIGNATURE)
        return result_section_ptr;
    
    nt_header = (PIMAGE_NT_HEADERS)(((char *) dos_header) + dos_header->e_lfanew);
    if (nt_header->Signature != IMAGE_NT_SIGNATURE)
        return result_section_ptr;
    
    data_dir           = &nt_header->OptionalHeader.DataDirectory[directory_index];
    
    if (0 != data_dir->VirtualAddress && 0 != data_dir->Size)
        result_section_ptr = data_dir->VirtualAddress + (unsigned char*) module_base;
            
    return result_section_ptr;
} // get_section_ptr

PIMAGE_RESOURCE_DATA_ENTRY scan_resource_directory (DWORD* ids, PIMAGE_RESOURCE_DIRECTORY resource_dir, void* resource_dir_base, DWORD resource_type, int level)
{
    if (2 < level || ids [level] != resource_type)
        return NULL;
    
    PIMAGE_RESOURCE_DIRECTORY_ENTRY resource_dir_entry  = (PIMAGE_RESOURCE_DIRECTORY_ENTRY) (resource_dir + 1);
    PIMAGE_RESOURCE_DATA_ENTRY      resource_data_entry = NULL;
    
    for (UINT i=0; i < resource_dir->NumberOfNamedEntries && NULL == resource_data_entry; ++i, ++resource_dir_entry)
    {
        resource_data_entry = scan_resource_entry (ids, resource_dir_entry, resource_dir_base, level);
    }    
    
    if (NULL != resource_data_entry)
        return resource_data_entry;

    for (UINT i=0; i < resource_dir->NumberOfIdEntries && NULL == resource_data_entry; ++i, ++resource_dir_entry)
    {
        resource_data_entry = scan_resource_entry (ids, resource_dir_entry, resource_dir_base, level);
    }    
    
    return resource_data_entry;
} // scan_resource_directory


PIMAGE_RESOURCE_DATA_ENTRY scan_resource_entry (DWORD* ids, PIMAGE_RESOURCE_DIRECTORY_ENTRY resource_dir_entry, void* resource_base, int level)
{
    if (resource_dir_entry->OffsetToData & IMAGE_RESOURCE_DATA_IS_DIRECTORY)
    {
        return scan_resource_directory (
            ids,
            (PIMAGE_RESOURCE_DIRECTORY) ((resource_dir_entry->OffsetToData & 0x7FFFFFFF) + (unsigned char*) resource_base),
            resource_base, 
            resource_dir_entry->Name,
            ++level
        );
    }
        
    return (PIMAGE_RESOURCE_DATA_ENTRY) ((unsigned char*) resource_base + resource_dir_entry->OffsetToData);
} // scan_resource_entry


} // namespace kclass 
