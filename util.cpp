// An arbitrary precision library and interactive text program
// Copyright © 2026, Dave McKellar
// Mozilla Public Licensed

#ifdef _MSC_VER
#include "stdafx.h"
#endif

#include <stdarg.h>
#include <stdio.h>
#include <cstring>
#include <cstdint>
#include <cmath>
#include <stdexcept>
#include <stddef.h>	// For NULL

#if __cplusplus >= 202002L
#include <format>  // For std::format()
#endif

#ifndef _MSC_VER
#include <sys/time.h> // For gettimeofday()
#include <unistd.h>	// For gethostname()
#endif

#include "util.h"

//------------------------------------------------------------------------------
// Logging

static ArbNum_Logging s_Logging = AN_LOG;

void ArbNum_setLogging(const ArbNum_Logging log) {
	s_Logging = log;
}

ArbNum_Logging ArbNum_getLogging() {
	return s_Logging;
}

void ArbNum_log(const char *format, ...) {
	if (s_Logging != AN_LOG) return;
	va_list		ap;

	va_start(ap, format);
	// We used to use stderr.  But then it didn't mix nicely with stdout.  So now just use stdout here.
	vfprintf(stdout, format, ap);
	va_end(ap);
}

void getHostName(char *host, const size_t size) {
	host[0] = '\0';
#ifdef _MSC_VER
	DWORD dwSize = size;
	::GetComputerName(host, &dwSize);
#elif defined(_WIN32) || defined(_WIN64)
	// x86_64-w64-mingw32-g++
	// ?
#elif defined(__APPLE__) && defined(__MACH__)
	gethostname(host, size);
#elif defined(__linux__)
	gethostname(host, size);
#elif defined(__FreeBSD__)
	gethostname(host, size);
#elif defined(__unix__)
	gethostname(host, size);
#else
#error "Unknown operating system"
#endif
}

bool isHome() {
	char host[MAX_PATH] = "";
	getHostName(host, sizeof(host));
	return portable_ceq(host, "bolt") || portable_ceq(host, "DJM");
}

//------------------------------------------------------------------------------
// Interrupts

volatile sig_atomic_t g_interrupted = 0;

void clearInterrupted() {
	g_interrupted = 0;
}

#ifdef _POSIX_VERSION
void initInterrupt(const SIG_HANDLER handler) {
	struct sigaction sa{}; // We got warnings for = {0}
	sa.sa_handler = handler;
	sigemptyset(&sa.sa_mask);

    if (sigaction(SIGINT, &sa, NULL) == -1) {
		fprintf(stderr, "Could not sigaction\n");
        return;
	}
}
#endif

//------------------------------------------------------------------------------
// Strings

char *terminatingNul(char *s) {
	if (s == nullptr) return nullptr;
	return s + strlen(s);
}

// Private, don't call directly
bool _isSpaceDetailed(const char *s) {
	// if (s == nullptr) return true; // Already checked

	for (; *s; s++) {
		if (!isspace(*s)) return false;
	}

	return true;
}

void portable_strlcpy(char *dest, const char *src, const size_t size) {
    if (dest == nullptr || size == 0) return;

    if (src == nullptr) {
        dest[0] = '\0';
        return;
    }

#ifdef _MSC_VER
	lstrcpyn(dest, src, size); // Correct
#elif defined(_WIN32) || defined(_WIN64)
	strncpy(dest, src, size); // Correct
	dest[size - 1] = '\0';
#elif defined(__APPLE__) && defined(__MACH__)
	strlcpy(dest, src, size); // Correct
#elif defined(__linux__)
	strlcpy(dest, src, size);
#elif defined(__FreeBSD__)
	strlcpy(dest, src, size);
#elif defined(__unix__)
	strlcpy(dest, src, size);
#else
#error "Unknown operating system"
#endif
}

int portable_stricmp(const char *a, const char *b) {
    if (a == nullptr && b == nullptr) return 0;
    if (a == nullptr || b == nullptr) return 1;

#ifdef _MSC_VER
	return stricmp(a, b);
#else
	return strcasecmp(a, b);
#endif
}

char *shuffle(char *dest, const char *src) {
	return (char *) memmove(dest, src, strlen(src) + sizeof(char));
}

//------------------------------------------------------------------------------
// Time

INLINE const long MICROSECONDS_PER_MILLISECOND = 1000;
INLINE const long MILLISECOND_PER_SECOND = 1000;
INLINE const long SECONDS_PER_MINUTE = 60;
INLINE const long MINUTES_PER_HOUR = 60;
INLINE const long SECONDS_PER_HOUR = SECONDS_PER_MINUTE * MINUTES_PER_HOUR;
INLINE const long MILLISECOND_PER_MINUTE = MILLISECOND_PER_SECOND * SECONDS_PER_MINUTE;
INLINE const long MILLISECOND_PER_HOUR = SECONDS_PER_HOUR * MILLISECOND_PER_SECOND;

long currentMillis() {
#ifdef _MSC_VER
	return ::GetTickCount();
#else
	struct timeval tp;

	gettimeofday(&tp, NULL);
	return tp.tv_sec * MILLISECOND_PER_SECOND + tp.tv_usec / MICROSECONDS_PER_MILLISECOND;
#endif
}

void printTestStart(const std::string &testName) {
	printf("Starting %s\n", testName.c_str());
}

long getDurationSeconds(const long startMs) {
	return (currentMillis() - startMs) / MILLISECOND_PER_SECOND;
}

static const char *plural(const long n) {
	return n > 1 ? "s" : "";
}

