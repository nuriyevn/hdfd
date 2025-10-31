
#include "safevolume.h"
#include "volumerequestdispatcher.h "

#include "file_journal_volume.h"

using namespace kclass;
using namespace file_space;

file_journal_volume::file_journal_volume (
    const ptr_to_safe_volume& safe_volume, 
    const ptr_to_volume_request_dispatcher& volume_rq_dispatcher, 
    const ptr_to_file_clusters& file_clusters, 
    const wstring& journal_file_name
    )
    : m_safe_volume (safe_volume),
      m_volume_rq_dispatcher (volume_rq_dispatcher),
      m_file_clusters (file_clusters),
      m_volume_size (0),
      m_journal_file_name (journal_file_name),
      m_is_ready (0)
{
    kassert (true == IsValidSPtr (m_safe_volume));
    kassert (true == IsValidSPtr (m_volume_rq_dispatcher));
    kassert (true == IsValidSPtr (m_file_clusters));

    if (
           true == IsValidSPtr (m_safe_volume) 
        && true == IsValidSPtr (m_volume_rq_dispatcher)
        && true == IsValidSPtr (m_file_clusters)
       )
    {
        if (0 >= m_journal_file_name.size ())
            m_journal_file_name.assign (L"$udjour$.$$$");
        
        //file_clusters->sort ();
        for (file_space::file_clusters_t::iterator i = m_file_clusters->begin (); i != m_file_clusters->end (); ++i)
        {
            m_volume_size += (*i).m_size;
        }
        
        m_journal_file_path.append (m_safe_volume->getName ()).append (L"\\").append (m_journal_file_name);

        m_work_thread.SetThreadProc (&file_journal_volume::stub_workig_thread, thread_stub (this));
        m_work_thread.Create ();
DbgPrintMain(("\nfile_journal_volume::file_journal_volume (): volume is ready, size = %I64d\n", m_volume_size));
    }
    else
    {
DbgPrintMain(("\nfile_journal_volume::file_journal_volume (): volume is NOT ready\n"));
    }
} // file_journal_volume

file_journal_volume::~file_journal_volume ()
{

} // ~file_journal_volume

bool file_journal_volume::isOnline ()
{
    bool result = (
        true == m_is_ready.CompareExchange (1, 1)
        && m_safe_volume->isOnline ()
    );
    
    if (true == result)
    {
        LARGE_INTEGER safe_volume_size = m_safe_volume->getVolumeSize ();
        if (static_cast <unsigned __int64> (safe_volume_size.QuadPart) < m_volume_size)
        {
            m_volume_size = 0;
DbgPrintMain(("\nfile_journal_volume::isOnline (): ERROR base volume size is less journal volume size\n"));            
        }
    }
    
    return result;
} // isOnline
   
bool file_journal_volume::isReadyToDestroy () const
{
    if (true == IsValidSPtr (m_safe_volume))
        return m_safe_volume->isReadyToDestroy ();
        
    return true;    
} // isReadyToDestroy

const wstring& file_journal_volume::getName () const
{
//DbgPrintMain(("\nfile_journal_volume::getName: [0] \n"));
    
DbgPrintMain(("\nfile_journal_volume::getName: [x] name = %ws\n", m_journal_file_path.c_str ()));
    return m_journal_file_path;
}

void file_journal_volume::on_volume_ready () 
{
    m_is_ready.CompareExchange (0, 1);
} // on_volume_ready

