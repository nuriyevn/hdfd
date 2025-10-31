
#ifndef _kernel_mode_journal_volume_interface_h_
 #define _kernel_mode_journal_volume_interface_h_

#include <kclass/kbase.h>

#include <string>

using namespace kclass;
using namespace std;
 
class journal_volume;
//******************************************************************//

class journal_volume
{
  //
  // type definitions
  //
  public:

  //
  // methods
  //
  public:
    virtual                ~journal_volume () {};      
    
    virtual bool            isOnline ()                   = 0;
    virtual bool            isReadyToDestroy () const     = 0;
    virtual const wstring&  getName () const              = 0;

    virtual void            on_volume_ready ()            = 0;
            
    virtual NTSTATUS        read (void* buffer, ULONG& numberOfBytesToRead, const LARGE_INTEGER& startingOffset, PIRP originalIrp)   = 0;
    virtual NTSTATUS        write (void* buffer, ULONG& numberOfBytesToWrite, const LARGE_INTEGER& startingOffset, PIRP originalIrp) = 0;
    virtual NTSTATUS        flush (IN PIRP originalIrp) = 0;
            
    virtual LARGE_INTEGER   getVolumeSize () const     = 0;
    virtual ULONG           getBytesPerSector () const = 0;
                                                    
  protected:
                            journal_volume () {};

  private:
    journal_volume (const journal_volume& /*right*/) {};
    journal_volume& operator= (const journal_volume& /*right*/) { return *this; };

  private:

  //
  // data
  //
  public:
  protected:
  private:
}; // class journal_volume

typedef s_ptr<journal_volume>            ptr_to_journal_volume;
typedef ptr_to_journal_volume            PtrToJournalVolume;

#endif // _kernel_mode_journal_volume_interface_h_


