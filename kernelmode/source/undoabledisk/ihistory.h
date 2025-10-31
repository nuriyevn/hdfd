//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 2013  nn
//  
// Module Name:
//  
//     ihistory.h
//  
// Abstract:
//    Note: This is an abstract class which, not an interface.
// Author:
//  
//    nn (mailto: nuriyevn@gmail.com) Sat Dec  2 12:13:34 2013
//  
// Revision History:
//  
////

#ifndef _KERNEL_MODE_UD_IHISTORY_H_
 #define _KERNEL_MODE_UD_IHISTORY_H_
#if (_USER_MODE_ || _CONSOLE || _WINDOWS)
 #include "test.h"
 using namespace tests;
#else

 #include <kclass/kbase.h>
 #include "journal_volume.h"
 #include "safevolume.h"
using namespace kclass;
 
#endif

class IHistory;
class IJournal;

class IHistory 
{
  //type definitions
  public:
	  typedef s_ptr<journal_volume>			ptr_to_journal_volume;
	  typedef s_ptr<SafeVolume>				ptr_to_safe_volume;
	  typedef s_ptr<IHistory>				PtrToIHistory;
	  typedef s_ptr<IJournal>				PtrToIJournal;
  // methods
  public:
	  virtual bool initHistories(
				  ptr_to_journal_volume& journal_volume,
				  ptr_to_safe_volume&		safe_volume,
				  const LARGE_INTEGER& sizeofSecondJournalGap) {return true;};
	  virtual LARGE_INTEGER		systemSize() const			= 0;
	  virtual LARGE_INTEGER		size() const				= 0;
	  virtual LARGE_INTEGER		freeSize() const			= 0;
	  virtual bool		isReady ()								= 0;
	  virtual bool		continueJournal()						= 0;
	  virtual bool		commit()								= 0;
	  virtual bool		rollback()								= 0;
	  
	  virtual NTSTATUS read (void* buffer, 
			ULONG& numberOfBytesToRead,
			const LARGE_INTEGER& startingOffset, PIRP originalIrp) = 0;
	
	  virtual NTSTATUS write (void* buffer, 
			ULONG& numberOfBytesToRead,
			const LARGE_INTEGER& startingOffset, PIRP originalIrp) = 0;

	  virtual bool rollbackToHistory (unsigned long historyIndex) { return true; };
	  virtual bool continueHistory () { return true;}
	  virtual bool commitAllHistory () { return true; }
	  virtual unsigned long  getHistorySystemSize () const { return 1; };
	  virtual unsigned long  getHistoryCounter ()  const {return 1; };
virtual ~IHistory () {};
// _TODO_ : make this protected methods unavailable in IJournal and its descendant.
  protected:
	  
	  
	  
	  virtual bool popHistory () { return true;}
	  virtual bool pushHistory (PtrToIJournal& m_journal,
		const LARGE_INTEGER& offsetToHistory,
		ptr_to_wchar_array& history_description
		) {return true;};

	  IHistory () {};
	  
  private:

	  IHistory (const IHistory& /*right*/) {};
	  IHistory& operator= (const IHistory& /*right*/) {return *this; };
		
  private:
  //data
  public:
  protected:
  private:
}; // IHistory

#endif // _KERNEL_MODE_UD_IHISTORY_H_