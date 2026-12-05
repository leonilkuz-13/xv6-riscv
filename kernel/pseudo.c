#include "types.h"
#include "param.h"
#include "spinlock.h"
#include "sleeplock.h"
#include "fs.h"
#include "file.h"
#include "riscv.h"
#include "defs.h"

static struct {
  struct spinlock lock;
  uint64 count;
} nullstat;

static int
zero_read(int user_dst, uint64 dst, int n)
{
  char zeros[32] = {0};
  int copied = 0;

  while (copied < n) {
    int chunk = n - copied;
    if (chunk > (int)sizeof(zeros))
      chunk = sizeof(zeros);

    if (either_copyout(user_dst, dst + copied, zeros, chunk) < 0)
      return copied > 0 ? copied : -1;

    copied += chunk;
  }

  return copied;
}

static int
nullstat_read(int user_dst, uint64 dst, int n)
{
  uint64 count;

  if (n != (int)sizeof(count))
    return -1;

  acquire(&nullstat.lock);
  count = nullstat.count;
  release(&nullstat.lock);

  if (either_copyout(user_dst, dst, &count, sizeof(count)) < 0)
    return -1;

  return sizeof(count);
}

int
pseudoread(int user_dst, uint64 dst, int n, int minor)
{
  switch (minor) {
  case PSEUDO_NULL:
    return 0;
  case PSEUDO_ZERO:
    return zero_read(user_dst, dst, n);
  case PSEUDO_NULLSTAT:
    return nullstat_read(user_dst, dst, n);
  default:
    return -1;
  }
}

int
pseudowrite(int user_src, uint64 src, int n, int minor)
{
  (void)user_src;
  (void)src;

  switch (minor) {
  case PSEUDO_NULL:
    return n;
  case PSEUDO_ZERO:
    return -1;
  case PSEUDO_NULLSTAT:
    acquire(&nullstat.lock);
    nullstat.count += (uint64)n;
    release(&nullstat.lock);
    return n;
  default:
    return -1;
  }
}

void
pseudo_init(void)
{
  initlock(&nullstat.lock, "nullstat");
  nullstat.count = 0;

  devsw[PSEUDO].read = pseudoread;
  devsw[PSEUDO].write = pseudowrite;
}
