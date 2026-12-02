;william.inc

bufmax equ 128
max_preview equ 15
attempts_page equ 18


;windows api constants
W_GENERIC_READ equ 0x80000000
W_GENERIC_WRITE equ 0x40000000
W_FILE_SHARE_READ equ 0x00000001
W_CREATE_ALWAYS equ 2
W_OPEN_EXISTING equ 3
W_FILE_ATTRIBUTE_NORMAL equ 0x00000080
W_INVALID_HANDLE_VALUE equ -1



.data


;messages
wr_msgPrompt byte "Enter a Message (Max X Characters): ",0
wr_keyPrompt byte "Enter a Key Value for Encryption (1-255): ",0 
wr_filePrompt byte "Enter Filename: ",0
wr_savedMsg byte "Encrypted message saved.",0
wr_loadedMsg byte "Encrypted message loaded.",0
wr_decryptedMsg byte "Decrypted message: ",0
wr_bruteTitle byte "Brute Force Decryption: ",0"
wr_keyLabel byte "Key: ",0
wr_colon byte ": ",0
wr_continueMsg byte "Press ENTER for next page, or Q to quit:",0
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
;takes in: address of string in eax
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







   