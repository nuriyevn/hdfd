#ifndef _cb_swdev_kclass_sguard_h_
 #define _cb_swdev_kclass_sguard_h_

namespace kclass {

namespace sguard {

template <typename type>
struct is_null_ref
{
  bool operator() (const type& _object) const
  {
    return false;
  } // operator()
}; // is_null_ref

template <
  typename type, 
  typename type value
>
struct is_null_equal
{
  bool operator() (const type& _object) const
  {
    return (value == _object);
  } // operator()
}; // is_null_equal

template <
  typename type, 
  typename type value
>
struct is_null_non_equal
{
  bool operator() (const type& _object) const
  {
    return (value != _object);
  } // operator()
}; // is_null_equal

class object_base
{
  public:
   bool is_free () const
   { 
     return m_released;
   } // isReleased
   
   void release () const
   {
     m_released = true;
   } // release
   
   virtual void free () = 0;
   
  protected: 
   object_base ()
    : m_released (true)
   {
   
   } // object_base
   
   object_base (object_base& right)
    : m_released (right.m_released)
   {
     right.release ();
   } // object_base
   
   virtual ~object_base ()
   {
   
   } // ~object_base
   
  private:
   object_base& operator= (object_base& /*right*/) {}
   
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
   
   object (const function& termFunc)
    : object_base (),
      m_termFunc (termFunc)
   {
   
   } // object
   
   object (const type& _object, const function& termFunc)
    : object_base (),
      m_object (_object),
      m_termFunc (termFunc)
   {
     m_released = false;
   } // object
   
   object (const object& right)
    : object_base (right),
      m_object (right._object),
      m_termFunc (right.termFunc)
   {
     
   } // object

   ~object ()
   {
     //try
     //{
       free ();
     //}
     //catch (...)
     //{
     //}
   } // ~object
   
   void free ()
   {
     if (false == m_released)
     {
       m_released = true;
       m_termFunc (m_object);
     }  
   } // free
   
   const type& get () const
   {
//     if (true == m_released)
//       throw Exception (L"object<>::get (): bad object");
       
     return m_object;
   } // get
   
   operator const type& () const
   {
     return get ();
   } // operator type

  protected:
   object& operator= (object& /*right*/) {};

  protected:
   type       m_object;
   function   m_termFunc;
}; // object

template <
  typename type, 
  typename function, 
  typename is_null
>
class object_checked : public object <type, function>
{
  public:
   object_checked ()
    : object <type, function> ()
   {
   
   } // object_checked
   
   object_checked (const function& termFunc)
    : object <type, function> (termFunc)
   {
   
   } // object_checked
   
   object_checked (const type& _object, const function& termFunc, const is_null& null_checker)
    : object <type, function> (_object, termFunc)
   {
     m_released = null_checker (m_object);
   } // object
   
   object_checked (const object_checked& right)
    : object <type, function> (right)
   {
     
   } // object_checked

   ~object_checked ()
   {

   } // ~object_checked
   
  protected:
   object_checked& operator= (object_checked& /*right*/) {};
  private:
}; // object

template <
  typename type, 
  typename function, 
  typename type_traits
>
object_checked <type, function, type_traits>
make_guard_chk (const type& parm, const function& fun, const type_traits& traits)
{
  return object_checked <type, function, type_traits> (parm, fun, traits);
} // make_guard_chk

template <
  typename type, 
  typename function
>
object <type, function>
make_guard (const type& parm, const function& fun)
{
  return object <type, function> (parm, fun);
} // make_guard

typedef const object_base& scope_guard;

} // namespace sguard {

} // namespace commonlib {

#endif // _cb_swdev_kclass_sguard_h_