NTSTATUS file_journal_volume::read (void* buffer, ULONG& numberOfBytesToRead, const LARGE_INTEGER& startingOffset, PIRP originalIrp)
{
    kassert (0 != m_volume_size);
//DbgPrintMain(("\nfile_journal_volume::read (): [0] read_size = %u\n", numberOfBytesToRead));        
    
    NTSTATUS         status      = STATUS_INSUFFICIENT_RESOURCES;
    unsigned __int64 file_offset = 0;
    unsigned __int64 proc_offset = startingOffset.QuadPart;
    ULONG            proc_size   = numberOfBytesToRead;
    ULONG            read_size   = 0;
    unsigned char*   buf         = static_cast <unsigned char*> (buffer);
    
    for (file_space::file_clusters_t::iterator i = m_file_clusters->begin (); i != m_file_clusters->end (); ++i)
    {
        file_cluster_info_t& fci = (*i);
        
        if (proc_offset >= file_offset && proc_offset < (file_offset + fci.m_size))
        { // read data from cluster
            LARGE_INTEGER op_offset;
            ULONG         op_size;
            ULONG         op_size_chk;
            
            op_offset.QuadPart = fci.m_offset + proc_offset - file_offset;
            op_size            = static_cast <ULONG> ((proc_size > (fci.m_size - (proc_offset - file_offset))) ? (fci.m_size - (proc_offset - file_offset)) : proc_size);
            op_size_chk        = op_size;

//DbgPrintMain(("file_journal_volume::read (): [1] read_size = %u, offset = %08x%08x\n", op_size, op_offset.HighPart, op_offset.LowPart));
            
            status = m_safe_volume->read (buf, op_size, op_offset, NULL/*originalIrp*/);
            if (STATUS_SUCCESS == status)
            {
                read_size += op_size;
                
                if (op_size_chk != op_size)
                    break;
                    
                buf         += op_size;
                proc_offset += op_size;
                proc_size    = (numberOfBytesToRead - read_size);
                
                if (read_size >= numberOfBytesToRead)
                    break;
            }
            else
            {
                break;
            }
        } // if (...)
        
        file_offset += fci.m_size;
    } // for (...)
    
    numberOfBytesToRead = read_size;

//DbgPrintMain(("file_journal_volume::read (): [x] status = %08x, read_size = %u\n", status, read_size));
    kassert (STATUS_SUCCESS == status);
    
    return status;
} // read

NTSTATUS file_journal_volume::write (void* buffer, ULONG& numberOfBytesToWrite, const LARGE_INTEGER& startingOffset, PIRP originalIrp)
{
    kassert (0 != m_volume_size);
//DbgPrintMain(("\nfile_journal_volume::write (): [0] write_size = %u, offset = %08x%08x\n", numberOfBytesToWrite, startingOffset.HighPart, startingOffset.LowPart));

    NTSTATUS         status      = STATUS_INSUFFICIENT_RESOURCES;
    unsigned __int64 file_offset = 0;
    unsigned __int64 proc_offset = startingOffset.QuadPart;
    ULONG            proc_size   = numberOfBytesToWrite;
    ULONG            write_size  = 0;
    unsigned char*   buf         = static_cast <unsigned char*> (buffer);
    
    for (file_space::file_clusters_t::iterator i = m_file_clusters->begin (); i != m_file_clusters->end (); ++i)
    {
        file_cluster_info_t& fci = (*i);
        
        if (proc_offset >= file_offset && proc_offset < (file_offset + fci.m_size))
        { // read data from cluster
            LARGE_INTEGER op_offset;
            ULONG         op_size;
            ULONG         op_size_chk;
            
            op_offset.QuadPart = fci.m_offset + proc_offset - file_offset;
            op_size            = static_cast <ULONG> ((proc_size > (fci.m_size - (proc_offset - file_offset))) ? (fci.m_size - (proc_offset - file_offset)) : proc_size);
            op_size_chk        = op_size;

//DbgPrintMain(("file_journal_volume::write (): [1] write_size = %u, offset = %08x%08x\n", op_size, op_offset.HighPart, op_offset.LowPart));

            status = m_safe_volume->write (buf, op_size, op_offset, NULL/*originalIrp*/);
            if (STATUS_SUCCESS == status)
            {
                write_size += op_size;
                
                if (op_size_chk != op_size)
                    break;
                    
                buf         += op_size;
                proc_offset += op_size;
                proc_size    = (numberOfBytesToWrite - write_size);
                
                if (write_size >= numberOfBytesToWrite)
                    break;
            }
            else
            {
                break;
            }
        } // if (...)
        
        file_offset += fci.m_size;
    } // for (...)
    
    numberOfBytesToWrite = write_size;
    
//DbgPrintMain(("file_journal_volume::write (): [x] status = %08x, write_size = %u\n", status, write_size));    
    kassert (STATUS_SUCCESS == status);

    return status;
} // write
            
