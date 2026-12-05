#include "kernel/types.h"
#include "kernel/fcntl.h"
#include "user/user.h"

static char digits[] = "0123456789abcdef";

int
main(int argc, char *argv[])
{
  uchar *buf;
  int fd;
  int n;
  int r;
  int i;

  if (argc != 3) {
    fprintf(2, "Usage: hexdump n file\n");
    exit(1);
  }

  n = atoi(argv[1]);
  if (n < 0) {
    fprintf(2, "hexdump: invalid byte count\n");
    exit(1);
  }

  fd = open(argv[2], O_RDONLY);
  if (fd < 0) {
    fprintf(2, "hexdump: cannot open %s\n", argv[2]);
    exit(1);
  }

  buf = malloc(n > 0 ? n : 1);
  if (buf == 0) {
    fprintf(2, "hexdump: out of memory\n");
    close(fd);
    exit(1);
  }

  r = read(fd, buf, n);
  close(fd);

  if (r < 0) {
    fprintf(2, "Read error\n");
    free(buf);
    exit(1);
  }

  for (i = 0; i < r; i++) {
    char text[3];

    text[0] = digits[buf[i] >> 4];
    text[1] = digits[buf[i] & 0xf];
    text[2] = i + 1 == r ? '\n' : ' ';

    if (write(1, text, sizeof(text)) != sizeof(text)) {
      fprintf(2, "Write error\n");
      free(buf);
      exit(1);
    }
  }

  free(buf);
  exit(0);
}
