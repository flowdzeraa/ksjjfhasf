.code 

DirectDeviceControl PROC

	mov r10, rcx
	mov eax, 7
	syscall
	ret

DirectDeviceControl ENDP

END