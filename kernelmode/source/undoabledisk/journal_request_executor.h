//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     journal_request_executor.h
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

#ifndef _kernel_mode_journal_request_executor_h_
 #define _kernel_mode_journal_request_executor_h_

#include <kclass/kbase.h>
 
#include "mask_window.h"

class journal_request_executor;
//******************************************************************//

class journal_request_executor
{
  //
  // type definitions
  //
  public:
   
  //
  // methods
  //
  public:
   virtual NTSTATUS  do_read (ptr_to_mask_window& mask_window, void* buffer, ULONG& numberOfBytesToRead, const LARGE_INTEGER& startingOffset, PIRP originalIrp)   = 0;
   virtual NTSTATUS  do_write (ptr_to_mask_window& mask_window, void* buffer, ULONG& numberOfBytesToWrite, const LARGE_INTEGER& startingOffset, PIRP originalIrp) = 0;
   
   virtual          ~journal_request_executor () {};      
                                                    
  protected:
                     journal_request_executor () {};

  private:
   journal_request_executor (const journal_request_executor& right) {};
   journal_request_executor& operator= (const journal_request_executor& right) { return *this; };

  private:

  //
  // data
  //
  public:
  protected:
  private:
}; // journal_request_executor

#endif // _kernel_mode_journal_request_executor_h_


