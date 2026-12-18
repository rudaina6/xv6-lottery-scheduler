#include <assert.h>
#include <stdio.h>
#include <stdint.h>
typedef uint32_t uint32;
static int rng_lock;
void acquire(int *p){assert(!*p); *p=1;}
void release(int *p){assert(*p); *p=0;}
static uint32 rng_state = 2463534242U;
// Xorshift32 visits every nonzero uint32. Caller holds rng_lock.
static uint32
random32(void)
{
  rng_state ^= rng_state << 13;
  rng_state ^= rng_state >> 17;
  rng_state ^= rng_state << 5;
  return rng_state;
}

// For total > 0, keep only complete groups of total outcomes.
static uint32
drawticket(uint32 total)
{
  const uint32 m = 4294967295U;
  uint32 limit = m - m % total;
  uint32 r;

  acquire(&rng_lock);
  do {
    r = random32() - 1;
  } while (r >= limit);
  release(&rng_lock);
  return r % total;
}
int main(void){
 assert(drawticket(1)==0 && rng_state==723471715U);
 unsigned rejects=0;
 for(uint32 t=1;t<=64000;t++){
  uint32 r=drawticket(t);
  assert(r<t && !rng_lock);
  uint32 x=UINT32_MAX;
  x^=x<<5; x^=x<<10; x^=x<<20;
  x^=x>>17;
  x^=x<<13; x^=x<<26;
  rng_state=x;
  r=drawticket(t);
  assert(r<t && !rng_lock);
  if(UINT32_MAX%t){ assert(rng_state!=UINT32_MAX);rejects++; }
  else assert(rng_state==UINT32_MAX && r==t-1);
 }
 printf("64000 totals, forced redraw for %u totals\n",rejects);
}
