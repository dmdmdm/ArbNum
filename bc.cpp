// An arbitrary precision library and interactive text program
// Copyright © 2020, Dave McKellar
// Mozilla Public Licensed

#ifdef _MSC_VER
#include "stdafx.h"
#endif

#include <stdio.h>
#ifdef __linux__
#include <readline/readline.h>
#include <readline/history.h>
#endif
#include "util.h"
#include "scaled.h"
#include "bc_calc.h"
#include <format> // TEMP

static void usage() {
	fprintf(stderr, "Usage: bc\n"
		"\n"
		"bc - An arbitrary precision calculator language\n"
		"\n"
		"Enter 'help' at the program's command line for help\n"
		"\n"
		"Copyright (c) 2020,2026 Dave McKellar\n");
	exit(1);
}

#if __linux__
static void readlineIntHandler(int status) {
    printf("\n"); // Move to a new line
    rl_on_new_line(); // Regenerate the prompt on a newline
    rl_replace_line("", 0); // Clear the previous text
    rl_redisplay();
}

static void runningIntHandler(int status) {
	g_interrupted = 1;
}
#endif

int main(const int argc, char *argv[]) {
	if (argc > 1) {
		if (eq(argv[1], "-?")) usage();

		if (eq(argv[1], "-t")) {
			const bool result = Scaled::testAll();
			exit(!result);
		}
		else if (eq(argv[1], "-T")) {
			int nSuccess = 0;
			int nFail = 0;
			const long startMs = currentMillis();
			printf("Running 4 test suites\n");
			if (utilTest()) nSuccess++; else nFail++;
			if (Unsigned::testAll()) nSuccess++; else nFail++;
			if (Integer::testAll()) nSuccess++; else nFail++;
			if (Scaled::testAll()) nSuccess++; else nFail++;
			printTestResults("multiTest", nSuccess, nFail, startMs);
			const bool result = nFail == 0;
			exit(!result);
		}

		usage();
	}

#ifdef __linux__
	char	*line;
#else
	char	line[ARBNUM_LINE_SIZE];
	char	*p;
#endif

	Calc calc;
	for (;;) {
		clearInterrupted();
#ifdef __linux__
		initInterrupt(readlineIntHandler);
		if ((line = readline("bc> ")) == NULL) break;
		if (*line == '\0') continue;
		add_history(line);
#else
		printf("bc> ");
		if (fgets(line, sizeof(line), stdin) == NULL) break;
		if ((p = strchr(line, '\r')) != NULL) *p = '\0';
		if ((p = strchr(line, '\n')) != NULL) *p = '\0';
#endif

#ifdef __linux__
		initInterrupt(runningIntHandler);
#endif

		const long startMs = currentMillis();

		calc.run(line);

		const long durationSeconds = getDurationSeconds(startMs);
		if (durationSeconds > 1 && ne(line,"tests")) {
			// Don't print the duration for tests since it already does it
			printf("Took %s\n", formatDuration(startMs).c_str());
		}

#ifdef __linux__
		free(line);
#endif
	}
#ifdef __linux__
	putchar('\n');
#endif
}
