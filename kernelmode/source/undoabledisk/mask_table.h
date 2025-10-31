
#ifndef _kernel_mode_mask_table_h_
 #define _kernel_mode_mask_table_h_

#include <kclass/kbase.h>
 
using namespace kclass; 
 
class mask_table;
class mask_window;
//******************************************************************//

class mask_table
{
  //
  // type definitions
  //
  public:
    enum cross_type_t
    {
        cross_type_none,
        cross_type_internal,
        cross_type_external
    }; // enum cross_type_t    

    typedef s_ptr<mask_window>            ptr_to_mask_window;

  //
  // methods
  //
  public:
    virtual bool               is_ready () const = 0;
    virtual ptr_to_mask_window acquire_mask_window (unsigned __int64 disk_offset, unsigned __int64 disk_size) = 0;
    virtual void               release_mask_window (ptr_to_mask_window& mask_window) = 0;
    virtual cross_type_t       get_cross_type (unsigned __int64 disk_offset1, unsigned __int64 disk_size1, unsigned __int64 disk_offset2, unsigned __int64 disk_size2) = 0;
   
    virtual          ~mask_table () {};      
                                                    
  protected:
                     mask_table () {};

  private:
    mask_table (const mask_table& /*right*/) {};
    mask_table& operator= (const mask_table& /*right*/) { return *this; };

  private:

  //
  // data
  //
  public:
  protected:
  private:
}; // class mask_table

typedef s_ptr<mask_table>            ptr_to_mask_table;

#endif // _kernel_mode_mask_table_h_


