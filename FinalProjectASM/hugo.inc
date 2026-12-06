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

HvWriteStr PROC
    push esi                       ; HvStrLength changes ESI, so save it
    call HvStrLength               ; EAX = how many characters
    pop  esi                       ; get the address back
    mov  ecx, eax                  ; ECX = characters to print
    invoke WriteConsoleA, hv_hStdOut, esi, ecx, OFFSET hv_bytesWritten, 0
    ret
HvWriteStr ENDP


HvNewLine PROC
    mov esi, OFFSET hv_crlf
    call HvWriteStr
    ret
HvNewLine ENDP

HvReadStr PROC
    mov hv_charsRead, 0
    dec ecx                        
    invoke ReadConsoleA, hv_hStdIn, edi, ecx, OFFSET hv_charsRead, 0
    mov ecx, hv_charsRead          ; how many characters came in
    mov eax, 0                     ; position in the buffer
FindEnd:
    cmp eax, ecx                   
    jae PutZero
    mov bl, [edi+eax]              ; one character
    cmp bl, 13                     
    je  PutZero
    cmp bl, 10                     
    je  PutZero
    inc eax
    jmp FindEnd
PutZero:
    mov BYTE PTR [edi+eax], 0      
    ret
HvReadStr ENDP

; HvParseKey
; Turns a string of digits into a number and checks that it can be used as a key.

HvParseKey PROC
    mov eax, 0                     ; the number being built
    mov ebx, 0                     
    mov ecx, 0                     ; how many digits were found
DigitNext:
    mov bl, [esi]                  ; one character
    cmp bl, 0                      
    je  CheckCount
    cmp bl, '0'                    ; below '0' is not a digit
    jb  KeyBad
    cmp bl, '9'                    ; above '9' is not a digit
    ja  KeyBad
    mov edx, 10
    mul edx                        ; EAX = EAX * 10, shifts digits left
    sub bl, '0'                    ; the character '7' becomes the number 7
    add eax, ebx                   ; add the new digit on the end
    cmp eax, 255                   ; a one-byte key cannot go higher
    ja  KeyBad
    inc ecx                        ; count the digit
    inc esi                        ; next character
    jmp DigitNext
CheckCount:
    cmp ecx, 0                     ; verifies what the user input 
    je  KeyBad
    cmp eax, 1                     ; 0 is not usable 
    jb  KeyBad
    ret
KeyBad:
    mov eax, 0                     ; 0 tells the user it was invalid
    ret
HvParseKey ENDP

; HvXorBuffer  --  the cipher
;ORs every byte with the key. XOR undoes itself, so this
; one procedure both encrypts and decrypts.

HvXorBuffer PROC
    cmp ecx, 0                     
    je  XorDone
XorNext:
    xor [esi], al                  ; flip the bits of one byte
    inc esi                        ; move to the next byte
    loop XorNext                   ; repeat ECX times
XorDone:
    ret
HvXorBuffer ENDP


; HvLoadFile
; Opens the file named in hv_fileNameBuf with CreateFileA, reads it
; into hv_msgBuf with ReadFile, then closes it with CloseHandle.

HvLoadFile PROC
    invoke CreateFileA, OFFSET hv_fileNameBuf,
                        hv_GENERIC_READ,
                        hv_FILE_SHARE_READ,
                        0,
                        hv_OPEN_EXISTING,
                        hv_FILE_ATTRIBUTE_NORMAL,
                        0
    cmp eax, hv_INVALID_HANDLE_VALUE   ; CreateFileA returns -1 on failure
    je  OpenBad
    mov hv_hFile, eax                  ; save the handle Windows gave us

    mov hv_bytesRead, 0
    invoke ReadFile, hv_hFile, OFFSET hv_msgBuf, hv_BUFMAX,
                     OFFSET hv_bytesRead, 0
    cmp eax, 0                         ; ReadFile returns 0 on failure
    je  ReadBad

    invoke CloseHandle, hv_hFile
    mov eax, hv_bytesRead              ; report how many bytes came in
    ret

ReadBad:
    invoke CloseHandle, hv_hFile       ; close it even though it failed
OpenBad:
    mov eax, -1
    ret
HvLoadFile ENDP

; HvShowMenu
; Prints the main menu and the input prompt.

HvShowMenu PROC
    mov esi, OFFSET hv_menuText
    call HvWriteStr
    ret
