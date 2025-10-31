
#ifndef _INTERFACE_CONFIG_NODE_H_
 #define _INTERFACE_CONFIG_NODE_H_

#include <string>

using namespace std;
 
namespace  commonlib {
namespace config {

class node;

class node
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
            node () {};
   virtual ~node () {};

   virtual  void       close ()                                                = 0;

   virtual  void       deleteValue (const string& name)                       = 0;
   virtual  bool       checkValue (const string& name)                        = 0;
   virtual  void       deleteNode (const string& name)                        = 0;
   
   virtual  void       setString (const string& name, const string& value)    = 0;
   virtual  string     getString (const string& name) const                   = 0;

   virtual  void       setBool (const string& name, bool value)               = 0;
   virtual  bool       getBool (const string& name) const                     = 0;
   
   virtual  void       setInt (const string& name, int value)                 = 0;
   virtual  int        getInt (const string& name) const                      = 0;

   virtual  void       setUInt (const string& name, unsigned int value)       = 0;
   virtual  unsigned int getUInt (const string& name) const                   = 0;

   virtual  void       setBinary (const string& name, const unsigned char* buffer, size_t bufSize) = 0; 
   virtual  size_t     getBinary (const string& name, unsigned char* buffer, size_t bufSize) const = 0;

//   virtual  PtrToINode getNode (const string& name, bool create_if_not_exist) = 0;
   
  protected:
              node (const node& right) {};
   node& operator= (const node& right) { return *this; }

  private:
  
  //
  // data
  //
  public:
  protected:
  private:
}; // node

} // namespace config {
} // namespace  commonlib {

#endif // _INTERFACE_CONFIG_NODE_H_