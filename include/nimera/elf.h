#ifndef NIMERA_ELF_H
#define NIMERA_ELF_H

#include <nimera/types.h>
#include <nimera/abi/syscall.h>
#include <nimera/process.h>

struct vfs_node;

#define ELF_MAX_ARGUMENTS 8U
#define ELF_MAX_ARGUMENT_BYTES 256U

struct elf_argument {
	const char *text;
	u64 length;
};

enum elf_result {
	ELF_OK = 0,
	ELF_NOT_FOUND = -1,
	ELF_INVALID = -2,
	ELF_UNSUPPORTED = -3,
	ELF_NO_MEMORY = -4,
	ELF_BUSY = -5,
	ELF_IO = -6
};

enum elf_result elf_load_user(struct vfs_node *cwd, const char *path,
			      const struct elf_argument *arguments,
			      unsigned int argument_count);
enum elf_result elf_load_user_with_stdio(struct vfs_node *cwd, const char *path,
			      const struct elf_argument *arguments,
			      unsigned int argument_count,
			      const struct process_stdio *stdio);
void elf_user_task_finished(void);
int elf_user_task_active(void);
int elf_install_test_payload(struct vfs_node *root);
const char *elf_error_string(enum elf_result result);
u64 elf_user_base(void);
u64 elf_user_limit(void);
long long elf_user_open(const char *path, u64 flags);
long long elf_user_open_directory(const char *path);
long long elf_user_read(unsigned int handle, char *buffer, u64 length);
long long elf_user_read_directory(unsigned int handle, struct nimera_dir_entry *entry);
long long elf_user_write(unsigned int handle, const char *buffer, u64 length);
enum process_handle_type elf_user_handle_type(unsigned int handle);
struct pipe *elf_user_handle_pipe(unsigned int handle);
long long elf_user_close(unsigned int handle);
long long elf_user_mkdir(const char *path);
long long elf_user_unlink(const char *path);
long long elf_user_rmdir(const char *path);
long long elf_user_open_in_editor(const char *path, u64 length);
long long elf_user_replace_file(const char *path, const char *data, u64 size);
long long elf_user_rename(const char *source, const char *destination);
long long elf_user_getcwd(char *buffer, u64 capacity);
void elf_user_close_all(void);
unsigned int elf_user_open_count(void);
long long elf_user_alloc(u64 bytes);
long long elf_user_free(u64 address);
u64 elf_user_allocation_count(void);

#endif
