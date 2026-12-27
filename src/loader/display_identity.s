	.text
	.set noreorder

	# Load the identity matrix into vf28-vf31, one row per register, and mark
	# the display context at the start of its scratchpad block as holding it.
	.globl loadDisplayIdentity
	.ent loadDisplayIdentity
loadDisplayIdentity:
	lui $v0, 0x7000
	ori $v0, $v0, 0x3000
	vsub.xyzw $vf29, $vf0, $vf0
	vsub.xyzw $vf28, $vf0, $vf0
	vmove.xyzw $vf31, $vf0
	vmr32.xyzw $vf30, $vf0
	vaddw.y $vf29, $vf0, $vf0w
	vaddw.x $vf28, $vf0, $vf0w
	addiu $v1, $zero, 1
	jr $ra
	sb $v1, 0($v0)
	.end loadDisplayIdentity
