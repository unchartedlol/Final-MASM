;william.inc

BUFMAX equ 128
MAX_PREVIEW equ 15
ATTEMPTS_PAGE equ 18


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