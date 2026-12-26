#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/types.h>

#include "linked_list.h"

typedef struct {
	ssize_t start;
	ssize_t len;
} word_meta;

static int strip_string(const char * line, char **copy, ssize_t orig_len, ssize_t *reduced_len) {
	if (NULL == line || NULL == copy || 0 == orig_len || NULL == reduced_len || NULL != *copy) {
		return -1;
	}

	ssize_t i = 0, j = orig_len - 1;
	while (i <= j && isspace(line[i])) i++;
	while (j  > i && isspace(line[j])) j--;

	if (i > j) {
		fprintf(stderr, "shell: Empty command: %s\n", line);
		return -1;
	}

	*reduced_len = j - i + 1;
	*copy = (char *)malloc(*reduced_len + 1);
	memcpy(*copy, line + i, *reduced_len);
	(*copy)[*reduced_len] = '\0';

	return 0;
}

static int get_num_word(const char * cmd, const ssize_t len, linked_list_t **list) {
	if (NULL == cmd || 0 == len) {
		return -1;
	}

	int num_words = 0;
	ssize_t start = 0, i = 0;

	int ret = create_and_init_list(list);
	if (-1 == ret) {
		return -1;
	}

	for (; i < len; i++) {
		if (cmd[i] == ' ') {
			ssize_t word_len = i - start;
			if (word_len > 0) {
				num_words++;
				word_meta* word = (word_meta *)malloc(sizeof(word_meta));
				if (NULL == word) {
					destroy_list(list, NULL);
					return -1;
				}

				word->start = start;
				word->len = word_len;
				int ret = add_node(list, (void *)word, NULL);
				if (-1 == ret) {
					destroy_list(list, NULL);
					return ret;
				}
			}
			start = i + 1;
		} else if (cmd[i] == '\\') {
			i++;
		} else if (cmd[i] == '"') {
			while (i < len && cmd[++i] != '"');
			if (i >= len) {
				return -1;
			}
		}
	}
	if (start < i) {
		num_words++;
		word_meta* word = (word_meta *)malloc(sizeof(word_meta));
		if (NULL == word) {
			destroy_list(list, NULL);
			return -1;
		}

		word->start = start;
		word->len = i - start;
		int ret = add_node(list, (void *)word, NULL);
		if (-1 == ret) {
			destroy_list(list, NULL);
			return ret;
		}
	}

	return num_words;
}

static int parse_cmd(const char * cmd, const ssize_t len) {
	if (NULL == cmd || 0 == len) {
		return -1;
	}

	linked_list_t *word_meta_list = NULL;
	linked_list_t *word_list = NULL;
	int num_words = get_num_word(cmd, len, &word_meta_list);
	assert((size_t)num_words == word_meta_list->size);

	node_t *head = word_meta_list->head;
	while (NULL != head) {
		word_meta *meta = (word_meta *)head->payload;
		ssize_t start = meta->start;
		ssize_t len = meta->len;
		char *string = (char *)malloc(len + 1);
		for (ssize_t i = 0; i < len; i++) {
			string[i] = cmd[start + i];
		}
		string[len - 1] = '\0';
		printf("%s\n", string);
	}

	destroy_list(&word_meta_list, NULL);
	return 0;
}

int main(void) {
	while (1) {
		printf("shell> ");

		char *line = NULL;
		size_t cap = 0;
		ssize_t len = getline(&line, &cap, stdin);
		if (len < 0 || NULL == line) {
			fprintf(stderr, "shell: Error occurred reading input from shell.\n");
			return -1;
		}

		if (line[len - 1] == '\n') {
			line[len - 1] = '\0';
			len--;
		}

		char *cmd = NULL;
		ssize_t cmd_len = 0;
		int ret = strip_string(line, &cmd, len, &cmd_len);
		if (-1 == ret) {
			return ret;
		} else {
			free(line);
			line = NULL;
		}

		if ((strncmp(cmd, "exit", sizeof("exit")) == 0) || (strncmp(cmd, "EXIT", sizeof("exit")) == 0)) {
			break;
		}

		ret = parse_cmd(cmd, cmd_len);

		// Main shell logic
		/*
		pid_t id = fork();
		if (-1 == id) {
			fprintf(stderr, "shell: Error occurred executing the command: %s\n", cmd);
			return -1;
		} else if (0 == id) {
			const char *argv[] = { cmd, NULL };
			int ret = execvp(cmd, argv);
			if (ret < 0) {
				fprintf(stderr, "shell: Error occurred executing the command: %s\n", cmd);
				return -1;
			}
		} else {
			int ret = waitpid(id, NULL, 0);
			if (ret < 0) {
				fprintf(stderr, "shell: Error occurred executing the command: %s\n", cmd);
				return -1;
			}
		}
		*/
	}

	return 0;
}
