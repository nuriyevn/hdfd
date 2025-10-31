
#ifndef _KERNEL_MODE_PE_HELPER_H_
 #define _KERNEL_MODE_PE_HELPER_H_

#include "../kbase.h"

#pragma warning(push, 3)
#include "ntimage.h"
#pragma warning(pop)

namespace kclass {

PIMAGE_RESOURCE_DATA_ENTRY find_resource (DWORD res_type, DWORD res_id, void* module_base);
   
} // kclass

#endif //_KERNEL_MODE_UTILS_H_ 





