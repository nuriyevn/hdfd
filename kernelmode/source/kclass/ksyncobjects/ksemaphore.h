
#ifndef _KERNEL_MODE_SEMAPHORE_H_
 #define _KERNEL_MODE_SEMAPHORE_H_

#include "kdispatchobject.h"

namespace kclass {

class KSemaphore;
//**************************************************************************//

class KSemaphore : public KDispatchObject
{
  public:
            KSemaphore ();
            KSemaphore (IN LONG count, IN LONG limit);
   virtual ~KSemaphore ();

   virtual NTSTATUS UnLock (IN void* pUserContext = NULL);
   virtual void*    GetSyncObject ();
   virtual bool     IsSignaled ();
   
           NTSTATUS release (long count, bool is_wait);
           LONG     get_state ();

  private:
   KSemaphore (const KSemaphore&) {};
   KSemaphore& operator= (const KSemaphore& /*right*/) { return *this; };

  private:
   KSEMAPHORE*      m_pLock;
}; // class KSemaphore

} // namespace kclass

#endif //_KERNEL_MODE_SEMAPHORE_H_