HvShowMenu ENDP


; HvMainMenu
; Prints the menu, reads what the user typed, and calls the procedure
; that goes with it. Keeps looping until the user chooses 0.
; Options 1 and 3 are William's procedures in william.inc.

HvMainMenu PROC
MenuTop:
    call HvShowMenu
    mov edi, OFFSET hv_inputBuf
    mov ecx, hv_INPUTMAX
    call HvReadStr
    cmp eax, 0                     ; user only pressed Enter
    je  MenuTop

    mov al, hv_inputBuf            ; the first character typed
    cmp al, '1'
    je  PickOne
    cmp al, '2'
    je  PickTwo
    cmp al, '3'
    je  PickThree
    cmp al, '0'
    je  PickQuit

    mov esi, OFFSET hv_badChoice   ; anything else is not a choice
    call HvWriteStr
    call HvNewLine
    jmp MenuTop

PickOne:
    call NewEncryption             ; billys procedure
    jmp MenuTop

PickTwo:
    call HvDecryptMessage          ; my procedure
    jmp MenuTop

PickThree:
    call BruteForceDecrypt         ; billys procedure
    jmp MenuTop

PickQuit:
    mov esi, OFFSET hv_goodbye
    call HvWriteStr
    call HvNewLine
    ret
HvMainMenu ENDP



; HvDecryptMessage  --  main menu option 2
; Asks for the file and the key, reads the encrypted bytes off the
; disk, decrypts them with HvXorBuffer, and shows the message on the
; screen and in a Windows pop-up.

HvDecryptMessage PROC
    mov esi, OFFSET hv_decryptHdr
    call HvWriteStr
    call HvNewLine

    ;ask for the filename 
    mov esi, OFFSET hv_filePrompt
    call HvWriteStr
    mov edi, OFFSET hv_fileNameBuf
    mov ecx, hv_NAMEMAX
    call HvReadStr
    cmp eax, 0                     ; nothing typed
    je  NoName

    ; ask for the key, keep asking until it is valid
AskKey:
    mov esi, OFFSET hv_keyPrompt
    call HvWriteStr
    mov edi, OFFSET hv_inputBuf
    mov ecx, hv_INPUTMAX
    call HvReadStr
    mov esi, OFFSET hv_inputBuf
    call HvParseKey
    cmp eax, 0                     ; 0 means the entry was not valid
    jne KeyGood
    mov esi, OFFSET hv_badKeyMsg
    call HvWriteStr
    call HvNewLine
    jmp AskKey
KeyGood:
    mov hv_key, eax                ; save the good key

    ; read the encrypted bytes off the disk
    call HvLoadFile
    cmp eax, -1                    ; could not open or read the file
    je  FileBad
    mov hv_msgLen, eax             ; save how many bytes came in
    cmp eax, 0                     ; file was empty
    je  FileEmpty

    mov esi, OFFSET hv_loadedMsg
    call HvWriteStr
    call HvNewLine

    ;decrypt 
    mov esi, OFFSET hv_msgBuf      ; where the bytes are
    mov ecx, hv_msgLen             ; how many of them there are
    mov eax, hv_key                ; AL = the key
    call HvXorBuffer

    mov eax, hv_msgLen             ; put a 0 after the last byte so the
    mov BYTE PTR hv_msgBuf[eax], 0 ; message can be printed as a string

    ; show the result
    mov esi, OFFSET hv_decryptedLbl
    call HvWriteStr
    mov esi, OFFSET hv_msgBuf
    call HvWriteStr
    call HvNewLine

    ; bonus:
    invoke MessageBoxA, 0, OFFSET hv_msgBuf, OFFSET hv_popTitleOk,
                        hv_MB_OK OR hv_MB_ICONINFORMATION
    ret

FileEmpty:
    mov esi, OFFSET hv_emptyFileMsg
    call HvWriteStr
    call HvNewLine
    ret

FileBad:
    mov esi, OFFSET hv_fileErrMsg
    call HvWriteStr
    call HvNewLine
    invoke MessageBoxA, 0, OFFSET hv_fileErrMsg, OFFSET hv_popTitleErr,
                        hv_MB_OK OR hv_MB_ICONERROR
    ret

NoName:
    mov esi, OFFSET hv_noNameMsg
    call HvWriteStr
    call HvNewLine
    ret
HvDecryptMessage ENDP