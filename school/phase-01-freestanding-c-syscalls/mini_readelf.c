#include "minilib.h"

/* Standard ELF64 structs (SysV ABI — exact byte layout!) */
typedef struct {
    u8  e_ident[16];    /* [0..3] = 0x7f 'E' 'L' 'F', [4] = 2 (ELF64) */
    u16 e_type;         /* 2 = ET_EXEC, 3 = ET_DYN (PIE/shared) */
    u16 e_machine;      /* 183 (0xb7) = EM_AARCH64, 62 = x86-64 */
    u32 e_version;
    u64 e_entry;        /* virtual address of _start */
    u64 e_phoff;        /* file offset to Program Header table */
    u64 e_shoff;        /* file offset to Section Header table */
    u32 e_flags;
    u16 e_ehsize;       /* 64 bytes */
    u16 e_phentsize;    /* 56 bytes */
    u16 e_phnum;        /* how many program headers */
    u16 e_shentsize;
    u16 e_shnum;
    u16 e_shstrndx;
} Elf64_Ehdr;

typedef struct {
    u32 p_type;         /* 1 = PT_LOAD, 3 = PT_INTERP, 4 = PT_NOTE... */
    u32 p_flags;        /* 1 = X, 2 = W, 4 = R */
    u64 p_offset;       /* offset in file */
    u64 p_vaddr;        /* target virtual address in RAM */
    u64 p_paddr;
    u64 p_filesz;       /* bytes read from disk */
    u64 p_memsz;        /* bytes in RAM (> p_filesz means .bss!) */
    u64 p_align;
} Elf64_Phdr;

#define PT_LOAD   1
#define PT_INTERP 3
#define PF_X      1
#define PF_W      2
#define PF_R      4

int app_main(int argc, char *argv[], char **envp){
	if (argc < 2){
		m_printf(1, "usage: mini_readelf <file>\n");
		return 1;
	}

	i64 fd = m_openat(AT_FDCWD, argv[1], O_RDONLY, 0);
	if (fd < 0) {
		m_printf(2, "Can't open file.\n");
		return 1;
	}

	i64 size = m_lseek(fd, 0, SEEK_END);
	if (size < (i64)sizeof(Elf64_Ehdr)){
		m_printf(2, "file size too low\n");
		return 1;
	}

	u8 *buf = (u8 *)m_mmap(NULL, (usize)size, PROT_READ, MAP_PRIVATE, (int)fd, 0);
	if ((i64)buf < 0 && (i64)buf >= -4095){
		m_printf(2, "Error mapping file.\n");
		return 1;
	}
	if (!(buf[0] == 0x7f && buf[1] == 'E' && buf[2] == 'L' && buf[3] == 'F')) return 1;
	if (!(buf[4] == 2)) return 1;
	Elf64_Ehdr eh; 
	m_memcpy(&eh, buf, sizeof(eh));
	m_printf(1, "e_type = %u\n", eh.e_type);
	m_printf(1, "e_machine= %u\n", eh.e_machine);
	m_printf(1, "e_entry= 0x%lx\n", eh.e_entry);
	m_printf(1, "e_phoff= %lu\n", eh.e_phoff);
	m_printf(1, "e_phnum= %u\n", eh.e_phnum);

	Elf64_Phdr ph;
	if (eh.e_phoff + (u64)eh.e_phnum * sizeof(Elf64_Phdr) <= (u64)size) {
		for (int i = 0; i <= eh.e_phnum -1; i++){
			m_memcpy(&ph, buf + eh.e_phoff + (u64)i * eh.e_phentsize, eh.e_phentsize);
			if (ph.p_type == PT_LOAD){
				m_printf(1, "p_type = %u\n", ph.p_type);
				m_printf(1, "p_flags = %u\n", ph.p_flags);
				m_printf(1, "p_offset = %lu\n", ph.p_offset);
				m_printf(1, "p_vaddr = %lx\n", ph.p_vaddr);
				m_printf(1, "p_paddr = %lx\n", ph.p_paddr);
				m_printf(1, "p_filesz = %lu\n", ph.p_filesz);
				m_printf(1, "p_memsz = %lu\n", ph.p_memsz);
				m_printf(1, "p_align = %lu\n", ph.p_align);
			}else if (ph.p_type == PT_INTERP && ph.p_filesz > 0 && ph.p_offset <= (u64)size && ph.p_filesz <= (u64)size - ph.p_offset) {
				m_printf(1, "  INTERP: %s\n", (const char *)(buf + ph.p_offset));
			}
		}
	}

	m_munmap(buf, (usize)size); m_close((int)fd); return 0;
}

MINILIB_START(app_main);
