#include <math.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <assert.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>

#include <stdlib.h>

#define		N_FLAG			0x1U
#define		B_FLAG			0x2U
#define		S_FLAG			0x4U

#define		BUFFER_LEN		0x10000U

static int simple_cat(int fd, const char *fname) {
	ssize_t read_bytes = 0;
	char buf[BUFFER_LEN] = { 0 };
	int err = 0;
	while ((read_bytes = read(fd, buf, BUFFER_LEN)) > 0) {
		ssize_t write_bytes = write(STDOUT_FILENO, buf, read_bytes);
		if (write_bytes < 0) {
			err = errno;
			fprintf(stderr, "cat: Error writing to stdout: %s\n", strerror(err));
			break;
		}
		memset(buf, 0, BUFFER_LEN);
	}
	if (read_bytes < 0 || err > 0) {
		if (err == 0)
			err = errno;
		fprintf(stderr, "cat: %s: Error encountered: %s\n", fname, strerror(err));
		return 1;
	}

	return 0;
}

static inline int get_num_digits(size_t lnum) {
	return log10(lnum) + 1;
}

static void add_ln(size_t l_no, char *buf, int num_digits, int index) {
	buf[index + num_digits] = ' ';
	while (l_no > 0) {
		num_digits--;
		char digit = (l_no % 10) + '0';
		buf[index + num_digits] = digit;
		l_no /= 10;
	}
}

static int flush_buf(char *buf, size_t index) {
	assert(index <= BUFFER_LEN);
	int ret = 0;
	ssize_t write_bytes = write(STDOUT_FILENO, buf, index);
	if (write_bytes < 0) {
		int err = errno;
		fprintf(stderr, "cat: Error writing to stdout: %s\n", strerror(err));
		ret = 1;
	}
	if (write_bytes < (ssize_t)index) {
		fprintf(stderr, "cat: Write error: Fewer bytes written than expected\n");
		ret = 1;
	}

	memset(buf, 0, BUFFER_LEN);
	return ret;
}

static int cat_flags(int fd, const char *fname, int flag) {
	int line_flag = flag & N_FLAG;
	int skip_flag = flag & S_FLAG;
	int blank_flag = flag & B_FLAG;

	ssize_t read_bytes = 0;
	size_t line_number = 1;
	char buf[BUFFER_LEN] = { 0 };
	char temp_buf[BUFFER_LEN] = { 0 };
	int err = 0;

	if (blank_flag)
		line_flag = 0;

	ssize_t index = 0;
	int isFirst = 1, isNeeded = 1, could_be_blank = 1, sflag_newline_counter = 1;
	while ((read_bytes = read(fd, buf, BUFFER_LEN)) > 0) {
		int errFlag = 0;
		ssize_t i = 0;

		while (i < read_bytes) {
			int skip_number = 0;
			if (buf[i] == '\n' && blank_flag && could_be_blank) {
				skip_number = 1;
			} else {
				could_be_blank = 0;
			}

			if (buf[i] == '\n' && skip_flag && sflag_newline_counter > 1) {
				i++; continue;
			} else if (buf[i] == '\n' && skip_flag && sflag_newline_counter > 0) {
				sflag_newline_counter++;
			} else {
				sflag_newline_counter = 0;
			}

	proc_start:
			if ((line_flag || blank_flag) && (skip_number == 0) && (isFirst || isNeeded)) {
				int n = get_num_digits(line_number);
				if (index + n + 1 < BUFFER_LEN) {
					add_ln(line_number, temp_buf, n, index);
					index += (n + 1);
					isFirst = 0;
					isNeeded = 0;
				} else {
					int ret = flush_buf(temp_buf, index);
					if (ret > 0) {
						err = 1;
						errFlag = 1;
						break;
					}
					index = 0;
					goto proc_start;
				}
			}

			if (index >= BUFFER_LEN) {
				int ret = flush_buf(temp_buf, index);
				if (ret > 0) {
					err = 1;
					errFlag = 1;
					break;
				}
				index = 0;
			}

			temp_buf[index] = buf[i];
			if ((line_flag || blank_flag) && buf[i] == '\n') {
				isNeeded = 1;
				if (could_be_blank == 0)
					line_number++;
			}
			if (blank_flag && buf[i] == '\n')
				could_be_blank = 1;
			if (skip_flag && buf[i] == '\n')
				sflag_newline_counter++;

			index++; i++;
		}

		if (errFlag)
			break;
	}
	if (err == 0 && index > 0) {
		int ret = flush_buf(temp_buf, index);
		if (ret > 0) {
			return 1;
		}
	}

	if (read_bytes < 0 || err > 0) {
		if (err == 0)
			err = errno;
		fprintf(stderr, "cat: %s: Error encountered: %s\n", fname, strerror(err));
		return 1;
	}

	return 0;
}

static int cat_helper(int fd, const char *fname, int flag) {
	if (flag == 0) {
		return simple_cat(fd, fname);
	}
	return cat_flags(fd, fname, flag);
}

static int argparse(const char *args) {
	int flag = 0;
	int errflag = 0;
	while (*args != '\0') {
		switch(*args) {
			case 'n': flag |= N_FLAG; break;
			case 'b': flag |= B_FLAG; break;
			case 's': flag |= S_FLAG; break;
			default: errflag = 1; break;
		}
		if (errflag)
			break;
		args++;
	}

	if (errflag)
		return -1;
	return flag;
}

int main(int argc, const char *const *argv) {
	if (argc < 2) {
		cat_helper(STDIN_FILENO, "stdout", 0);
	}

	int errFlag = 0;
	int flag = 0;
	for (int i = 1; i < argc; i++) {
		if (argv[i][0] == '-') {
			int ret = argparse(&argv[i][1]);
			if (-1 != ret)
				flag |= ret;
			else {
				errFlag = 1;
				fprintf(stderr, "Error with flag\n");
				break;
			}
			continue;
		}

		int fd = open(argv[i], O_RDONLY);
		if (-1 == fd) {
			int err = errno;
			errFlag = 1;
			if (ENOENT == err)
				fprintf(stderr, "cat: %s: No such file or directory\n", argv[i]);
			else
				fprintf(stderr, "cat: Error opening the file: %s", strerror(err));
			continue;
		}

		if (cat_helper(fd, argv[i], flag)) {
			errFlag = 1;
		}

		close(fd);
	}

	return errFlag;
}