std::string formatDuration(const long startMs) {
	const long ms = currentMillis() - startMs;
	if (ms >= MILLISECOND_PER_HOUR) { // More than an hour
		const long totalSeconds = ms / MILLISECOND_PER_SECOND;
		const long hours = totalSeconds / SECONDS_PER_HOUR;
		long remSeconds = totalSeconds % SECONDS_PER_HOUR;
		const long minutes = remSeconds / SECONDS_PER_MINUTE;
		remSeconds -= minutes * SECONDS_PER_MINUTE;
#ifdef __cpp_lib_format
		return std::format("{:d} hour{:s}, {:d} minute{:s} and {:d} second{:s}", hours, plural(hours), minutes, plural(minutes), remSeconds, plural(remSeconds));
#else
		char buf[ARBNUM_BUF_SIZE];
		snprintf(buf, sizeof(buf), "%ld hour%s, %ld minute%s and %ld second%s", hours, plural(hours), minutes, plural(minutes), remSeconds, plural(remSeconds));
		return buf;
#endif
	}
	else if (ms >= MILLISECOND_PER_MINUTE) { // More than a minute
		const long totalSeconds = ms / MILLISECOND_PER_SECOND;
		const long minutes = totalSeconds / SECONDS_PER_MINUTE;
		const long remSeconds = totalSeconds % SECONDS_PER_MINUTE;
#ifdef __cpp_lib_format
		return std::format("{:d} minute{:s} and {:d} second{:s}", minutes, plural(minutes), remSeconds, plural(remSeconds));
#else
		char buf[ARBNUM_BUF_SIZE];
		snprintf(buf, sizeof(buf), "%ld minute%s and %ld second%s", minutes, plural(minutes), remSeconds, plural(remSeconds));
		return buf;
#endif
	}
	else if (ms >= MILLISECOND_PER_SECOND) { // More than a second
		const double seconds = MKDOUBLE(ms) / MKDOUBLE(MILLISECOND_PER_SECOND);
#ifdef __cpp_lib_format
		return std::format("{:.3f} seconds", seconds);
#else
		char buf[ARBNUM_BUF_SIZE];
		snprintf(buf, sizeof(buf), "%.3f seconds", seconds);
		return buf;
#endif
	}
	else { // Less than an second
#ifdef __cpp_lib_format
		return std::format("{:d} millisecond{:s}", ms, plural(ms));
#else
		char buf[ARBNUM_BUF_SIZE];
		snprintf(buf, sizeof(buf), "%ld millisecond%s", ms, plural(ms));
		return buf;
#endif
	}
}

void printTestResults(const std::string &testName, const int nSuccess, const int nFail, const long startMs) {
#ifdef _MSC_VER
	const char *icon = (nFail == 0) ? "+" : "X";
#else
	// icon is check mark or ballot X
	const char *icon = (nFail == 0) ? "\u2713" : "\u2717";
#endif

	const std::string dur = formatDuration(startMs);
	printf("%s  %s  Success: %d  Fail: %d  Took: %s\n", icon, testName.c_str(), nSuccess, nFail, dur.c_str());
}

//------------------------------------------------------------------------------
// Math

long powLong(const long base, const long exp) {
	if (exp == 0) return 1;

	const long x = powLong(base, exp / 2); // Recursive

	if (!(exp % 2)) { // if even
		return x * x;
	}
	else {
		return base * x * x;
	}
}

long sqrtLong(const long a) {
	return (long) std::sqrt(a);
}

//------------------------------------------------------------------------------
// Tests

bool testIsSpace(const char *in, const bool bCorrect) {
	const bool result = isSpace(in);
	if (result != bCorrect) {
		printf("testUtil: isSpace '%s' != %d fail\n", in, bCorrect);
	}
	return result == bCorrect;
}

bool testPow(const long base, const long exp) {
	const long result = powLong(base, exp);
	const long correct = (long)std::pow(base, exp);
	if (result != correct) {
		printf("testUtil: powLong %ld ^ %ld = %ld (powLong) != %ld (std:pow) fail\n", base, exp, result, correct);
	}
	return result == correct;
}

bool utilTest() {
	int nSuccess = 0;
	int nFail = 0;
	const long startMs = currentMillis();
	const std::string testName = "utilTest";
	printTestStart(testName);

	{
		const char *szTests[] = { "null", "hello", "", "\t\n", "this is a longer string", " starts with a space" };
		const bool bCorrect[] = { false, false, true, true, false, false };
		const long nTests = sizeof(szTests) / sizeof(szTests[0]);
		printf("Testing isSpace with %ld values\n", nTests);
		for (int i = 0; i < nTests; i++) {
			if (testIsSpace(szTests[i], bCorrect[i])) {
				nSuccess++;
			}
			else {
				nFail++;
			}
		}
	}

	long maxExp = 16;
	if (sizeof(long) < 8) {
		// long is only 4 bytes in MSVC
		maxExp = 9;
	}

	// Regular numbers
	const long nValues = 10 * maxExp;
	printf("Testing pow with %ld values\n", nValues);
	for (long a = 0; a < 10; a++) {
		for (long b = maxExp; b >= 0; b--) {
			if (testPow(a, b)) {
				nSuccess++;
			}
			else {
				nFail++;
			}
		}
	}

	// Powers of 10
	printf("Testing pow(10) with %ld values\n", maxExp);
	for (long exp = 0; exp < maxExp; exp++) {
		if (testPow(10, exp)) {
			nSuccess++;
		}
		else {
			nFail++;
		}
	}

	printTestResults(testName, nSuccess, nFail, startMs);
	return nFail == 0;
}
