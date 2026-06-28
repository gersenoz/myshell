#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stddef.h>
#include <stdbool.h>
#include "shell.h"

#define MAX_LEN 1024

typedef struct {
	const char *input;
	size_t pos;
	size_t len;
} Lexer;

typedef enum {
	PARSE_NONE,
	PARSE_OK,
	PARSE_ERROR 
} ParseResult;

/*
CommandList *parser(char *input) {
	CommandList *list = malloc(sizeof(CommandList));
	list->pipelines = malloc(sizeof(Pipeline) * 50);
	int i = 0;

	char *saveptr;
	char *token = strtok_r(input, ";", &saveptr);
	while (token != NULL) {
		Pipeline *pipeline = malloc(sizeof(Pipeline));
		pipeline->commands = malloc(sizeof(Command) * 50);
		int j = 0;

		char *saveptr2;
		char *token2 = strtok_r(token, "|", &saveptr2);
		while (token2 != NULL) {
			Command *command = malloc(sizeof(Command));
			command->args = malloc(sizeof(char *) * 50);
			int k = 0;

			char *saveptr3;
			char *token3 = strtok_r(token2, " ", &saveptr3);
			while(token3 != NULL) {
				command->args[k++] = token3;
				token3 = strtok_r(NULL, " ", &saveptr3);
			}
			command->argc = k;
			command->args[k] = NULL;
			pipeline->commands[j++] = *command;
			token2 = strtok_r(NULL, "|", &saveptr2);
		}
		pipeline->num_commands = j;
		list->pipelines[i++] = *pipeline;
		token = strtok_r(NULL, ";", &saveptr);
	}
	list->num_pipelines = i;
	return list;
}
*/

CommandList *parser(char *input) {
	CommandList *list = malloc(sizeof(CommandList));
	list->pipelines = malloc(sizeof(Pipeline) * 50);
	Pipeline *pipeline = &list->pipelines[0];
	pipeline->commands = malloc(sizeof(Command) * 50);
	Command *command = &pipeline->commands[0];
	command->args = malloc(sizeof(char *) * 50);


	int num_pipes = 1;
	int num_cmds = 1;
	int num_args = 0;
		
	Lexer lexer = {
		.input = input,
		.pos = 0,
		.len = strlen(input)
	};

	while (lexer.pos < len) {
		ParseResult res = parse_command(&input, &buf, &c, &i);

		if (c == ';') {
			pipeline->num_commands = num_cmds;

			pipeline = &list->pipelines[num_pipes++];
			pipeline->commands = malloc(sizeof(Command) * 50);
			command = &pipeline->commands[0];
			command->args = malloc(sizeof(char *) * 50);
			num_cmds = 1;
			num_args = 0;
		} else if (c == '|') {
			command = &pipeline->commands[num_cmds++];
			command->args = malloc(sizeof(char *) * 50);
			num_args = 0;
		}
	}
	pipeline->num_commands = num_cmds;
	list->num_pipelines = num_pipes;
	return list;
}

ParseResult parse_command(Lexer *lexer, Command *command) {
	char c;
	Redirects *redirects = malloc(sizeof(Redirects));

	while (input[*i] != '\0') {
		char c = input[*i];

		while (c == ' ' && pos < len) {
			pos++;
		} 
		if (pos >= len) {
			return PARSE_NONE;
		}

		if (strchr("|;", c) != NULL) {
			return PARSE_OK;
		}

		int rc = parse_redirect(lexer, redirects);
		if (rc == 0) {
			char buf[500];
			rc = parse_token(input, buf, &i);
			if (k > 0) {
				command->args[num_args++] = strdup(buf);
				command->argc = num_args;
			}
		}
		
		return rc;
	}
}

ParseResult parse_fd(Lexer *lexer, int *fd, int *offset) {
	char *input = lexer->input;
	char c = input[lexer->pos + *offset];
	int k = 0;

	if (isdigit((unsigned char)c)) {
		char buf[11];

		while (k < 10 && isdigit((unsigned char)input[lexer->pos + *offset + k])) {
			buf[k] = input[lexer->pos + *offset + k];
			k++;
		}
		buf[k] = '\0';
		*fd = atoi(buf);
		if (*fd > 1023) {
			fprintf(stderr, "myshell: %s: Bad file descriptor\n", buf);
			return PARSE_ERROR;
		}

		*offset += k;
		return PARSE_OK;
	} else {
		return PARSE_NONE;
	}
}

