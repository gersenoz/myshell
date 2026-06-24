#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "shell.h"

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
	int len = strlen(input);
	int i = 0;

	while (i < len) {
		while (i < len && input[i] == ' ') {
			i++;	
		}
		if (i >= len) {
			break;
		}

		if (strchr(";|", input[i]) && num_args == 0) {
			fprintf(stderr, "bash: syntax error near unexpected token: %c\n", input[i]);
		}

		char c;
		int in_quote = 0;
		char quote_char = 0;
		char buf[500];
		int k = 0;

		while (i < len) {
			c = input[i];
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
					i++;	
					break;
				} else {
					buf[k++] = c;
				}
			}
			i++;
		}
		buf[k] = '\0';
		if (k > 0) {
			command->args[num_args++] = strdup(buf);
			command->argc = num_args;
		}
		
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
