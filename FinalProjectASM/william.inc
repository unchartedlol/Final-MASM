;william.inc

bufmax equ 128
max_preview equ 15
attempts_page equ 18


;windows api constants
W_GENERIC_READ equ 80000000h
W_GENERIC_WRITE equ 40000000h
W_FILE_SHARE_READ equ 00000001h
W_CREATE_ALWAYS equ 2
W_OPEN_EXISTING equ 3
W_FILE_ATTRIBUTE_NORMAL equ 00000080h
W_INVALID_HANDLE_VALUE equ -1



.data


;messages
wr_msgPrompt byte "Enter a Message (Max 128 Characters): ",0
wr_keyPrompt byte "Enter a Key Value for Encryption (1-255): ",0 
wr_filePrompt byte "Enter Filename: ",0
wr_savedMsg byte "Encrypted message saved.",0
wr_loadedMsg byte "Encrypted message loaded.",0
wr_decryptedMsg byte "Decrypted message: ",0
wr_bruteTitle byte "Brute Force Decryption: ",0
wr_keyLabel byte "Key ",0
wr_colon byte ": ",0
wr_continueMsg byte "Press ENTER for next page, or Q to quit: ",0
wr_doneMsg byte "All keys have been tried.",0
wr_badKeyMsg byte "Invalid Key. Enter 1 - 255.",0
wr_fileError byte "File Operation failed.",0
wr_writeError byte "Could not save file.",0

;buffers
wr_inBuffer byte bufmax+1 dup(0) ;what the user types
wr_encBuffer byte bufmax+1 dup(0) ;encrypted copy
wr_decBuffer byte bufmax+1 dup(0) ;decrypted copy
wr_fileName byte 260 DUP(0) ;max file path windows allows

;variables
wr_byteCount dword 0 
wr_keyValue dword 0
wr_fileHandle dword 0
wr_bytesIO dword 0 
wr_charsOut dword 0
wr_bruteKey dword 0
wr_pageCount dword 0
wr_previewCount dword 0

.code
;------------------------------------------------
PrintStr proc uses eax ebx ecx edx
;print a null terminated string to the console
;takes in: address of string in edx
;------------------------------------------------
    mov ebx, edx
    INVOKE  Str_length, ebx    ;eax = length
    mov ecx, eax
    INVOKE GetStdHandle, STD_OUTPUT_HANDLE
    INVOKE WriteConsoleA, eax, ebx, ecx, ADDR wr_charsOut, 0
    ret
PrintStr endp
;------------------------------------------------


;------------------------------------------------
XorString proc uses esi edi ecx ebx
;xor a string with a key value(Encrypts and Decrypts)
;takes in: esi = source, edi = destination, ecx = length, eax = key 
;------------------------------------------------
mov bl, al ;keep key safe
jecxz Finish ; empty string, skip loop

L1:
    mov al, [esi] ;get char from source
    xor al, bl ;xor with key
    mov [edi], al ;store in destination
    inc esi 
    inc edi 
    loop L1
Finish:
    mov byte PTR [edi], 0 ;null terminator
    ret
XorString endp
;------------------------------------------------


;------------------------------------------------
GetFilename proc
;get a filename from the user
;------------------------------------------------
    mov edx, offset wr_filePrompt
    call PrintStr
    mov edx, offset wr_fileName
    mov ecx, 259
    call ReadString
    ret 
GetFilename endp
;------------------------------------------------


;------------------------------------------------
GetKey proc
;Asks for a key 1-255
;result: eax = key
;------------------------------------------------
AskKey:
    mov edx, offset wr_keyPrompt
    call PrintStr
    call ReadInt
    cmp eax, 1
    jl BadKey
    cmp eax, 255
    jg BadKey
    ret
BadKey:
    mov edx, offset wr_badKeyMsg
    call PrintStr
    call crlf
    jmp AskKey
GetKey endp
;------------------------------------------------


;------------------------------------------------
SaveEncryptedFile proc
;save the encrypted message to a file
;------------------------------------------------
    INVOKE CreateFileA, ADDR wr_fileName, W_GENERIC_WRITE, W_FILE_SHARE_READ, 0, W_CREATE_ALWAYS, W_FILE_ATTRIBUTE_NORMAL, 0
    cmp eax, W_INVALID_HANDLE_VALUE
    je SaveFailed
mov wr_fileHandle, eax

INVOKE WriteFile, wr_fileHandle, ADDR wr_encBuffer, wr_byteCount, ADDR wr_bytesIO, 0
    push eax
    INVOKE CloseHandle, wr_fileHandle
pop eax

cmp eax, 0
je SaveFailed
mov eax, 1
ret
SaveFailed:
xor eax,eax
ret
SaveEncryptedFile endp
;------------------------------------------------


