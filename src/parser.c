#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "shell.h"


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
