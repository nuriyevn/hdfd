//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     ijournal.h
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

#ifndef _KERNEL_MODE_UD_IJOURNAL_H_
 #define _KERNEL_MODE_UD_IJOURNAL_H_

#if (_USER_MODE_ || _CONSOLE || _WINDOWS)
 #include "tests.h"
 
 using namespace tests;
#else
 #include <kclass/kbase.h>
 #include "../../../kernelmode/source/undoabledisk/ihistory.h"
using namespace kclass;
#endif  


class IJournal;
class IHistory;
//******************************************************************//

class IJournal : protected IHistory
{
  //
  // type definitions
  //
  public:
   typedef s_ptr<IJournal>                 PtrToIJournal;
   
  //
  // methods
  //
  public:
   virtual bool      isReady ()                           = 0;
   
   virtual LARGE_INTEGER systemSize () const              = 0;
   
   virtual LARGE_INTEGER size () const                    = 0;
   virtual LARGE_INTEGER freeSize () const                = 0;
                                                          
   virtual bool      continueJournal ()                   = 0;
   virtual bool      commit ()                            = 0;
   virtual bool      rollback ()                          = 0;
#ifdef __SHRINK_LIMITED__
   virtual NTSTATUS  shrink (unsigned long long& shrink_size) { return true;};
   virtual void		 debug (unsigned long long& bits_offset,  
	   unsigned long long& addr_offset) {};
#endif
   
   virtual NTSTATUS  read (void* buffer, ULONG& numberOfBytesToRead, const LARGE_INTEGER& startingOffset, PIRP originalIrp)   = 0;
   virtual NTSTATUS  write (void* buffer, ULONG& numberOfBytesToWrite, const LARGE_INTEGER& startingOffset, PIRP originalIrp) = 0;
   
   virtual          ~IJournal () {};      
                                                    
  protected:
                     IJournal () {};

  private:
   IJournal (const IJournal& /*right*/) {};
   IJournal& operator= (const IJournal& /*right*/) { return *this; };

  private:

  //
  // data
  //
  public:
  protected:
  private:
}; // IJournal

#endif // _KERNEL_MODE_UD_IJOURNAL_H_


