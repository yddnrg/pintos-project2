#include "userprog/syscall.h"
#include <stdio.h>
#include <syscall-nr.h>
#include "threads/interrupt.h"
#include "threads/thread.h"

#include "process.h"
#include <threads/vaddr.h>
#include "pagedir.h"
#include <devices/shutdown.h>

static void syscall_handler(struct intr_frame *);

/* define by rym*/
static int get_user(const uint8_t *uaddr);
void *check_ptr(const void *vaddr);
void *check_ptr_by_type(int *ptr);
void sys_halt(void);
void sys_exit(int status);
int sys_exec(const char *cmd_line);
int sys_wait(int pid);
bool sys_create(const char *filename, unsigned fileinitial_size);
bool sys_remove(const char *file);
int sys_open(const char *file);
int sys_filesize(int fd);
int sys_read(int fd, void *buffer, unsigned fdbuffersize);
int sys_write(int fd, const void *buffer, unsigned fdbuffersize);
void sys_seek(int fd, unsigned fdposition);
unsigned sys_tell(int fd);
void sys_close(int fd);
/* over */

void syscall_init(void)
{
	intr_register_int(0x30, 3, INTR_ON, syscall_handler, "syscall");
}

/*
 根据中断类型的不同进行不同的系统调用
 realized by rym 
*/
static void
syscall_handler(struct intr_frame *f UNUSED)
{
	int *ptr = f->esp;

	check_ptr(ptr); /* edit by rym */
	check_ptr_by_type(ptr);

	int system_call = *ptr;

	switch (system_call)
	{
	case SYS_HALT:
		sys_halt();
		break;

	case SYS_EXIT:
		sys_exit(*(ptr + 1));
		break;

	case SYS_EXEC:
		f->eax = sys_exec(*(ptr + 1));
		break;

	case SYS_WAIT:
		f->eax = sys_wait(*(ptr + 1));
		break;

	case SYS_CREATE:
		f->eax = sys_create(*(ptr + 4), *(ptr + 5));
		break;

	case SYS_REMOVE:
		f->eax = sys_remove(*(ptr + 1));
		break;

	case SYS_OPEN:
		f->eax = sys_open(*(ptr + 1));
		break;

	case SYS_FILESIZE:
		f->eax = sys_filesize(*(ptr + 1));
		break;

	case SYS_READ:
		f->eax = sys_read(*(ptr + 5), *(ptr + 6), *(ptr + 7));
		break;

	case SYS_WRITE:
		f->eax = sys_write(*(ptr + 5), *(ptr + 6), *(ptr + 7));
		break;

	case SYS_SEEK:
		sys_seek(*(ptr + 4), *(ptr + 5));
		break;

	case SYS_TELL:
		f->eax = sys_tell(*(ptr + 1));
		break;

	case SYS_CLOSE:
		sys_close(*(ptr + 1));
		break;

	default:
		sys_exit(-1);
	}
}

/* 
根据中断类型检查指针
realized by rym 
*/
void *
check_ptr_by_type(int *ptr)
{
	int system_call = *ptr;

	switch (system_call)
	{
	case SYS_EXIT:
	case SYS_WAIT:
	case SYS_FILESIZE:
	case SYS_TELL:
	case SYS_CLOSE:
		check_ptr(ptr + 1);
		break;

	case SYS_EXEC:
	case SYS_REMOVE:
	case SYS_OPEN:
		check_ptr(ptr + 1);
		check_ptr(*(ptr + 1));
		break;

	case SYS_CREATE:
		check_ptr(ptr + 5);
		check_ptr(*(ptr + 4));
		break;

	case SYS_READ:
	case SYS_WRITE:
		check_ptr(ptr + 7);
		check_ptr(*(ptr + 6));
		break;

	case SYS_SEEK:
		check_ptr(ptr + 5);
		break;

	default:
		sys_exit(-1);
	}
}

static int
get_user(const uint8_t *uaddr)
{
	int result;
	asm("movl $1f, %0; movzbl %1, %0; 1:"
		: "=&a"(result)
		: "m"(*uaddr));
	return result;
}

/* 
检查指针
realized by rym 
*/
void *
check_ptr(const void *vaddr)
{
	/* 检查是否为空指针 */
	if (vaddr == NULL)
	{
		sys_exit(-1);
	}

	/* 检查是否是合法user指针 */
	if (!is_user_vaddr(vaddr))
	{
		sys_exit(-1);
	}
	/* 检查是否是有效user页 */
	void *ptr = pagedir_get_page(thread_current()->pagedir, vaddr);
	if (!ptr)
	{
		sys_exit(-1);
	}
	uint8_t *check_byteptr = (uint8_t *)vaddr;
	for (uint8_t i = 0; i < 4; i++)
	{
		if (get_user(check_byteptr + i) == -1)
		{
			sys_exit(-1);
		}
	}

	return ptr;
}

/* 
根据状态码退出
realized by rym
*/
void sys_exit(int status)
{
	thread_current()->exit_code = status;
	thread_exit();
}

/* 
写入文件，只完成了fd=1
realized by rym
*/
int sys_write(int fd, const void *buffer, unsigned fdbuffersize)
{
	if (fd == 1)
	{
		putbuf(buffer, fdbuffersize);
		return fdbuffersize;
	}
}
void sys_halt(void)
{
	shutdown_power_off();
}
int sys_exec(const char *cmd_line)
{
	return process_execute(cmd_line);
}
int sys_wait(int pid)
{
	return process_wait(pid);
}
bool sys_create(const char *filename, unsigned fileinitial_size)
{
	return false;
}
bool sys_remove(const char *file)
{
	return false;
}
int sys_open(const char *file)
{
	return 0;
}
int sys_filesize(int fd)
{
	return 0;
}
int sys_read(int fd, void *buffer, unsigned fdbuffersize)
{
	return 0;
}
void sys_seek(int fd, unsigned fdposition)
{
	return;
}
unsigned sys_tell(int fd)
{
	return 0;
}
void sys_close(int fd)
{
	return;
}
