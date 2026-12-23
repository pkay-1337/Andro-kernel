/*
2. **`my_ls.c`** — `int app_main(int argc, char **argv, char **envp)`:
   - Default path `"."` if `argc < 2`, else `argv[1]`.
   - Open with `m_openat(AT_FDCWD, path, O_RDONLY | O_DIRECTORY, 0)`.
   - Loop `n = m_getdents64(fd, buf, sizeof(buf))` until `n <= 0`.
   - Inner loop: `for (i64 pos = 0; pos < n; ) { struct linux_dirent64 *d = (struct linux_dirent64 *)(buf + pos); ... pos += d->d_reclen; }`
   - Print `d->d_name` (bonus: mark dirs `DT_DIR` with a trailing `/` and symlinks `DT_LNK` with `@`!).
*/
#include "minilib.h"
int app_main(int argc, char **argv, char **envp){
	const char *path = (argc > 1) ? argv[1] : ".";
	i32 fd = m_openat(AT_FDCWD, path, O_RDONLY | O_DIRECTORY, 0);
	
	if (fd < 0) {
		m_printf(2, "Error opening directory\n");
		return 1;
	}

	i8 buf[4096];
	i64 n;
	while ((n = m_getdents64(fd, buf, sizeof(buf))) > 0){
		for (i64 pos = 0; pos < n;){
			struct linux_dirent64 *d = (struct linux_dirent64*)(buf + pos);
			if (d->d_type == DT_DIR) {
				m_printf(1, "%s/\t", d->d_name);
			}else if (d->d_type == DT_LNK) {
				m_printf(1, "%s@\t", d->d_name);
			}else{
				m_printf(1, "%s\t", d->d_name);
			}
			pos += d->d_reclen;
		}
	}
	m_printf(1, "\n");
	m_close(fd);
	return 0;
}

MINILIB_START(app_main);


