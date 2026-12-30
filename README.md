*This project has been created as part of the 42 curriculum by ctrzecik.*

# get_next_line

## Description

`get_next_line` is a C function that reads a file descriptor **one line at a time**.
Each call returns the next line, including its terminating `\n` (unless the line is the
last one of the file and the file does not end with `\n`). When there is nothing left to
read, or when an error occurs, it returns `NULL`.

```c
char	*get_next_line(int fd);
```

The goal of the project is to learn how to keep state between function calls in C with
a **static variable**. `read()` returns blocks of `BUFFER_SIZE` bytes that rarely match
line boundaries, so the bytes read after a `\n` have to be kept somewhere until the
next call.

It works with regular files, standard input, pipes and any other readable file
descriptor. The only external functions used are `read`, `malloc` and `free`.

### Files

| File | Content |
|------|---------|
| `get_next_line.h` | Prototypes, includes and the default `BUFFER_SIZE` (42) |
| `get_next_line.c` | `get_next_line()` itself |
| `get_next_line_utils.c` | Helper functions (see below) |

### Helper functions (`get_next_line_utils.c`)

| Function | Role |
|----------|------|
| `size_t ft_strlen(const char *s)` | Length of a string. |
| `ssize_t ft_strchr(const char *s, int c)` | **Unlike libc `strchr`**, returns the *index* of the first `c` in `s`, or `-1` if it is absent. An index makes it easy to split a line into "up to `\n`" and "after `\n`". |
| `char *ft_strjoin(char const *s1, char const *s2)` | Allocates and returns `s1 + s2`. Neither argument is freed. |
| `char *ft_substr(char const *s, unsigned int start, size_t len)` | Allocates and returns at most `len` characters of `s` starting at `start`. |
| `void ft_update_stash(char *stash, char *content)` | Copies `content` into the static `stash` and NUL-terminates it. With `content == NULL` it empties the stash. |

## Instructions

### Compilation

The project has no `main` and no `Makefile`. Compile it with your own `main.c`:

```sh
cc -Wall -Wextra -Werror -D BUFFER_SIZE=42 get_next_line.c get_next_line_utils.c main.c
```

`-D BUFFER_SIZE=n` sets how many bytes each `read()` call asks for. If you leave it out,
the default value from the header (`42`) is used. `BUFFER_SIZE <= 0` makes the
function always return `NULL`.

### Example `main.c`

```c
#include <fcntl.h>
#include <stdio.h>
#include "get_next_line.h"

int	main(int argc, char **argv)
{
	int		fd;
	char	*line;

	fd = 0;
	if (argc > 1)
		fd = open(argv[1], O_RDONLY);
	line = get_next_line(fd);
	while (line)
	{
		printf("%s", line);
		free(line);
		line = get_next_line(fd);
	}
	if (fd > 0)
		close(fd);
	return (0);
}
```

```sh
./a.out file.txt          # read a file
./a.out < file.txt        # read standard input
cat file.txt | ./a.out    # read a pipe
```

The caller must `free()` every line that is returned.

## Algorithm

### Overview

The function keeps a single static buffer:

```c
static char	stash[BUFFER_SIZE + 1];
```

Between two calls, `stash` holds the bytes that were already read from the file but
not returned yet: everything after the last `\n` returned. It is a NUL-terminated
string. Because it is static, it is zero-initialised (empty) at program start and keeps
its content from one call to the next.

On each call:

1. **Validation.** If `fd < 0` or `BUFFER_SIZE <= 0`, return `NULL`.
2. **Start from the leftover.** `line` is a heap copy of the current `stash`
   (`ft_substr(stash, 0, ft_strlen(stash))`).
3. **Read until a newline is found.** While `line` contains no `\n`
   (`ft_strchr(line, '\n') < 0`):
   - `read(fd, stash, BUFFER_SIZE)`. The stash can be reused as the read buffer
     because its old content is already copied into `line`.
   - `read` returns `-1` (error), or `0` with an empty `line` (nothing left): empty the
     stash, free `line` and return `NULL`.
   - `read` returns `0` with a non-empty `line`: this is the last line and it has no
     `\n`. Empty the stash and return `line` as it is.
   - Otherwise NUL-terminate the bytes read (`stash[bytes_read] = '\0'`), append them
     with `ft_strjoin`, and free the old `line`.
4. **Split the line.** Let `i` be the index of the first `\n` in `line`:
   - `line[i + 1 ...]` (the bytes after the newline) is copied back into `stash` with
     `ft_update_stash`. These are the leftover bytes for the next call.
   - `line[0 ... i]` (up to and including `\n`) is duplicated with `ft_substr` and
     returned. The long `line` is freed.

#### Example (`BUFFER_SIZE = 5`, file `"ab\ncdefg\nh"`)

