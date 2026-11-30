/* Microsoft's C runtime rejects line buffering with size 0 as an invalid
 * parameter, and its release build ends the process at once (fast fail). */
#include <stdio.h>

int main(void) {
	puts("before setvbuf");
	fflush(stdout);
	setvbuf(stdout, NULL, _IOLBF, 0);
	puts("after setvbuf: not reached with Microsoft's C runtime");
	return 0;
}