ParseResult parse_redirect(Lexer *lexer, Command *cmd) {
	char *input = lexer->input;
	char c = input[lexer->pos];
	if (!isdigit((unsigned char)c) && (strchr("<>&", c) == NULL)) {
		return PARSE_NONE;
	}

	int source;
	int offset = 0;
	Redirect *redirect = &cmd->redirect[cmd->num_redir];

	ParseResult src_rc = parse_fd(lexer, &source, &offset);
	
	if (src_rc == PARSE_ERROR) return src_rc;
	
	if (strncmp(">>", &input[lexer->pos + offset], 2) == 0) {
		redirect->source = (src_rc == PARSE_OK) ? source : 1;
		offset += 2;		
		redirect->append = 1;
		redirect->redir_type = WRITE;
	} else if (strncmp(">", &input[lexer->pos + offset], 1) == 0) {
		redirect->source = (src_rc == PARSE_OK) ? source : 1;
		offset += 1;
		redirect->append = 0;
		redirect->redir_type = WRITE;
	} else if (strncmp("<", &input[lexer->pos + offset], 1) == 0) {
		redirect->source = (src_rc == PARSE_OK) ? source : 0;
		offset += 1;
		redirect->redir_type = READ;
	} else {
		return PARSE_NONE;
	}

	bool has_ampersand = input[lexer->pos + offset] == '&';
	lexer->pos += offset;

	if (has_ampersand) {
		lexer->pos += 1;
		int dest;
		int dest_off = 0;
		ParseResult dest_rc = parse_fd(lexer, &dest, &dest_off);
		if (dest_rc == PARSE_ERROR) {
			return dest_rc;
		} else if (dest_rc == PARSE_NONE) {
			fprintf(stderr, "Invalid destination file descriptor\n");
			return PARSE_ERROR;
		} else if (dest_rc == PARSE_OK) {
			redirect->dest_type = DEST_FD;
			redirect->dest.fd = dest;
		}
		lexer->pos += dest_off;
	} else {
		char buf[500];
		ParseResult arg_rc = parse_token(lexer, buf);
		if (arg_rc == PARSE_ERROR) {
			return arg_rc;
		} else if (arg_rc == PARSE_OK) {
			redirect->dest_type = DEST_FILE;
			redirect->dest.filename = strdup(buf);
		}

	}
	cmd->num_redir += 1;
	return PARSE_OK;
}

ParseResult parse_token(Lexer *lexer, char *buf) {
	int in_quote = 0;
	char quote_char = 0;
	int k = 0;
	char c;

	int pos = lexer->pos;
	int len = lexer->len;

	while (input[pos] == ' ' && pos < len) {
		pos++;
	}

	if (strchr("<>&;|", input[pos]) && num_args == 0) {
		fprintf(stderr, "bash: syntax error near unexpected token: %c\n", input[i]);
		return PARSE_ERROR;
	}

	while (pos < len) {
		c = input[pos];
		if (in_quote) {
			if (quote_char == c) {
				in_quote = 0;
			} else {
				buf[k++] = c;
			}
		} else {
			if (c == '"' || c == '\'') {
				in_quote = 1;
				quote_char = *c;
			} else if (strchr(" |;", c) != NULL) {
				(*i)++;	
				return PARSE_OK;
			} else {
				buf[k++] = c;
			}
		}
		pos++;
	}
	buf[k] = '\0';

	while (input[pos] == ' ' && pos < len) {
		pos++;
	}

}
/*
void parse(char *input, char **args, char splitter) {
	char **args = malloc(sizeof(char *) * 50);
	if (args == NULL) {
		exit(1);
	}

	while (input[i] != '\0') {
		while (input[i] == splitter) {
			i++;
		}
		
		char buf[500];
		
		int walk_index = 0;
		while (input[i + walk_index] != splitter && input[i + walk_index] != '\0') {
			buf[walk_index] = input[i + walk_index];
			walk_index++;
		}
		buf[walk_index] = '\0';

		char *arg = malloc(strlen(buf) + 1);
		strcpy(arg, buf);

		args[argc++] = arg;

		while (input[i] != '\0' && input[i] != splitter) {
			i++;
		}
	}

	if (splitter == ' ') {
		args[argc] = NULL;
	}
	
}
*/

/*
int main(int argc, char *argv[]) {
	if (argc > 2) {
		return 1;
	}

	char **args = parser(argv[1]);
	for (int i = 0; args[i] != NULL; i++) {
		printf("%s\n", args[i]);
	}

	for (int i = 0; args[i] != NULL; i++) {
		free(args[i]);
	}
	free(args);
	return 0;
}
*/