| Call | stash at start | reads | `line` before split | returned | stash after |
|------|----------------|-------|---------------------|----------|-------------|
| 1 | `""` | `"ab\ncd"` | `"ab\ncd"` | `"ab\n"` | `"cd"` |
| 2 | `"cd"` | `"efg\nh"` | `"cdefg\nh"` | `"cdefg\n"` | `"h"` |
| 3 | `"h"` | `""` (EOF) | `"h"` | `"h"` | `""` |
| 4 | `""` | `""` (EOF) | `""` | `NULL` | `""` |

### Why the leftover always fits in `stash`

The leftover is always shorter than `BUFFER_SIZE`, so it never overflows the
`BUFFER_SIZE + 1` array:

- If the `\n` was already in the old stash, the leftover is a part of the old stash,
  so it is shorter than the old stash, which was at most `BUFFER_SIZE` bytes.
- Otherwise the first `\n` is in the **last** block read, because the earlier blocks
  had none. The leftover is the part of that block after the `\n`, so it is at most
  `BUFFER_SIZE - 1` bytes.

### Error handling

Any error (a `read()` failure, an invalid fd or a failed `malloc`) returns `NULL` and
leaves no memory allocated:

- On `read()` failure the stash is emptied. If the program then opens a new file
  that gets the same fd number, reading starts from the beginning, with no old bytes
  left over.
- If an allocation fails, the loop condition (`while (line && ...)`) stops reading,
  the stash is emptied and `NULL` is returned. Nothing is dereferenced through a
  `NULL` pointer.
- Every string allocated inside the function is either freed or returned to the
  caller.

### Why this approach

- **A static array instead of a static pointer.** The state lives in `.bss`, not on
  the heap. Nothing allocated stays alive between calls, so even if the caller stops
  reading before EOF, Valgrind reports `0 bytes in use at exit`, with no "still
  reachable" blocks. There is also never a stash to free on error.
- **One buffer for the stash and for `read()`.** No extra allocation is needed for
  the read buffer.
- **Reads as little as possible.** The function stops calling `read()` as soon as
  the current line is complete. It never reads the whole file in advance. If the
  leftover already contains a full line, it does not call `read()` at all.
- **Simple invariant.** "`stash` is the unread part of the last block, as a C string"
  is easy to reason about and to check.

### BUFFER_SIZE = 1, 9999, 10000000: does it still work, and why?

Yes. All three sizes are covered by the tests.

- **1**: each `read` returns 1 byte, so a line of length `L` needs `L` calls to `read`
  and `L` joins. This is slow for very long lines (the joins cost `O(L²)` in total) but
  correct.
- **9999 / 10000000**: one `read` may load many lines at once. They stay in `stash`
  and are served by the next calls without reading again. The `stash` array is
  `static`, so it lives in `.bss` and not on the stack: a 10 MB buffer does not cause
  a stack overflow. Each call copies the leftover, so the cost of one call grows with
  `min(BUFFER_SIZE, size of the rest of the file)`.

### Limitations

- **One fd at a time** (mandatory part): there is a single stash, so mixing several
  file descriptors in the same program mixes their leftovers. The bonus part, which
  handles several fds at once, is not implemented.
- **`BUFFER_SIZE` must be a compile-time constant**, because it sizes a static array.
  `0` and `-1` compile and make the function return `NULL`. Values below `-1` are
  rejected by the compiler (negative array size).
- **Binary files** (with `\0` bytes) are undefined behaviour, as the subject allows:
  the stash is handled as a C string.

## Resources

### References

- `read(2)` manual: <https://man7.org/linux/man-pages/man2/read.2.html>
- `malloc(3)` / `free(3)` manual: <https://man7.org/linux/man-pages/man3/malloc.3.html>
- Storage duration and static variables in C (cppreference):
  <https://en.cppreference.com/w/c/language/storage_duration>
- File descriptors: <https://en.wikipedia.org/wiki/File_descriptor>
- Valgrind quick start: <https://valgrind.org/docs/manual/quick-start.html>
- Community testers: [gnlTester](https://github.com/Tripouille/gnlTester),
  [francinette](https://github.com/xicodomingues/francinette)

### Use of AI

AI (Claude, by Anthropic) was used **after the implementation was written**, for:

- **Code review** against the subject: edge cases, memory handling and the Norm. This
  review led to these changes:
  - a loop in `ft_update_stash` that zero-filled the whole stash on every call was
    removed. With `BUFFER_SIZE=10000000` it made a 3000-line file take about 37 s;
  - `NULL` checks after allocations in `get_next_line` were added. Before, a failed
    `malloc` caused a segmentation fault;
  - a `BUFFER_SIZE <= 0` check was added, together with the removal of the
    `i < BUFFER_SIZE` comparisons, which made `-D BUFFER_SIZE=0` fail to compile with
    `gcc -Werror`;
  - a commented-out test `main` and a trailing whitespace in the header were removed.
- **Writing a local test harness** (not submitted). It compares the output with the
  original files for many `BUFFER_SIZE` values, reads from stdin and slow pipes,
  simulates `read()` errors and `malloc` failures, and runs everything under Valgrind
  and AddressSanitizer.
- **Drafting this README.**
# get_next_line
