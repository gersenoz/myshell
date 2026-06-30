#include <stdlib.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <stddef.h>
#include <sys/types.h>
#include "shell.h"
#include <sys/wait.h>

void execute_command(Command *cmd);


void execute_pipe(Pipeline *pipeline) {
	Command *cmds = pipeline->commands;
	int num_commands = pipeline->num_commands;
	int p[num_commands - 1][2];


	for (int i = 0; i < num_commands - 1; i++) {
		pipe(p[i]);
	}

	int num_children = 0;

	for (int i = 0; i < num_commands; i++) {
		pid_t pid = fork();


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
			execute_command(&cmds[i]);
		} else if (pid < 0) {
			perror("Failed");
			break;
		}
		num_children++;
	}

	for (int i = 0; i < num_commands - 1; i++) {
		close(p[i][0]);
		close(p[i][1]);
	}
	
	for (int i = 0; i < num_children; i++) {
		wait(NULL);
	}
}

int open_file(Redirect *redir) {
		int flags;

		if (redir->redir_type == READ) {
			flags = O_RDONLY;
		} else {
			flags = O_WRONLY | O_CREAT;
			flags |= redir->append ? O_APPEND : O_TRUNC;
		}

		int fd = open(redir->dest.filename, flags, 0644);
		if (fd < 0) {
			perror("open");
		}
		return fd;

}

void execute_command(Command *cmd) {
	for (int i = 0; i < cmd->num_redir; i++) {
		Redirect *redir = &cmd->redirects[i];
		
		int source = redir->source;
		int dest;
		
		if (redir->dest_type == DEST_FILE) {
			dest = open_file(redir);
			if (dest < 0) {
				exit(1);
			}
		} else {
			dest = redir->dest.fd;
		}

		dup2(dest, source);

		close(dest);
	}
	execvp(cmd->args[0], cmd->args);
	fprintf(stderr, "myshell: %s: %d %s\n", cmd->args[0], errno, strerror(errno));
	exit(1);
}

void execute(CommandList *list) {
	Pipeline *pipelines = list->pipelines;
	int num_pipes = list->num_pipelines;

	for (int i = 0; i < num_pipes; i++) {
		execute_pipe(&pipelines[i]);
	}
}
