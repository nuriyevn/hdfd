
#ifndef _kernel_mode_mask_window_h_
 #define _kernel_mode_mask_window_h_

#include <kclass/kbase.h>

using namespace kclass;
 
class mask_window;
//******************************************************************//

class mask_window
{
  //
  // type definitions
  //
  public:

  //
  // methods
  //
  public:
    virtual          ~mask_window () {};      
    
    virtual LONG      acquire () = 0;
    virtual LONG      release () = 0;
    
    virtual LONG      get_usage_count () const = 0;
    
    virtual bool      load ()            = 0;
    virtual bool      is_loaded () const = 0;
                                                        
  protected:
                      mask_window () {};

  private:
    mask_window (const mask_window& /*right*/) {};
    mask_window& operator= (const mask_window& /*right*/) { return *this; };

  private:

  //
  // data
  //
  public:
  protected:
  private:
}; // class mask_window

typedef s_ptr<mask_window>            ptr_to_mask_window;

#endif // _kernel_mode_mask_window_h_


