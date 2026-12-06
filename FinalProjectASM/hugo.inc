hv_BUFMAX               equ 128         ; max bytes in a message
hv_NAMEMAX              equ 64          ; max characters in a filename
hv_INPUTMAX             equ 32          ; max characters of menu / key input

; GetStdHandle
HV_STD_INPUT_HANDLE     equ -10
HV_STD_OUTPUT_HANDLE    equ -11

; CreateFileA
hv_GENERIC_READ         equ 80000000h
hv_FILE_SHARE_READ      equ 00000001h
hv_OPEN_EXISTING        equ 3
hv_FILE_ATTRIBUTE_NORMAL equ 00000080h
hv_INVALID_HANDLE_VALUE equ -1

; MessageBoxA (bonus: Windows pop-up messages)
hv_MB_OK                equ 0
hv_MB_ICONINFORMATION   equ 40h
hv_MB_ICONERROR         equ 10h

GetStdHandle PROTO, nStdHandle :DWORD

WriteConsoleA PROTO, hConsoleOutput: DWORD, lpBuffer: PTR BYTE, 
									nNumberOfCharsToWrite:DWORD, 
									lpNumberOfCharsWritten:PTR DWORD,
									lpReserved:DWORD

ReadConsoleA PROTO, hConsoleInput:DWORD, lpBuffer:PTR BYTE,
					nNumberOfCharsToRead:DWORD,
					lpNumberOfCharsRead:PTR Dword,
					lpInputControl:Dword
					lpInputControl:DWORD
CreateFileA PROTO, lpFileName: PTR BYTE,
dwDesiredAccess:DWORD,
					dwShareMode:DWORD
lpSecurityAttributes:DWORD,
					 dwCreation:DWORD,
					 dwFlags:DWORD,
hTemplateFile:Dword

ReadFile			PROTO,hfile:DWOR, lpBuffer:PTR BYTE,
						  nNumberOfBytesToRead:DWORD,
						  lpNumberOfBytesRead: PTR DWORD,
lpOverlapped:DWORD

CloseHandle PROTO, hObject:DWORD

MessageBoxA  PROTO, hWnd:DWORD, lpText: PTR BYTE
					lpCaption: PTR BYTE, uType:Dword



.data
hv_hStdIn       DWORD 0           ; keyboard handle
hv_hStdOut      DWORD 0           ; screen handle
hv_hFile        DWORD 0           ; handle of the open file
hv_bytesWritten DWORD 0
hv_charsRead    DWORD 0
hv_bytesRead    DWORD 0

hv_key          DWORD 0           ; the key the user typed (1-255)
hv_msgLen       DWORD 0       

hv_msgBuf       BYTE (hv_BUFMAX+1)   DUP(0)   ; the message
hv_fileNameBuf  BYTE (hv_NAMEMAX+1)  DUP(0)   ; the filename
hv_inputBuf     BYTE (hv_INPUTMAX+1) DUP(0)   ; menu choice     

hv_crlf         BYTE 13,10,0       ; carriage return + line feed

hv_menuText     BYTE 13,10
                BYTE "----------------------------------------",13,10
                BYTE "        CipherText Program              ",13,10
                BYTE "----------------------------------------",13,10
                BYTE "  1. Create new encrypted message",13,10
                BYTE "  2. Decrypt a message",13,10
                BYTE "  3. Brute Force Decrypt",13,10
                BYTE "  0. Quit",13,10
                BYTE "----------------------------------------",13,10
                BYTE "  Choice: ",0
hv_badChoice    BYTE "Invalid selection. Enter 1, 2, 3, or 0.",0
hv_goodbye      BYTE "Goodbye.",0

hv_decryptHdr   BYTE 13,10,"--- Decrypt a Message ---",0
hv_filePrompt   BYTE "Enter the file with the encrypted message: ",0
hv_keyPrompt    BYTE "Enter the key used to encrypt it (1-255): ",0
hv_badKeyMsg    BYTE "Invalid key. Enter a number from 1 to 255.",0
hv_noNameMsg    BYTE "No filename entered. Returning to menu.",0
hv_fileErrMsg   BYTE "File operation failed. Check the filename and try again.",0
hv_emptyFileMsg BYTE "That file is empty - nothing to decrypt.",0
hv_loadedMsg    BYTE "Encrypted message loaded.",0
hv_decryptedLbl BYTE "Decrypted message: ",0
hv_pausePrompt  BYTE 13,10,"Press ENTER to return to the main menu...",0

 ; Bonus: Windows pop-up message boxes
hv_popTitleOk   BYTE "Decrypted Message",0
hv_popTitleErr  BYTE "File Error",0

.code
; Asks Windows for the keyboard handle and the screen handle and saves
; them. Has to be called once before anything is printed or read.


HvInitConsole PROC
    invoke GetStdHandle, HV_STD_OUTPUT_HANDLE
    mov hv_hStdOut, eax
    invoke GetStdHandle, HV_STD_INPUT_HANDLE
    mov hv_hStdIn, eax
    ret
HvInitConsole ENDP

; HvStrLength
; Counts the characters in a string that ends with a 0 byte.
; Receives: ESI = address of the string
; Returns:  EAX = number of characters
; Uses:     EAX, ESI

HvStrLength PROC
    mov eax, 0                     ; start the count at zero
CountNext:
    cmp BYTE PTR [esi], 0       
    je  CountDone
    inc eax                        ; count this character
    inc esi                        ; look at the next one
    jmp CountNext
CountDone:
    ret
HvStrLength ENDP


; HvWriteStr
; Prints a string on the screen using the WriteConsoleA API.
; WriteConsoleA needs a character count, so HvStrLength runs first.
; Receives: ESI = address of the string
; Returns:  nothing
; Uses:     EAX, ECX
HvWriteStr PROC
    push esi                       ; HvStrLength changes ESI, so save it
    call HvStrLength               ; EAX = how many characters
    pop  esi                       ; get the address back
    mov  ecx, eax                  ; ECX = characters to print
    invoke WriteConsoleA, hv_hStdOut, esi, ecx, OFFSET hv_bytesWritten, 0
    ret
HvWriteStr ENDP


; HvNewLine
; Moves the cursor down to the start of the next line.


HvNewLine PROC
    mov esi, OFFSET hv_crlf
    call HvWriteStr
    ret
HvNewLine ENDP

