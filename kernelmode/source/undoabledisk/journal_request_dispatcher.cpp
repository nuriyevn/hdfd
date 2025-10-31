//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     journal_request_dispatcher.cpp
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

#include "journal_request_dispatcher.h"

using namespace kclass; 

journal_request_dispatcher::journal_request_dispatcher (ptr_to_mask_table& mask_table)
    : m_mask_table (mask_table)
{
    
} // journal_request_dispatcher

journal_request_dispatcher::~journal_request_dispatcher ()
{

} // ~journal_request_dispatcher

bool journal_request_dispatcher::is_ready () const
{
    return (
        NULL != m_mask_table.get ()
        && true == m_mask_table->is_ready ()
    );
} // is_ready

NTSTATUS journal_request_dispatcher::read (journal_request_executor& request_executor, void* buffer, ULONG& numberOfBytesToRead, const LARGE_INTEGER& startingOffset, PIRP originalIrp)
{
    NTSTATUS                  status = STATUS_INSUFFICIENT_RESOURCES;
    request_info_t*           _request_info = new request_info_t (request_type_read, numberOfBytesToRead, startingOffset);
    
    if (NULL == _request_info)
        return status;
    
    request_info_t&           request_info = *_request_info;
//    request_info_t            request_info (request_type_read, numberOfBytesToRead, startingOffset);

    ptr_to_mask_window mask_window = acquire_mask_window_internal (request_info);

    if (NULL != mask_window.get () && true == mask_window->load ())
        status = request_executor.do_read (mask_window, buffer, numberOfBytesToRead, startingOffset, originalIrp);

    release_mask_window_internal (request_info, mask_window);

    delete _request_info;

    return status;
} // read

NTSTATUS journal_request_dispatcher::write (journal_request_executor& request_executor, void* buffer, ULONG& numberOfBytesToWrite, const LARGE_INTEGER& startingOffset, PIRP originalIrp)
{
    NTSTATUS                  status = STATUS_INSUFFICIENT_RESOURCES;
    request_info_t*           _request_info = new request_info_t (request_type_write, numberOfBytesToWrite, startingOffset);
    
    if (NULL == _request_info)
        return status;
    
    request_info_t&           request_info = *_request_info;
//    request_info_t            request_info (request_type_write, numberOfBytesToWrite, startingOffset);

    ptr_to_mask_window mask_window = acquire_mask_window_internal (request_info);
    
    if (NULL != mask_window.get () && true == mask_window->load ())
        status = request_executor.do_write (mask_window, buffer, numberOfBytesToWrite, startingOffset, originalIrp);
    
    release_mask_window_internal (request_info, mask_window);

    delete _request_info;    
    
    return status;
} // write

NTSTATUS journal_request_dispatcher::acquire_mask_window (request_type_t request_type, ULONG size, const LARGE_INTEGER& disk_offset, request_info_t*& _request_info, ptr_to_mask_window& mask_window)
{
    NTSTATUS                  status = STATUS_INSUFFICIENT_RESOURCES;
    
    _request_info = new request_info_t (request_type, size, disk_offset);
    
    if (NULL == _request_info)
        return status;
        
    mask_window = acquire_mask_window_internal (*_request_info);

    if (NULL != mask_window.get () && true == mask_window->load ())
    {
        status = STATUS_SUCCESS;
    }
    else
    {
        release_mask_window_internal (*_request_info, mask_window);
        delete _request_info;
    }
    
    return status;
} // acquire_mask_window

void journal_request_dispatcher::release_mask_window (const request_info_t* request_info, ptr_to_mask_window& mask_window)
{
    if (NULL == request_info || NULL == mask_window.get ())
        return;
        
    release_mask_window_internal (*request_info, mask_window);
    delete request_info;
} // release_mask_window_internal

//NTSTATUS journal_request_dispatcher::query_read_block_info (block_info_t& block)
//{
//    NTSTATUS                  status = STATUS_INSUFFICIENT_RESOURCES;
//    request_info_t*           _request_info = new request_info_t (request_type_read, block.m_size, block.m_diskOffset);
//    
//    if (NULL == _request_info)
//        return status;
//    
//    request_info_t&           request_info = *_request_info;
////    request_info_t            request_info (request_type_read, numberOfBytesToRead, startingOffset);
//
//    ptr_to_mask_window mask_window = acquire_mask_window (request_info);
//
//    if (NULL != mask_window.get () && true == mask_window->load ())
//        status = mask_window->query_read_block_info (block);
//
//    release_mask_window (request_info, mask_window);
//
//    delete _request_info;
//
//    return status;
//} // query_read_block_info

