	.text
	.set noreorder
	.equ EXIT_THREAD, 35

	/* SetupThread installs this as the main thread's return address. */
	.globl exitMainThread
	.ent exitMainThread
exitMainThread:
	li	$3, EXIT_THREAD
	syscall
	.end exitMainThread
