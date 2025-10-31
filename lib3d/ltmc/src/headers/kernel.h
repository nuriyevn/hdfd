
#ifndef __crypto_kernel_h__
 #define __crypto_kernel_h__

typedef long clock_t;

void* crypto_malloc(size_t size);
void* crypto_calloc(size_t num, size_t size);
//void* crypto_realloc(void *memblock, size_t size);
void  crypto_free(void *memblock);

#pragma warning( disable : 4242 )
#pragma warning( disable : 4244 )

#define NO_FILE

#undef WIN32

#define fprintf
//#define raise

#endif // __crypto_kernel_h__