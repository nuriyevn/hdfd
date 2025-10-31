//
//
// Copyright 2008-2010 by GentleSecurity Software S.A.
//
//

#ifndef _commonlib_sguard_h_
 #define _commonlib_sguard_h_

namespace commonlib {
namespace sguard1 {

class object_base
{
  public:
  
    void release () const
    {
        m_released = true;
    } // release

  protected: 
    object_base ()
        : m_released (true)
    {

    } // object_base
    
    object_base (bool released)
        : m_released (released)
    {

    } // object_base

  protected:
    mutable bool m_released;
}; // object_base

template <
  typename type, 
  typename function
>
class object : public object_base
{
  public:
    object ()
      : object_base ()
    {

    } // object

    object (const function& termFunc, bool released = false)
        : object_base (released),
        m_termFunc (termFunc)
    {

    } // object

    object (const type& _object, const function& termFunc, bool released = false)
        : 
        object_base (released),
        m_object (_object),
        m_termFunc (termFunc)
    {

    } // object
   
    ~object ()
    {
        try
        {
            free ();
        }
        catch (...)
        {
        }
    } // ~object
   
    void free ()
    {
        if (false == m_released)
        {
            m_released = true;
            m_termFunc (m_object);
        }  
    } // free
   
  protected:

  protected:
    type       m_object;
    function   m_termFunc;
}; // object

template <
  typename type, 
  typename function
>
struct function_stub
{
    function_stub (const function& termFunc) : m_termFunc (termFunc) {};
    
    void operator () (type object)
    {
        (void) object;
        m_termFunc ();
    }
    
  protected:
   function   m_termFunc;
}; // struct function_stub

struct void_param {};


template <typename type>
struct deleter_stub
{
    void operator () (type object)
    {
        delete object;
    }
}; // struct deleter_stub

template <typename type>
struct deleter_array_stub
{
    void operator () (type object)
    {
        delete[] object;
    }
}; // struct deleter_array_stub

typedef const object_base& scope_guard;

template <
  typename function
>
object <void_param, function_stub <void_param, function> >
make_guard (const function& fun, bool released = false)
{
    return object <void_param, function_stub <void_param, function> > (void_param (), function_stub <void_param, function> (fun), released);
} // make_guard

template <
  typename type
>
object <type, deleter_stub<type> >
make_guard_delete (const type& param, bool released = false)
{
    return object <type, deleter_stub<type> > (param, deleter_stub<type> (), released);
} // make_guard_delete

template <
  typename type
>
object <type, deleter_array_stub<type> >
make_guard_delete_array (const type& param, bool released = false)
{
    return object <type, deleter_array_stub<type> > (param, deleter_array_stub<type> (), released);
} // make_guard_delete

template <
  typename type, 
  typename function
>
object <type, function>
make_guard (const type& parm, const function& fun, bool released = false)
{
    return object <type, function> (parm, fun, released);
} // make_guard

} // namespace sguard1 {
} // namespace commonlib {

#endif // _commonlib_sguard_h_
