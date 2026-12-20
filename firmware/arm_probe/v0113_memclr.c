#include <stddef.h>
#include <stdint.h>

/* Freestanding compiler ABI helpers. Volatile byte writes prevent the
 * compiler from lowering this loop back into a call to itself. */
void __aeabi_memclr(void *dest,size_t count){
 volatile uint8_t *p=dest;
 while(count--)*p++=0;
}
void __aeabi_memclr4(void *dest,size_t count){
 __aeabi_memclr(dest,count);
}

/* ARM EABI memcpy has no return value and requires non-overlapping buffers.
 * Volatile destination prevents recursive compiler-generated memcpy calls. */
void __aeabi_memcpy(void *dest,const void *src,size_t count){
 volatile uint8_t *d=dest;
 const uint8_t *s=src;
 while(count--)*d++=*s++;
}
