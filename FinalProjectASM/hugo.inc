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
