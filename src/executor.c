#include <stdlib.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stddef.h>
#include "shell.h"
#include <sys/wait.h>


void execute_pipe(Pipeline *pipeline) {
	Command *cmds = pipeline->commands;
	int num_commands = pipeline->num_commands;
	int p[num_commands - 1][2];

	for (int i = 0; i < num_commands - 1; i++) {
		pipe(p[i]);
	}

	for (int i = 0; i < num_commands; i++) {
		int pid = fork();

		Command cmd1 = cmds[i];

		if (pid == 0) {
			if (i > 0) {
				dup2(p[i-1][0], STDIN_FILENO);
			}
			if (i < num_commands - 1) {
				dup2(p[i][1], STDOUT_FILENO);
			}

			for (int j = 0; j < num_commands - 1; j++) {
				close(p[j][0]);
				close(p[j][1]);
			}
			execvp(cmd1.args[0], cmd1.args);
			fprintf(stderr, "myshell: %s: %d %s\n", cmd1.args[0], errno, strerror(errno));
			exit(1);
		}
	}

	for (int i = 0; i < num_commands - 1; i++) {
		close(p[i][0]);
		close(p[i][1]);
	}
	
	for (int i = 0; i < num_commands; i++) {
		wait(NULL);
	}
}

void execute(CommandList *list) {
	int i = 0;
	Pipeline *pipelines = list->pipelines;
	int num_pipes = list->num_pipelines;

	for (int i = 0; i < num_pipes; i++) {
		execute_pipe(&pipelines[0]);
	}
}
