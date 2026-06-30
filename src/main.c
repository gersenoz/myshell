#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <stddef.h>
#include <sys/wait.h>
#include <stdio.h>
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
			printf("\t\t\targs: ");
			for (int k = 0; command->args[k] != NULL; k++) {
				printf("\t[%s] ", command->args[k]);
			}
			printf("\n");
			for (int k = 0; k < command->num_redir; k++) {
				printf("\t\t\t\t------------------------------\n");
				Redirect redir = command->redirects[k];
				printf("\t\t\t\tSource: %d\n", redir.source);
				printf("\t\t\t\tAppend: %d\n", redir.append);
				printf("\t\t\t\tDestType: %d\n", redir.dest_type);
				printf("\t\t\t\tRedirectionType: %d\n", redir.redir_type);
				switch(redir.dest_type) {
					case DEST_FILE: printf("\t\t\t\tDestination: %s\n", redir.dest.filename); break;
					case DEST_FD: printf("\t\t\t\tDestination: %d\n", redir.dest.fd); break;
				}
			}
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
		//	print_command_list(list);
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

