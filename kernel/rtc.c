#include "types.h"
#include "param.h"
#include "spinlock.h"
#include "sleeplock.h"
#include "fs.h"
#include "file.h"
#include "memlayout.h"
#include "riscv.h"
#include "defs.h"

#define Reg(reg) ((volatile uint32 *)(RTC_BASE + (reg)))
#define ReadReg(reg) (*(Reg(reg)))

static struct spinlock rtc_lock;

static uint64
rtc_get_time(void)
{
  uint32 low;
  uint32 high;

  acquire(&rtc_lock);
  low = ReadReg(RTC_LOW);
  high = ReadReg(RTC_HIGH);
  release(&rtc_lock);

  return ((uint64)high << 32) | low;
}

int
rtcread(int user_dst, uint64 dst, int n, int minor)
{
  uint64 time;

  if (minor != 0 || n != (int)sizeof(time))
    return -1;

  time = rtc_get_time();
  if (either_copyout(user_dst, dst, &time, sizeof(time)) < 0)
    return -1;

  return sizeof(time);
}

int
rtcwrite(int user_src, uint64 src, int n, int minor)
{
  (void)user_src;
  (void)src;
  (void)n;
  (void)minor;

  return -1;
}

void
rtcinit(void)
{
  initlock(&rtc_lock, "rtc");

  devsw[RTC].read = rtcread;
  devsw[RTC].write = rtcwrite;
}
