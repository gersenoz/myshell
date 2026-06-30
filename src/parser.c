#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stddef.h>
#include <stdbool.h>
#include <ctype.h>
#include "shell.h"

#define MAX_LEN 1024
#define MAX_TOKEN_LEN 500

typedef struct {
	const char *input;
	size_t pos;
	const size_t len;
} Lexer;

typedef enum {
	PARSE_NONE,
	PARSE_OK,
	PARSE_ERROR 
} ParseResult;

ParseResult parse_command(Lexer *lexer, Command *command);
ParseResult parse_redirect(Lexer *lexer, Command *command);
ParseResult parse_token(Lexer *lexer, char *buf);
ParseResult parse_fd(Lexer *lexer, int *fd);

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
	command->redirects = malloc(sizeof(Redirect) * 50);


	int num_pipes = 1;
	int num_cmds = 1;
	int num_args = 0;
		
	Lexer lexer = {
		.input = input,
		.pos = 0,
		.len = strlen(input)
	};

	while (lexer.pos < lexer.len) {
		ParseResult res = parse_command(&lexer, command);

		if (res == PARSE_ERROR) {
			return NULL;
		} else if (res == PARSE_NONE) {
			break;
		}

		char c = lexer.input[lexer.pos];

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
		lexer.pos++;
	}
	pipeline->num_commands = num_cmds;
	list->num_pipelines = num_pipes;
	return list;
}

ParseResult parse_command(Lexer *lexer, Command *command) {
	const char *input = lexer->input;
	size_t *pos = &lexer->pos;	
	size_t len = lexer->len;

	while (input[*pos] != '\0') {

		while (input[*pos] == ' ' && *pos < len) {
			(*pos)++;
		} 

		if (*pos >= len) {
			return (command->argc == 0) ? PARSE_NONE : PARSE_OK;
		}
		
		char c = input[*pos];
		
		if (strchr("|;", c) != NULL) {
			if (command->argc == 0) {
				fprintf(stderr, "myshell: syntax error near unexpected token: %c\n", input[c]);
				return PARSE_ERROR;
			}
			return PARSE_OK;
		}

		ParseResult rc = parse_redirect(lexer, command);
		if (rc == PARSE_ERROR) {
			return PARSE_ERROR;
		}
		if (rc == PARSE_NONE) {
			char buf[MAX_TOKEN_LEN];
			ParseResult arg_rc = parse_token(lexer, buf);
			if (arg_rc == PARSE_ERROR) return PARSE_ERROR;
			if (arg_rc == PARSE_OK) {
				command->args[command->argc++] = strdup(buf);
			}
		}
	}
	return (command->argc == 0) ? PARSE_NONE : PARSE_OK;
}

ParseResult parse_fd(Lexer *lexer, int *fd) {
	const char *input = lexer->input;
	char c = input[lexer->pos];
	int k = 0;

	if (isdigit((unsigned char)c)) {
		char buf[11];

		while (k < 10 && isdigit((unsigned char)input[lexer->pos + k])) {
			buf[k] = input[lexer->pos + k];
			k++;
		}
		buf[k] = '\0';
		*fd = atoi(buf);
		if (*fd > 1023) {
			fprintf(stderr, "myshell: %s: Bad file descriptor\n", buf);
			return PARSE_ERROR;
		}

		lexer->pos += k;
		return PARSE_OK;
	} else {
		return PARSE_NONE;
	}
}

ParseResult parse_redirect(Lexer *lexer, Command *cmd) {
	const char *input = lexer->input;
	char c = input[lexer->pos];
	if (!isdigit((unsigned char)c) && (strchr("<>&", c) == NULL)) {
		return PARSE_NONE;
	}

	int source;
	size_t *pos = &lexer->pos;
	size_t saved_pos = *pos;
	
	ParseResult src_rc = parse_fd(lexer, &source);
	
	if (src_rc == PARSE_ERROR) {
		*pos = saved_pos;
		return src_rc;
	}	

	/*
	bool is_redir_shorthand = strncmp("&>", &input[*pos], 2) == 0 || strncmp(">&", &input[*pos], 2) == 0;
	if (is_redir_shorthand && src_rc == PARSE_NONE) {
		Redirect *stdout_redir = &cmd->redirects[cmd->num_redir];
		Redirect *stderr_redir = &cmd->redirects[cmd->num_redir];
		*pos += 2;
		stdout_redir->append = 0;	
		stderr_redir->append = 0;	
		stdout_redir->redir_type = WRITE;	
		stderr_redir->redir_type = WRITE;	
		char buf[500];
		ParseResult arg_rc = parse_token(lexer, buf);
		if (arg_rc == PARSE_ERROR) {
			return arg_rc;
		} else if (arg_rc == PARSE_OK) {
			stdout_redir->dest_type = DEST_FILE;
			stderr_redir->dest_type = DEST_FILE;
			stdout_redir->dest.filename = strdup(buf);
			stderr_redir->dest.filename = strdup(buf);
		}

	}
	*/

	Redirect *redirect = &cmd->redirects[cmd->num_redir];
	*redirect = (Redirect){0};
	if (strncmp(">>", &input[*pos], 2) == 0) {
		redirect->source = (src_rc == PARSE_OK) ? source : 1;
		*pos += 2;		
		redirect->append = 1;
		redirect->redir_type = WRITE;
	} else if (strncmp(">", &input[*pos], 1) == 0) {
		redirect->source = (src_rc == PARSE_OK) ? source : 1;
		*pos += 1;
		redirect->append = 0;
		redirect->redir_type = WRITE;
	} else if (strncmp("<", &input[*pos], 1) == 0) {
		redirect->source = (src_rc == PARSE_OK) ? source : 0;
		*pos += 1;
		redirect->redir_type = READ;
	} else {
		*pos = saved_pos;
		return PARSE_NONE;
	}

	bool has_ampersand = input[*pos] == '&';

	if (has_ampersand) {
		*pos += 1;
		int dest;
		ParseResult dest_rc = parse_fd(lexer, &dest);
		if (dest_rc == PARSE_ERROR) {
			return dest_rc;
		} else if (dest_rc == PARSE_NONE) {
			fprintf(stderr, "Invalid destination file descriptor\n");
			return PARSE_ERROR;
		} else if (dest_rc == PARSE_OK) {
			redirect->dest_type = DEST_FD;
			redirect->dest.fd = dest;
		}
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


	const char *input = lexer->input;
	size_t *pos = &lexer->pos;
	const size_t len = lexer->len;

	while (input[*pos] == ' ' && *pos < len) {
		(*pos)++;
	}

	while (*pos < len) {
		c = input[*pos];
		if (in_quote) {
			if (quote_char == c) {
				in_quote = 0;
			} else {
				buf[k++] = c;
			}
		} else {
			if (c == '"' || c == '\'') {
				in_quote = 1;
				quote_char = c;
			} else if (strchr(" |;", c) != NULL) {
				(*pos)++;	
				buf[k] = '\0';
				return PARSE_OK;
			} else {
				buf[k++] = c;
			}
		}
		(*pos)++;
	}
	buf[k] = '\0';

	while (input[*pos] == ' ' && *pos < len) {
		(*pos)++;
	}
	return PARSE_OK;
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
