/*
  1. **`my_cat.c`** — `int app_main(int argc, char **argv, char **envp)`:
   - If `argc < 2`, `m_printf(2, "usage: my_cat <file>\n"); return 1;`
   - Open `argv[1]` with `m_openat(AT_FDCWD, argv[1], O_RDONLY, 0)` (check `< 0` and print the negative error!).
   - Loop `m_read(fd, buf, sizeof(buf))` -> `m_write(1, buf, (usize)n)` until `n <= 0`!
   - Close `fd`, return `0`. Put `MINILIB_START(app_main)` at the bottom!
*/

#include "minilib.h"

int app_main(int argc, char** argv, char **envp){
	if (argc < 2) {
		m_printf(2, "usage: my_cat <file>\n");
		return 1;
	};

	i32 fd = m_openat(AT_FDCWD, argv[1], O_RDONLY, 0);
	if (fd < 0) {
		m_printf(2, "Error opening file\n");
		return 1;
	}
	isize n = 0;
	i8 buf[256];
	while ((n = m_read(fd, buf, 256)) > 0){
		m_write(1, buf, (usize)n);
	}
	m_close(fd);
	return 0;
}
MINILIB_START(app_main);
