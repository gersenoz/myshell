#ifndef SHELL_H
#define SHELL_H

#include <stdbool.h>

typedef enum {
	DEST_FILE,
	DEST_FD
} DestType;

typedef enum {
	READ,
	WRITE
} RedirectionType;

typedef struct {
	int source;
	bool append;
	DestType dest_type;
	RedirectionType redir_type;
	union {
		char *filename;
		int fd;
	} dest;
} Redirect;

typedef struct {
	int argc;
	char **args;
	Redirect *redirects;
	int num_redir;
} Command;

typedef struct {
	Command *commands;
	int num_commands;
} Pipeline;

typedef struct {
	Pipeline *pipelines;
	int num_pipelines;
} CommandList;

CommandList *parser(char *input);
void execute(CommandList *list);

#endif