;------------------------------------------------
LoadEncryptedFile proc
;load an encrypted message from a file
;------------------------------------------------
mov wr_byteCount, 0
INVOKE CreateFile, ADDR wr_fileName, W_GENERIC_READ, W_FILE_SHARE_READ, 0, W_OPEN_EXISTING, W_FILE_ATTRIBUTE_NORMAL, 0
    cmp eax, W_INVALID_HANDLE_VALUE
    je LoadFailed
mov wr_fileHandle, eax

INVOKE ReadFile, wr_fileHandle, ADDR wr_encBuffer, bufmax, ADDR wr_bytesIO, 0
    push eax
    INVOKE CloseHandle, wr_fileHandle
pop eax

cmp eax, 0
je LoadFailed

mov eax, wr_bytesIO
mov wr_byteCount, eax
mov byte ptr wr_encBuffer[eax], 0 ;null terminate
mov eax, 1
ret
LoadFailed:
xor eax, eax
ret
LoadEncryptedFile endp
;------------------------------------------------


;------------------------------------------------
NewEncryption proc uses esi edi ecx
; Gets text, key, file name, encrypts and saves.
;------------------------------------------------
    mov edx, offset wr_msgPrompt
    call PrintStr
    mov edx, offset wr_inBuffer
    mov ecx, bufmax
    call ReadString
    mov wr_byteCount, eax

call GetKey
mov wr_keyValue, eax

call GetFilename

mov esi, offset wr_inBuffer
mov edi, offset wr_encBuffer
mov ecx, wr_byteCount
mov eax, wr_keyValue
call XorString

call SaveEncryptedFile
cmp eax, 0
je SaveError

mov edx, offset wr_savedMsg
call PrintStr
call crlf
ret

SaveError:
mov edx, offset wr_writeError
call PrintStr
call crlf
ret
NewEncryption endp
;------------------------------------------------




;------------------------------------------------
DecryptMessage proc uses esi edi ecx
;loads file and decrypts it wirh supplied key
;------------------------------------------------
    call GetFilename
    call LoadEncryptedFile
    cmp eax, 0
    je FileError

call GetKey
mov wr_keyValue, eax

mov esi, offset wr_encBuffer
mov edi, offset wr_decBuffer
mov ecx, wr_byteCount
mov eax, wr_keyValue
call XorString

mov edx, offset wr_decryptedMsg
call PrintStr
mov edx, offset wr_decBuffer
call PrintStr
call crlf
ret
FileError:
mov edx, offset wr_fileError
call PrintStr
call crlf
ret
DecryptMessage endp
;------------------------------------------------


;------------------------------------------------
DisplayPreview proc uses esi ecx eax
; prints up to the first 15 char
;------------------------------------------------
    cmp ecx, max_preview
jbe CountReady
mov ecx, max_preview
CountReady:
mov wr_previewCount, ecx
PreviewLoop:
cmp wr_previewCount, 0
je PreviewDone
mov al, [esi]
call WriteChar 
inc esi
dec wr_previewCount
jmp PreviewLoop
PreviewDone:
    ret
DisplayPreview endp
;------------------------------------------------


;------------------------------------------------
BruteForceDecrypt proc uses esi edi ecx eax ebx
;tries keys 1-255, 18 attemps per page. 
;------------------------------------------------
    call GetFilename
    call LoadEncryptedFile
cmp eax, 0
je BruteFileError

mov edx, offset wr_bruteTitle
call PrintStr
call crlf

mov wr_bruteKey, 1
mov wr_pageCount, 0

NextAttempt:
cmp wr_bruteKey, 255
ja AllDone

;decrypt w current key
mov esi, offset wr_encBuffer
mov edi, offset wr_decBuffer
mov ecx, wr_byteCount
mov eax, wr_bruteKey
call XorString

;show the key
mov edx, offset wr_keyLabel
call PrintStr
mov eax, wr_bruteKey
call WriteDec
mov edx, offset wr_colon
call PrintStr

;show the first 15 chars
mov esi, offset wr_decBuffer
mov ecx, wr_byteCount
call DisplayPreview
call crlf


inc wr_bruteKey
inc wr_pageCount

cmp wr_pageCount, attempts_page
jb NextAttempt

cmp wr_bruteKey, 255
ja AllDone

PauseScreen:
mov edx, offset wr_continueMsg
call PrintStr
call ReadChar
call WriteChar
call crlf
cmp al, 13
je NextPage
and al, 11011111b   ;uppercase
cmp al, 'Q'
je BruteDone
jmp PauseScreen
NextPage:
mov wr_pageCount, 0
jmp NextAttempt

AllDone:
call crlf
mov edx, offset wr_doneMsg
call PrintStr
call crlf
jmp BruteDone

BruteFileError:
mov edx, offset wr_fileError
call PrintStr
call crlf

BruteDone:
ret
BruteForceDecrypt endp
;------------------------------------------------
