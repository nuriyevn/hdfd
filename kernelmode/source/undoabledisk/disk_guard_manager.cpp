
#include "disk_guard_manager.h"

#include <kclass/kiomanagerobjects.h>
#include <kclass/kutils.h>
#include <kclass/klogging.h> 

#pragma warning(push, 3)
#include <ntddvol.h>
#pragma warning(pop)


using namespace kclass;
using namespace std;

using kclass::sguard::scope_guard;
using kclass::sguard::make_guard;


disk_guard_manager::disk_guard_manager ()
{

} // disk_guard_manager

disk_guard_manager::~disk_guard_manager ()
{

} // disk_guard_manager

void disk_guard_manager::add_volume (const wstring& volume_link_name, const wstring& volume_device_name)
{
    wstring volume_link_name1 (volume_link_name);
    
    transform (volume_link_name1.begin (), volume_link_name1.end (), volume_link_name1.begin (), tolower ());

    kassert (wstring::npos != volume_link_name1.find (L"partition"));
    if (wstring::npos == volume_link_name1.find (L"partition"))
        return;
    
    wstring disk_link_name;
    
    disk_link_name.append (volume_link_name1.begin (), volume_link_name1.begin () + volume_link_name1.find (L"partition"));
    disk_link_name.append (L"partition0");

DbgPrintMain ((
    "\ndisk_guard_manager::add_volume (): "
    "\n    vln = %ws"
    "\n    vdn = %ws"
    "\n    dln = %ws",
    volume_link_name.c_str (),
    volume_device_name.c_str (),
    disk_link_name.c_str ()
));    

    {
        KLocker locker (&m_sync);

        m_disk_name_resolver [volume_device_name] = disk_link_name;
    }
} // add_volume

void disk_guard_manager::create_guard (const wstring& volume_device_name)
{
    KLocker locker (&m_sync);

    disk_name_resolver_t::const_iterator i = m_disk_name_resolver.find (volume_device_name);
    if (i == m_disk_name_resolver.end ())
    {
DbgPrintMain (("\ndisk_guard_manager::create_guard (): volume not found (%ws)", volume_device_name.c_str ()));
        return;
    }
    
    const wstring&              disk_link_name  = (*i).second;
    disk_guard_set_t::iterator  j               = m_guards.find (disk_link_name);
    
    if (j != m_guards.end ())
    {
DbgPrintMain (("\ndisk_guard_manager::create_guard (): disk guard already created (%ws)", disk_link_name.c_str ()));
        return;
    }

DbgPrintMain (("\ndisk_guard_manager::create_guard (): start of creation disk guard (%ws)", disk_link_name.c_str ()));
    
    wstring disk_device_name = KQuerySymLinkTargetName (disk_link_name);
    transform (disk_device_name.begin (), disk_device_name.end (), disk_device_name.begin (), tolower ());

    PDEVICE_OBJECT disk_device = (PDEVICE_OBJECT) KGetObject (disk_device_name.c_str ());
    if (NULL == disk_device)
    {
DbgPrintMain (("\ndisk_guard_manager::create_guard (): get disk device error (%ws)", disk_device_name.c_str ()));
        return;
    }
    
    ptr_to_disk_guard disk_guard (
        new DiskGuard (
            KRequestHandler::PtrToKRequestDispatcher (KDriver::Instance ()), 
            disk_device
        )
    );

    if (
        true == IsValidSPtr (disk_guard)
        && true == KDriver::Instance ()->getHandlerResolver ()->addHandler (KHandlerResolver::PtrToKRequestHandler (disk_guard), static_cast <PDEVICE_OBJECT> (disk_guard->systemObject ()))   
        && true == disk_guard->attach ()
       ) 
    {
        m_guards [disk_link_name] = disk_guard;
        
        if (true == IsValidSPtr (KLogger::Instance ()))
            KLogger::Instance ()->log (Severe, 0, L"disk_guard_manager::create_guard (): create disk guard SUCCESS (%ws)", disk_link_name.c_str ());
    }
    else
    {
        if (true == IsValidSPtr (disk_guard))
            KDriver::Instance ()->getHandlerResolver ()->removeHandler (static_cast <PDEVICE_OBJECT> (disk_guard->systemObject ()));

        if (true == IsValidSPtr (KLogger::Instance ()))
            KLogger::Instance ()->log (Severe, 0, L"disk_guard_manager::create_guard (): create disk guard ERROR (%ws)", disk_link_name.c_str ());
    }
} // create_guard

disk_guard_manager::ptr_to_disk_guard disk_guard_manager::get_disk_guard (const wstring& volume_device_name) const
{
    KLocker locker (&m_sync);

    disk_name_resolver_t::const_iterator i = m_disk_name_resolver.find (volume_device_name);
    if (i == m_disk_name_resolver.end ())
    {
DbgPrintMain (("\ndisk_guard_manager::get_disk_guard (): volume not found (%ws)", volume_device_name.c_str ()));
        return ptr_to_disk_guard (NULL);
    }
    
    const wstring&                      disk_link_name  = (*i).second;
    disk_guard_set_t::const_iterator    j               = m_guards.find (disk_link_name);
    
    if (j == m_guards.end ())
    {
DbgPrintMain (("\ndisk_guard_manager::get_disk_guard (): disk guard is not created (%ws)", disk_link_name.c_str ()));
        return ptr_to_disk_guard (NULL);
    }
    
    return (*j).second;
} // get_disk_guard