NTSTATUS file_journal_volume::flush (IN PIRP originalIrp)
{
    kassert (true == IsValidSPtr (m_safe_volume));

#pragma message (__WARNING__ "TODO - file_journal_volume::flush ()")    

    //if (true == IsValidSPtr (m_safe_volume))
    //    m_safe_volume->flush (originalIrp);
    //
    //return STATUS_INSUFFICIENT_RESOURCES;
    return STATUS_SUCCESS;
} // flush
            
LARGE_INTEGER file_journal_volume::getVolumeSize () const
{
    kassert (true == IsValidSPtr (m_safe_volume));
    
    LARGE_INTEGER result = { 0 };
    
    if (true == IsValidSPtr (m_safe_volume))
        result.QuadPart = m_volume_size;
    
    return result;
} // getVolumeSize

ULONG file_journal_volume::getBytesPerSector () const
{
    kassert (true == IsValidSPtr (m_safe_volume));
    
    if (true == IsValidSPtr (m_safe_volume))
        return m_safe_volume->getBytesPerSector (); //Look at SafeVolume::getBytesPerSector(). This is already changed according to ADVANCED_DISK_FORMAT
    
    return 0;
} // getBytesPerSector

void file_journal_volume::stub_workig_thread (thread_stub& _this)
{
    _this.m_this->workig_thread ();
} // stub_workig_thread


namespace IFS {

extern "C" {

//#pragma warning(disable: 4005)  // macro redefinition
//#include <ntifs.h> 
//#pragma warning(default: 4005)

typedef struct {

    ULONG UsnSourceInfo;
    HANDLE VolumeHandle;
    ULONG HandleInfo;

} MARK_HANDLE_INFO, *PMARK_HANDLE_INFO;

#define USN_SOURCE_DATA_MANAGEMENT          (0x00000001)

#define MARK_HANDLE_PROTECT_CLUSTERS        (0x00000001)

NTSYSCALLAPI
NTSTATUS
NTAPI
NtFsControlFile(
    IN HANDLE FileHandle,
    IN HANDLE Event OPTIONAL,
    IN PIO_APC_ROUTINE ApcRoutine OPTIONAL,
    IN PVOID ApcContext OPTIONAL,
    OUT PIO_STATUS_BLOCK IoStatusBlock,
    IN ULONG FsControlCode,
    IN PVOID InputBuffer OPTIONAL,
    IN ULONG InputBufferLength,
    OUT PVOID OutputBuffer OPTIONAL,
    IN ULONG OutputBufferLength
    );

NTSYSAPI
NTSTATUS
NTAPI
ZwWaitForSingleObject(
    IN HANDLE Handle,
    IN BOOLEAN Alertable,
    IN PLARGE_INTEGER Timeout OPTIONAL
    );

#define FSCTL_MARK_HANDLE               CTL_CODE(FILE_DEVICE_FILE_SYSTEM, 63, METHOD_BUFFERED, FILE_ANY_ACCESS)

} // extern "C" {

} // namespace IFS {

