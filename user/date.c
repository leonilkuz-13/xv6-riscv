#include "kernel/types.h"
#include "kernel/fcntl.h"
#include "user/user.h"

static int
is_leap_year(int year)
{
  return year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
}

static int
days_in_year(int year)
{
  return is_leap_year(year) ? 366 : 365;
}

static int
days_in_month(int year, int month)
{
  static int days[] = {31, 28, 31, 30, 31, 30,
                       31, 31, 30, 31, 30, 31};

  if (month == 2 && is_leap_year(year))
    return 29;
  return days[month - 1];
}

static void
print_number(uint64 value, int width)
{
  char buf[20];
  int n = 0;

  do {
    buf[n++] = '0' + value % 10;
    value /= 10;
  } while (value > 0);

  while (n < width)
    buf[n++] = '0';

  while (n > 0)
    write(1, &buf[--n], 1);
}

static void
print_date(int day, int month, int year, int hour, int minute, int second,
           uint64 nanoseconds)
{
  print_number(day, 2);
  write(1, ".", 1);
  print_number(month, 2);
  write(1, ".", 1);
  print_number(year, 4);
  write(1, " ", 1);
  print_number(hour, 2);
  write(1, ":", 1);
  print_number(minute, 2);
  write(1, ":", 1);
  print_number(second, 2);
  write(1, ".", 1);
  print_number(nanoseconds, 9);
  write(1, "\n", 1);
}

int
main(void)
{
  uint64 nanoseconds;
  uint64 seconds;
  uint64 days;
  uint64 day_seconds;
  uint64 fraction;
  int year;
  int month;
  int day;
  int hour;
  int minute;
  int second;
  int fd;
  int n;

  fd = open("rtc", O_RDONLY);
  if (fd < 0) {
    fprintf(2, "date: cannot open rtc\n");
    exit(1);
  }

  n = read(fd, &nanoseconds, sizeof(nanoseconds));
  close(fd);
  if (n != (int)sizeof(nanoseconds)) {
    fprintf(2, "date: read error\n");
    exit(1);
  }

  seconds = nanoseconds / 1000000000UL;
  fraction = nanoseconds % 1000000000UL;
  days = seconds / 86400;
  day_seconds = seconds % 86400;

  hour = day_seconds / 3600;
  minute = (day_seconds % 3600) / 60;
  second = day_seconds % 60;

  year = 1970;
  while (days >= (uint64)days_in_year(year)) {
    days -= days_in_year(year);
    year++;
  }

  month = 1;
  while (days >= (uint64)days_in_month(year, month)) {
    days -= days_in_month(year, month);
    month++;
  }
  day = days + 1;

  print_date(day, month, year, hour, minute, second, fraction);
  exit(0);
}
