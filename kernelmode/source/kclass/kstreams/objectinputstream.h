//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     objectinputstream.h
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:15:02 2004
//  
// Revision History:
//  
////

#ifndef _CB_OBJECT_INPUT_STREAM_H_
 #define _CB_OBJECT_INPUT_STREAM_H_

#if (_USER_MODE_ || _CONSOLE || _WINDOWS || _WINDLL)
 #include <stddef.h>
 #include <new.h>
#else
 #include <kclass/kbase.h>
#endif

#include "iobjectinputstream.h"

#include "iserializable.h"

namespace kstream {

class ObjectInputStream : public IObjectInputStream
{
  //
  // types
  //
  public:

  protected:
  private:

  //
  // methods
  //
  public:
  
   explicit ObjectInputStream (StreamType& stream) 
    : IObjectInputStream (),
      m_stream (stream)
   {
   } // ObjectInputStream
   
   ObjectInputStream (const ObjectInputStream& right) 
    : IObjectInputStream (),
      m_stream (right.m_stream)
   {
   } // ObjectInputStream
   
   virtual ~ObjectInputStream () 
   {
   } // ~ObjectInputStream

   ObjectInputStream& operator= (const ObjectInputStream& right)
   {
     if (this != &right)
     {
       this->~ObjectInputStream ();
       new (this) ObjectInputStream (right);
     }
     return *this;
   } // operator=

   virtual bool readObject (ISerializable& object)
   {
     return object.readObject (*this);
     //bool bRes = false;       
     //
     //if (m_stream.available () >= object.sizeofObject (*this))
     //  bRes = object.readObject (*this);                      
     //                                                          
     //return bRes;                                              
     //return _readObject<ISerializable> (object);
   } // readObject

   virtual  int sizeofBool () const 
   {
     return sizeofType<bool> ();
   } // sizeofBool

   virtual  int sizeofChar () const 
   {
     return sizeofType<char> ();
   } // sizeofChar

   virtual  int sizeofUChar () const 
   {
     return sizeofType<unsigned char> ();
   } // sizeofUChar

   virtual  int sizeofShort () const 
   {
     return sizeofType<short> ();
   } // sizeofShort

   virtual  int sizeofUShort () const 
   {
     return sizeofType<unsigned short> ();
   } // sizeofUShort

   virtual  int sizeofInt () const 
   {
     return sizeofType<int> ();
   } // sizeofInt

   virtual  int sizeofUInt () const 
   {
     return sizeofType<unsigned int> ();
   } // sizeofUInt

   virtual  int sizeofLong () const 
   {
     return sizeofType<long> ();
   } // sizeofLong

   virtual  int sizeofULong () const 
   {
     return sizeofType<unsigned long> ();
   } // sizeofULong

#if (_USER_MODE_ || _CONSOLE || _WINDOWS || _WINDLL)
   virtual  int sizeofFloat () const 
   {
     return sizeofType<float> ();
   } // sizeofFloat

   virtual  int sizeofDouble () const 
   {
     return sizeofType<double> ();
   } // sizeofDouble
#endif

   virtual  int sizeofBoolArray (int numberOfItems) const 
   {
     return sizeofTypeArray<bool> (numberOfItems);
   } // sizeofBoolArray

   virtual  int sizeofCharArray (int numberOfItems) const 
   {
     return sizeofTypeArray<char> (numberOfItems);
   } // sizeofCharArray

   virtual  int sizeofUCharArray (int numberOfItems) const 
   {
     return sizeofTypeArray<unsigned char> (numberOfItems);
   } // sizeofUCharArray

   virtual  int sizeofShortArray (int numberOfItems) const 
   {
     return sizeofTypeArray<short> (numberOfItems);
   } // sizeofShortArray

   virtual  int sizeofUShortArray (int numberOfItems) const 
   {
     return sizeofTypeArray<unsigned short> (numberOfItems);
   } // sizeofUShortArray

   virtual  int sizeofIntArray (int numberOfItems) const 
   {
     return sizeofTypeArray<int> (numberOfItems);
   } // sizeofIntArray

   virtual  int sizeofUIntArray (int numberOfItems) const 
   {
     return sizeofTypeArray<unsigned int> (numberOfItems);
   } // sizeofUIntArray

   virtual  int sizeofLongArray (int numberOfItems) const 
   {
     return sizeofTypeArray<long> (numberOfItems);
   } // sizeofLongArray

   virtual  int sizeofULongArray (int numberOfItems) const 
   {
     return sizeofTypeArray<unsigned long> (numberOfItems);
   } // sizeofULongArray

#if (_USER_MODE_ || _CONSOLE || _WINDOWS || _WINDLL)
   virtual  int sizeofFloatArray (int numberOfItems) const 
   {
     return sizeofTypeArray<float> (numberOfItems);
   } // sizeofFloatArray

