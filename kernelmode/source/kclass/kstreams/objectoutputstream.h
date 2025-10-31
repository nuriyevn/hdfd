//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     objectoutputstream.h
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

#ifndef _CB_OBJECT_OUTPUT_STREAM_H_
 #define _CB_OBJECT_OUTPUT_STREAM_H_

#if (_USER_MODE_ || _CONSOLE || _WINDOWS || _WINDLL)
 #include <new.h>
#else
 #include <kclass/kbase.h>
#endif

#include "iobjectoutputstream.h"

#include "iserializable.h"

namespace kstream {

class ObjectOutputStream : public IObjectOutputStream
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
  
   explicit ObjectOutputStream (StreamType& stream) 
    : IObjectOutputStream (),
      m_stream (stream)
   {
   } // ObjectOutputStream
   
   ObjectOutputStream (const ObjectOutputStream& right) 
    : IObjectOutputStream (right),
      m_stream (right.m_stream)
   {
   } // ObjectOutputStream
   
   virtual ~ObjectOutputStream () 
   {
   } // ~ObjectOutputStream

   ObjectOutputStream& operator= (const ObjectOutputStream& right)
   {
     if (this != &right)
     {
       this->~ObjectOutputStream ();
       new (this) ObjectOutputStream (right);
     }
     return *this;
   } // operator=

   virtual bool writeObject (const ISerializable& object)
   {
     return object.writeObject (*this);
     //bool bRes = false;

     //if (0 > m_stream.capacity () || m_stream.capacity () >= object.sizeofObject (*this))
     //  bRes = object.writeObject (*this);

     //return bRes;
     //return _writeObject<ISerializable> (object);
   } // writeObject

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
   virtual  bool writeBool (bool data)
   {
     return writeType<bool> (data);
   } // writeBool

   virtual  bool writeChar (char data)
   {
     return writeType<char> (data);
   } // writeChar

   virtual  bool writeUChar (unsigned char data)
   {
     return writeType<unsigned char> (data);
   } // writeUChar

   virtual  bool writeShort (short data)
   {
     return writeType<short> (data);
   } // writeShort

   virtual  bool writeUShort (unsigned short data)
   {
     return writeType<unsigned short> (data);
   } // writeUShort

   virtual  bool writeInt (int data)
   {
     return writeType<int> (data);
   } // writeInt

   virtual  bool writeUInt (unsigned int data)
   {
     return writeType<unsigned int> (data);
   } // writeUInt

   virtual  bool writeLong (long data)
   {
     return writeType<long> (data);
   } // writeLong

   virtual  bool writeULong (unsigned long data)
   {
     return writeType<unsigned long> (data);
   } // writeULong

#if (_USER_MODE_ || _CONSOLE || _WINDOWS || _WINDLL)
   virtual  bool writeFloat (float data)
   {
     return writeType<float> (data);
   } // writeFloat

   virtual  bool writeDouble (double data)
   {
     return writeType<double> (data);
   } // writeDouble
#endif
   
   //
   // array types
   //
   virtual  int writeBool (const bool* data, int size)
   {
     return writeArrayType<bool> (data, size);
   } // writeBool

   virtual  int writeChar (const char* data, int size)
   {
     return writeArrayType<char> (data, size);
   } // writeChar

   virtual  int writeUChar (const unsigned char* data, int size)
   {
     return writeArrayType<unsigned char> (data, size);
   } // writeUChar

   virtual  int writeShort (const short* data, int size)
   {
     return writeArrayType<short> (data, size);
   } // writeShort

   virtual  int writeUShort (const unsigned short* data, int size)
   {
     return writeArrayType<unsigned short> (data, size);
   } // writeUShort

   virtual  int writeInt (const int* data, int size)
   {
     return writeArrayType<int> (data, size);
   } // writeInt

   virtual  int writeUInt (const unsigned int* data, int size)
   {
     return writeArrayType<unsigned int> (data, size);
   } // writeUInt

   virtual  int writeLong (const long* data, int size)
   {
     return writeArrayType<long> (data, size);
   } // writeLong

   virtual  int writeULong (const unsigned long* data, int size)
   {
     return writeArrayType<unsigned long> (data, size);
   } // writeULong

#if (_USER_MODE_ || _CONSOLE || _WINDOWS || _WINDLL)
   virtual  int writeFloat (const float* data, int size)
   {
     return writeArrayType<float> (data, size);
   } // writeFloat

   virtual  int writeDouble (const double* data, int size)
   {
     return writeArrayType<double> (data, size);
   } // writeDouble
#endif

   virtual  int available () const                 { return m_stream.available (); }
   virtual  int write (const ArrayType pVal, int size)   { return m_stream.write (pVal, size); };
   virtual  int size () const                      { return m_stream.size (); };
   virtual  int capacity () const                  { return m_stream.capacity (); };
   virtual  int toArray (ArrayType pVal, int size) { return m_stream.toArray (pVal, size); }

  protected:

//   template <class Type>
//   bool _writeObject (const Type& pObject)
//   {
//     bool bRes = false;
//
//     if (0 > m_stream.capacity () || m_stream.capacity () >= pObject.sizeofObject (*this))
//       bRes = pObject.writeObject (*this);
//
//     return bRes;
//   } // writeObject
   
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
   bool writeType (Type type)
   {
     if (0 > m_stream.available () || m_stream.available () >= sizeofType<Type> ())
       return (sizeofType<Type> () == m_stream.write (reinterpret_cast <BaseStreamType::ArrayType> (&type), sizeofType<Type> ()));
     return false;
   } // writeType

   template <class Type>
   int writeArrayType (const Type* pVal, int size)
   {
     if (NULL != pVal && 0 < size)
     {
       if (0 > m_stream.available () || m_stream.available () >= sizeofTypeArray<Type> (1))
       {
         size = m_stream.write (reinterpret_cast <BaseStreamType::ArrayType> (const_cast<Type*> (pVal)), sizeofTypeArray<Type> (size));
         size /= sizeofType<Type> ();
       }
     }

     return size;
   } // writeArrayType

  private:
  
  //
  // data
  //
  public:
  protected:
   StreamType&   m_stream;

  private:
}; // ObjectOutputStream

} // namespace kstream {

#endif // _CB_OBJECT_OUTPUT_STREAM_H_

