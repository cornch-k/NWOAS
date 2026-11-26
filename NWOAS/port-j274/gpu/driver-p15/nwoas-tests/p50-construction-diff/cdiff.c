/* differential driver: random reserve/resolve/release at the default capacity; prints every result */
#include "agx_win32_construction_address.h"
#include <stdio.h>
#include <stdlib.h>
static AGX_WIN32_CONSTRUCTION_SPACE s;
int main(int argc,char**argv){
  unsigned seed=argc>1?(unsigned)atoi(argv[1]):1u; srand(seed);
  AgxWin32ConstructionInitialize(&s,0x1000000000ULL,7);
  unsigned long long live[6000]; unsigned n=0;
  for(int step=0;step<200000;++step){
    int op=rand()%10; APPLE_AGX_U64 a=0;
    if(op<5){ /* reserve: new token, or sometimes a live token again */
      APPLE_AGX_U64 t = (rand()%8==0 && n) ? live[rand()%n] : (APPLE_AGX_U64)(rand()%9000+1);
      APPLE_AGX_U64 serial = (rand()%4==0) ? t+1 : t;
      int r=AgxWin32ConstructionReserve(&s,t,serial,(APPLE_AGX_U64)(rand()%70000+1),&a);
      printf("R %llu %d %llx\n",(unsigned long long)t,r,(unsigned long long)a);
      if(r==AgxWin32ConstructionSuccess && n<6000) live[n++]=t*65536ull+serial;
    } else if(op<8 && n){ /* resolve a live or random token */
      unsigned i=rand()%n; APPLE_AGX_U64 t=live[i]>>16, sr=live[i]&0xffff; APPLE_AGX_U64 r=0;
      if(rand()%5==0) t=rand()%9000+1;
      int x=AgxWin32ConstructionResolve(&s,t,sr,(APPLE_AGX_U64)(rand()%16),1,&r);
      printf("S %llu %d %llx\n",(unsigned long long)t,x,(unsigned long long)r);
    } else if(n){ /* release */
      unsigned i=rand()%n; APPLE_AGX_U64 t=live[i]>>16, sr=live[i]&0xffff;
      if(rand()%6==0) sr+=1;
      int x=AgxWin32ConstructionRelease(&s,t,sr);
      printf("D %llu %d\n",(unsigned long long)t,x);
      if(x==AgxWin32ConstructionSuccess){ live[i]=live[--n]; }
    }
  }
  return 0;
}