   virtual  int sizeofDoubleArray (int numberOfItems) const 
   {
     return sizeofTypeArray<double> (numberOfItems);
   } // sizeofDoubleArray
#endif


   //
   // types
   //
   virtual  bool readBool ()
   {
     return readType<bool> ();
   } // readBool

   virtual  char readChar ()
   {
     return readType<char> ();
   } // readChar

   virtual  unsigned char readUChar ()
   {
     return readType<unsigned char> ();
   } // readUChar

   virtual  short readShort ()
   {
     return readType<short> ();
   } // readShort

   virtual  unsigned short readUShort ()
   {
     return readType<unsigned short> ();
   } // readUShort

   virtual  int readInt ()
   {
     return readType<int> ();
   } // readInt

   virtual  unsigned int readUInt ()
   {
     return readType<unsigned int> ();
   } // readUInt

   virtual  long readLong ()
   {
     return readType<long> ();
   } // readLong

   virtual  unsigned long readULong ()
   {
     return readType<unsigned long> ();
   } // readULong

#if (_USER_MODE_ || _CONSOLE || _WINDOWS || _WINDLL)
   virtual  float readFloat ()
   {
     return readType<float> ();
   } // readFloat

   virtual  double readDouble ()
   {
     return readType<double> ();
   } // readDouble
#endif
   
   //
   // array types
   //
   virtual  int readBool (bool* data, int size)
   {
     return readArrayType<bool> (data, size);
   } // readBool

   virtual  int readChar (char* data, int size)
   {
     return readArrayType<char> (data, size);
   } // readChar

   virtual  int readUChar (unsigned char* data, int size)
   {
     return readArrayType<unsigned char> (data, size);
   } // readUChar

   virtual  int readShort (short* data, int size)
   {
     return readArrayType<short> (data, size);
   } // readShort

   virtual  int readUShort (unsigned short* data, int size)
   {
     return readArrayType<unsigned short> (data, size);
   } // readUShort

   virtual  int readInt (int* data, int size)
   {
     return readArrayType<int> (data, size);
   } // readInt

   virtual  int readUInt (unsigned int* data, int size)
   {
     return readArrayType<unsigned int> (data, size);
   } // readUInt

   virtual  int readLong (long* data, int size)
   {
     return readArrayType<long> (data, size);
   } // readLong

   virtual  int readULong (unsigned long* data, int size)
   {
     return readArrayType<unsigned long> (data, size);
   } // readULong

#if (_USER_MODE_ || _CONSOLE || _WINDOWS || _WINDLL)
   virtual  int readFloat (float* data, int size)
   {
     return readArrayType<float> (data, size);
   } // readFloat

   virtual  int readDouble (double* data, int size)
   {
     return readArrayType<double> (data, size);
   } // readDouble
#endif

   virtual  bool isEmpty () const                { return m_stream.isEmpty (); }
   virtual  int  read (ArrayType pVal, int size) { return m_stream.read (pVal, size); };
   virtual  int  skip (int size)                 { return m_stream.skip (size); };
   virtual  int  available () const              { return m_stream.available (); };

  protected:

//   template <class Type>
//   bool _readObject (Type& pObject)
//   {
//     bool bRes = false;
//
//     if (m_stream.available () >= pObject.sizeofObject (*this))
//       bRes = pObject.readObject (*this);
//
//     return bRes;
//   } // readObject

   template <class Type>
   int sizeofType () const
   {
     return sizeof (Type);
   } // sizeofType

   template <class Type>
   int sizeofTypeArray (int numberOfItems) const
   {
     return numberOfItems * sizeofType<Type> ();
   } // sizeofTypeArray

   template <class Type>
   Type readType ()
   {
     Type result;
     if (m_stream.available () >= sizeofType<Type> ())
       m_stream.read (reinterpret_cast <BaseStreamType::ArrayType> (&result), sizeofType<Type> ());
     return result;
   } // readType

   template <class Type>
   int readArrayType (Type* pVal, int size)
   {
     if (NULL != pVal && 0 < size)
     {
       if (m_stream.available () >= sizeofTypeArray<Type> (1))
       {
         size = m_stream.read (reinterpret_cast <BaseStreamType::ArrayType> (pVal), sizeofTypeArray<Type> (size));
         size /= sizeofType<Type> ();
       }
     }

     return size;
   } // readArrayType

  private:
  
  //
  // data
  //
  public:
  protected:
   StreamType&   m_stream;

  private:
}; // ObjectInputStream

} // namespace kstream {

#endif // _CB_OBJECT_INPUT_STREAM_H_

