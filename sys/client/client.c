//
// Created by nico on 24/03/25.
//

#include "client.h"
#include "../../src/headers/message.h"
#include "../../src//headers/pipe.h"
#include "../../src/headers/log.h"

#define BUFSIZE 256

int validation (const char *id){
  if(strlen(id) != 4){
    return 0;
   }
   for(int i = 0; i < 4; i++){
     if(id[i] < '0' || id[i] > '9'){
       return 0;
     }
   }
   return 1;
}

int main(){
  prinf("Hello World!");
}