	.text
	.set noreorder

	# SetupThread installs this non-returning exit stub as the thread return PC.
	.globl loaderThreadExit
	.ent loaderThreadExit
loaderThreadExit:
	addiu $3, $0, 35
	syscall
	.end loaderThreadExit
