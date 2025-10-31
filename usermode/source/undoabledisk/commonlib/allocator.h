#ifndef _commonlib_mode_allocator_h_
 #define _commonlib_mode_allocator_h_

namespace commonlib {

template <class T> class alloc_new;
//******************************************************************//

template <class T>
class alloc_new
{
  public:
   static T* create (int count) 
   {
     T* object = NULL;
     
     if (1 == count)
       object = new T;

     return object;
   } // create

   static T* create (int count, const T& orig) 
   {
     T* object = NULL;
     
     if (1 == count)
       object = new T (orig);

     return object;
   } // create

   static void destroy (T* object)
   {
     if (NULL != object)
       delete object;
   } // destroy
}; // alloc_new

template <class T>
class alloc_newarray
{
  public:
   static T* create (int count) 
   {
     T* array = NULL;
     
     if (0 < count)
       array = new T [count];

     return array;
   } // create

   static void destroy (T* array)
   {
     if (NULL != array)
       delete[] array;
   } // destroy
}; // alloc_newarray

} // namespace commonlib

#endif // _commonlib_mode_allocator_h_
