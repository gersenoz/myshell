#include <stdlib.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "shell.h"

void execute_pipe(Pipeline *pipeline) {
	Command *cmds = pipeline->commands;
	int num_commands = pipeline->num_commands;
	int p[num_commands - 1][2];

	for (int i = 0; i < num_commands; i++) {
		if (i < num_commands) {
			pipe(p[i]);
		}

		int pid = fork();

		if (pid == 0) {
			if (i > 0) {
				dup2(p[i-1][0], STDIN_FILENO);
			}
			if (i < num_commands) {
				dup2(p[i][0], STDOUT_FILENO);
			}

			for (int j = 0; j < n - 1; j++) {
				close(p[j][0]);
				close(p[j][1]);
			}
			execvp(cmd1->args[0], cmd1->args);
			fprintf(stderr, "myshell: %s: %d %s\n", command, errno, strerror(errno));
			exit(1);
		}
	}
}
