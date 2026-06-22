#ifndef SHELL_H
#define SHELL_H

typedef struct {
	int argc;
	char **args;
	char *infile;
	char *outfile;
} Command;

typedef struct {
	Command *commands;
	int num_commands;
} Pipeline;

typedef struct {
	Pipeline *pipelines;
	int num_pipelines;
} CommandList;

CommandList * parser(char *input);
void execute(char *command, char**args);

#endif
