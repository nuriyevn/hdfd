#ifndef _kernel_mode_ud_mirror_history_h
#define _kernel_mode_ud_mirror_history_h

#include <kclass/kbase.h>

#include "ihistory.h"

#include "mirror_journal.h"
#include <list>

using namespace kclass;

class mirror_history;

class mirror_history : public IHistory
{
	//type definitions
public:
	typedef s_ptr<mirror_history>		ptr_to_mirror_history;
	typedef s_ptr<mirror_journal>       ptr_to_mirror_journal;
	typedef s_ptr<SafeVolume>           ptr_to_safe_volume;
protected:
	typedef std::list<ptr_to_mirror_journal> mirror_journal_list_t;

	//methods
public:
	mirror_history (
		ptr_to_journal_volume& journal_volume,
		ptr_to_safe_volume& safe_volume,
		const unsigned long& history_counter,
		const unsigned long& history_system_count
		);

	bool initHistories(
		ptr_to_journal_volume& journal_volume, 
		ptr_to_safe_volume& safe_volume,
		const LARGE_INTEGER& sizeofSecondJournalGap);

	virtual	~mirror_history ();

	bool isReady ();
	LARGE_INTEGER systemSize() const;
	LARGE_INTEGER size() const;
	LARGE_INTEGER freeSize() const;
	bool continueJournal ();
	bool commit ();
	bool rollback ();



	//unsigned long historyFreeSize () const { return (m_history_system_size - m_history_counter); };
	bool continueHistory ();
	bool commitAllHistory ();
	bool rollbackToHistory (unsigned long historyIndex);

	bool pushHistory (PtrToIJournal& m_journal,
		const LARGE_INTEGER& offsetToHistory);
	//ptr_to_wchar_array& history_description
		

	//bool popHistory ();

	NTSTATUS read (void* buffer, 
		ULONG& numberOfBytesToRead,
		const LARGE_INTEGER& startingOffset, PIRP originalIrp);
	NTSTATUS write (void* buffer, 
		ULONG& numberOfBytesToRead,
		const LARGE_INTEGER& startingOffset, PIRP originalIrp);
	
	unsigned long getHistorySystemSize () const { return m_history_system_size; };
protected:
	unsigned long getHistoryCounter () const { return m_history_counter; };
	
	
private:
	unsigned long findPrevHistory(unsigned long searchFromHistory, 
		LARGE_INTEGER sectorNumber, void *sectorData, const LARGE_INTEGER& sectorSize);
	//NTSTATUS new_read(void *output
	//	, LARGE_INTEGER outputSize);

	bool xorovod (unsigned char *data, const LARGE_INTEGER& dataSize,
			      unsigned char *data2, const LARGE_INTEGER& dataSize2,
				  unsigned char *output, const LARGE_INTEGER& outputSize);
	// data
public:
protected:
	unsigned long				m_history_system_size;
	unsigned long				m_history_counter;

	mirror_journal_list_t m_mirror_journals;
		
private:
		
}; // mirror_history

#endif // _kernel_mode_ud_mirror_history_h_