void file_journal_volume::workig_thread ()
{
    LARGE_INTEGER timeout;

    if (true == IsValidSPtr (m_safe_volume) && true == IsValidSPtr (m_volume_rq_dispatcher))
    {
        //
        // wait for base volume online
        //
        do
        {
            timeout.QuadPart = 5I64 * ((10I64*1000I64)*1000I64); // (60 * 1) second
            timeout.QuadPart = -timeout.QuadPart;

            m_sync_work_thread.Wait (&timeout);
        }
        while (false == m_is_ready.CompareExchange (1, 1) || false == m_safe_volume->isOnline ());
        
        m_volume_rq_dispatcher->onVolumeReady ();  
        
        //
        // lock journal file
        //
        
//        wstring volume_name;
        
//        m_safe_volume->getTargetDeviceName (volume_name);
//        m_journal_file_path.append (volume_name).append (L"\\").append (m_journal_file_name);
        
DbgPrintMain(("\nfile_journal_volume::workig_thread (): journal file name %ws\n", m_journal_file_path.c_str ()));
        
        NTSTATUS status = STATUS_SUCCESS;
        
        for (int i = 0; i < 60; ++i)
        {
            NTSTATUS status = 
                m_journal_file.create (
                    m_journal_file_path.c_str (), 
                    NULL, 
                    FILE_READ_ACCESS, 
                    OBJ_CASE_INSENSITIVE, 
                    FILE_ATTRIBUTE_NORMAL, 
                    0, // sharing
                    FILE_OPEN,
                    FILE_SYNCHRONOUS_IO_NONALERT,
                    NULL
                );
            kassert (STATUS_SUCCESS == status);
            if (STATUS_SUCCESS == status)
                break;    
            else
                DbgPrintMain(("\nfile_journal_volume::workig_thread (): ERROR journal file creation: %08x\n", status));
            
            timeout.QuadPart = 15I64 * ((10I64*1000I64)*1000I64); // (60 * 1) second
            timeout.QuadPart = -timeout.QuadPart;

            m_sync_work_thread.Wait (&timeout);
        } // for (...)
        
        
        if (STATUS_SUCCESS != status)
            KLogger::Instance ()->log (Severe, 0, L"Error locking journal file: %s, status = %08x", m_journal_file_path.c_str (),  status);
        else
            KLogger::Instance ()->log (Severe, 0, L"Success locking journal file: %s", m_journal_file_path.c_str ());
        
        
        //
        // protect journal file from defragmentation
        //
        
        status = 
            m_safe_volume_file.create (
                m_safe_volume->getName ().c_str (), //volume_name.c_str (), 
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
        if (STATUS_SUCCESS == status)
        {
            IO_STATUS_BLOCK  io_status;
            IFS::MARK_HANDLE_INFO handle_info;
            
            handle_info.UsnSourceInfo = USN_SOURCE_DATA_MANAGEMENT;
            handle_info.VolumeHandle  = m_safe_volume_file.handle ();
            handle_info.HandleInfo    = MARK_HANDLE_PROTECT_CLUSTERS;
            
            status = 
                IFS::NtFsControlFile ( 
                    m_journal_file.handle (),
                    NULL,                   // optional
                    NULL,                   // optional
                    NULL,                   // optional
                    &io_status, 
                    FSCTL_MARK_HANDLE,
                    &handle_info,           // optional
                    sizeof (handle_info),
                    NULL,                   // optional
                    0
                );
            kassert (STATUS_SUCCESS == status || STATUS_PENDING == status);
            if (STATUS_PENDING == status) 
            {
DbgPrintMain(("\nfile_journal_volume::workig_thread (): STATUS_PENDING on send fs_control code for protect journal file from defrag\n"));                        
                status = IFS::ZwWaitForSingleObject (m_journal_file.handle (), FALSE, NULL);
                kassert (STATUS_SUCCESS == status);
                if (STATUS_SUCCESS == status)
                    status = io_status.Status;
                    
                kassert (STATUS_SUCCESS == status);
            } // if (STATUS_PENDING == status) 
        } // if (STATUS_SUCCESS == status)
        
        if (STATUS_SUCCESS != status)
            KLogger::Instance ()->log (Severe, 0, L"Error protect journal file from defragmentation: status = %08x", status);
        else    
            KLogger::Instance ()->log (Severe, 0, L"Success protect journal file from defragmentation");
    } // if (...)
    
    KLogger::Instance ()->log (Severe, L"end workig_thread");
} // workig_thread
