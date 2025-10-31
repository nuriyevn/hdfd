
#ifndef _cb_swdev_common_defs_h_
 #define _cb_swdev_common_defs_h_

#define __STR2__(x) #x
#define __STR1__(x) __STR2__(x)
#define __WARNING__ __FILE__ "("__STR1__(__LINE__)") : "
#define __ERROR__ __FILE__ "("__STR1__(__LINE__)") : "

namespace commonlib {

template<class T, size_t N>
char(&lenghtOf(T(&)[N]))[N];

#define lenghtOf(arr) sizeof(commonlib::lenghtOf(arr))

namespace sguard {

class object_base
{
  public:
   bool is_free () const
   { 
     return m_released;
   } // isReleased
   
   void release ()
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
    : m_released (true)
   {
     swap (right);
   } // object_base
   
   virtual ~object_base ()
   {
   
   } // ~object_base
   
   object_base& operator= (object_base& right) 
   { 
     return swap (right);
   } // operator=
  
   object_base& swap (object_base& right)
   {
     if (this != &right)
     {
       bool      released = right.m_released;
       right.m_released   = m_released;
       m_released         = released;
     }
     
     return *this;
   } // swap
   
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
   
   object (object& right)
    : object_base (right)
   {
     swap (right);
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
   
   object& operator= (object& right) 
   { 
     return swap (right);
   } // operator=

   object& swap (object& right)
   {
     object_base::swap (right);
     if (this != &right)
     {
       type      object   = right.m_object;
       function  termFunc = right.m_termFunc;
     
       right.m_object     = m_object;
       right.m_termFunc   = m_termFunc;
     
       m_object           = object;
       m_termFunc         = termFunc;
     }
     
     return *this;
   } // swap
   
   void free ()
   {
     if (false == m_released)
     {
       m_released = true;
       m_termFunc (m_object);
     }  
   } // free
   
   type get () const
   {
//     if (true == m_released)
//       throw Exception (L"object<>::get (): bad object");
       
     return m_object;
   } // get
   
   operator type () const
   {
     return get ();
   } // operator type

  protected:

  protected:
   type       m_object;
   function   m_termFunc;
}; // object

template <
  typename type, 
  typename function
>
object <type, function>
make_guard (const type& parm, const function& fun)
{
  return object <type, function> (parm, fun);
} // make_guard

typedef object_base& scope_guard;

} // namespace sguard {

} // namespace commonlib {

#endif // _cb_swdev_common_defs_h_