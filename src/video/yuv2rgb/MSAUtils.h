#ifndef MSA_UTILS_H
#define MSA_UTILS_H
#include <stdio.h>
#include <msa.h>

void PrintMSA_V16(v16i8 x128){
  uint8_t y[16];
  __msa_st_b(x128, (uint8_t *) &y, 0);
  printf("{");
  for (int i = 0; i < 15; i++){
    printf("%d, ", (unsigned int) y[i]);
  }
  printf( "%d }\n", (unsigned int) y[15]);
  
}

void PrintMSA_V8(v8i16 x128){
  int16_t y[8];
  __msa_st_h((v8i16) x128, (int16_t *) &y, 0);
  printf("{");
  for (int i = 0; i< 7; i++){
    printf("%d, ", (int) y[i]);
  }
  printf("%d }\n", (int) y[7]);
}
#endif
