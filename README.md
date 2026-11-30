# windows-crash-timeout

Does a native program that fast-fails in Microsoft's C runtime hang a GitHub Actions step on Windows, and do `timeout-minutes` and cancellation still stop it?

`crash.c` calls `setvbuf(stdout, NULL, _IOLBF, 0)`, which Microsoft's C runtime treats as an invalid parameter. Its release build then ends the process with a fast fail. The workflow builds it with clang for the static C runtime and runs it from Git Bash on `windows-latest` and `windows-11-arm`, with Windows Error Reporting as the image ships it and turned off. Each run step has a 2-minute limit, and the job has a 1-minute cancel timeout.
