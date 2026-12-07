; Project Name: Final Project
; Author: Hugo Vides   - main menu, decryption cipher (hugo.inc)
;               William      - encryption, brute force (william.inc)

.386
.model flat,stdcall
.stack 4096
ExitProcess proto,dwExitCode:dword

INCLUDE Irvine32.inc    ; needed by william.inc (Str_length, crlf,
                        ; ReadInt, WriteDec, STD_OUTPUT_HANDLE)
INCLUDE william.inc     ; William's procedures
INCLUDE hugo.inc        ; hugo's procedures

.code
main proc
	call HvInitConsole          ; get the console handles from Windows
    call HvMainMenu             ; runs until the user chooses 0
    invoke ExitProcess, 0


 	invoke ExitProcess,0
main endp
end main
