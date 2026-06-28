#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <stddef.h>
#include <sys/wait.h>
#include "shell.h"

void print_command_list(CommandList *cmdlist) {
	printf("Command List: \n");
	printf("\tnum_pipelines: %d\n", cmdlist->num_pipelines);
	for (int i = 0; i < cmdlist->num_pipelines; i++) {
		Pipeline *pipeline = &cmdlist->pipelines[i];	
		printf("\tPipeline: \n");
		printf("\t\tnum_commands: %d\n", pipeline->num_commands);
		for (int j = 0; j < pipeline->num_commands; j++) {
			Command *command = &pipeline->commands[j];		
			printf("\t\tCommand: \n");
			printf("\t\t\targc: %d\n", command->argc);
			printf("\t\t\tinfile: %s\n", command->infile ? command->infile : "none");
			printf("\t\t\toutfile: %s\n", command->outfile ? command->outfile : "none");
			printf("\t\t\targs: ");
			for (int k = 0; command->args[k] != NULL; k++) {
				printf("\t[%s] ", command->args[k]);
			}
			printf("\n");
		}
	}
}


int main(void) {
	while (1) {
		int size = 500;
		char buff[size];

		printf("> ");
		fflush(stdout);

		char *v = fgets(buff, size, stdin);
		if (v == NULL) {
			printf("\n");
			return 0;
		}
		v[strcspn(v, "\n")] = '\0';
		CommandList *list = parser(buff);
		
		int rc = fork();
		
		if (rc == 0) {
			execute(list);
//			print_command_list(list);
//			Pipeline *pipelines = list->pipelines;
//			int num = list->num_pipelines;

//			for (int i = 0; i < num; i++) {
//				execute_pipe(&pipelines[i]);
//			}
		} else if (rc > 0) {
			waitpid(rc, NULL, 0);
		} else {
			fprintf(stderr, "failed");
			return 0;
		}
	}
	return 0;
}