bool journal_request_dispatcher::is_crossed (const request_info_t& request_info1, const request_info_t& request_info2)
{
    unsigned __int64 start_index1  = request_info1.m_offset;
    unsigned __int64 sector_count1 = request_info1.m_size;
    
    unsigned __int64 start_index2  = request_info2.m_offset;
    unsigned __int64 sector_count2 = request_info2.m_size;
    
    if ( 
           (start_index1 <= start_index2 && (start_index1 + sector_count1) > start_index2)
        || (start_index2 <= start_index1 && (start_index2 + sector_count2) > start_index1)
       )
       return true;
       
    return false;   
} // is_crossed

ptr_to_mask_window journal_request_dispatcher::acquire_mask_window_internal (const request_info_t& request_info)
{
    sync_guard locker (m_queue_sync);
    
    ptr_to_mask_window mask_window;
    bool               busy = true;

    m_request_queue.push_front (&request_info);
    
//#ifdef _DEBUG
//if (3 <= m_request_queue.size ())
//    DbgPrintMain (("\njournal_request_dispatcher::acquire_mask_window_internal (): request_queue size = %d\n", m_request_queue.size ()));
//#endif 
    while (true)
    {
        busy = is_busy (request_info);
        
        if (false == busy)
        {
            mask_window = m_mask_table->acquire_mask_window (request_info.m_offset, request_info.m_size);
//#ifdef _DEBUG        
//            if (NULL == mask_window.get ())
//            {
//                DbgPrintMain (("\njournal_request_dispatcher::acquire_mask_window_internal (): request_queue size = %d\n", m_request_queue.size ()));
//                for (request_queue_t::reverse_iterator i = m_request_queue.rbegin (); i != m_request_queue.rend (); ++i)
//                {
//                    DbgPrintMain (("\njournal_request_dispatcher::acquire_mask_window_internal ()[%08x]: t = %d, do = %I64d, ds = %d\n", &request_info, (*i)->m_request_type, (*i)->m_offset, (*i)->m_size));
//                }
//            }
//#endif         
            if (NULL != mask_window.get ())
                break;
        }

        m_queue_sync.wait ();
    } // while (true == busy)

    return mask_window;
} // acquire_mask_window_internal

void journal_request_dispatcher::release_mask_window_internal (const request_info_t& request_info, ptr_to_mask_window& mask_window)
{
    sync_guard locker (m_queue_sync);
    
    m_request_queue.remove (&request_info);
    
    if (NULL != mask_window.get ())
        m_mask_table->release_mask_window (mask_window);
    
    m_queue_sync.notifyAll ();
} // release_mask_window_internal

bool journal_request_dispatcher::is_busy (const request_info_t& request_info)
{
    bool busy = true;
    
    for (request_queue_t::reverse_iterator i = m_request_queue.rbegin (); i != m_request_queue.rend (); ++i)
    {
        if ((*i) == &request_info)
        {
            busy = false;
            break;
        }

        // check busy
        if (true == is_crossed (request_info, *(*i)))
        {
            if (request_type_write == request_info.m_request_type || request_type_write == (*i)->m_request_type)
            {
DbgPrintMain (("\njournal_request_dispatcher::is_busy ()[1][%08x]: busy = true\n", &request_info));
                busy = true;
                break;
            }
        }
        
        mask_table::cross_type_t 
            mask_cross_type = 
                m_mask_table->get_cross_type (
                    (*i)->m_offset, (*i)->m_size,
                    request_info.m_offset, request_info.m_size
                );
        if (mask_table::cross_type_external == mask_cross_type)
        {
DbgPrintMain (("\njournal_request_dispatcher::is_busy ()[2][%08x]: busy = true\n", &request_info));
            busy = true;
            break;
        }
    } // for (...)
    
    return busy;
} // is_busy