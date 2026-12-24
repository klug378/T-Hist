/*
 * Copyright (c) 1996-2026 Mikhail Markovskiy (klug) 2:5020/378
 * SPDX-License-Identifier: MIT
 */

#include "chars.h"

int SkipSpaces(char* str, char** pstr)
{
	while(*str == ' ' || *str == '\t') str++;
        *pstr = str;
        return isNotTerminateChar(*str);
}

#if defined(_T_HIST) || defined(_LNKSTAT) || defined(_DMPHIST)

char* utf8_strncpy(char* dest, const char* src, size_t n)
{
	char* saved_dest = dest;
	size_t chars_copied = 0;

	while(*src)
	{
        	// Check if we are encountering a brand-new character
	        if((*src & 0xC0) != 0x80)
		{
			// If we already copied 'n' full characters, stop BEFORE consuming 
			// the leading byte of the (n+1)-th character.
	            	if(chars_copied == n) break;
	            	chars_copied++;
	        }
	        // This safely copies the leading byte AND all its continuation bytes
		*dest++ = *src++;
	}

	// Standard strncpy null-padding behavior up to the requested 'n' elements
	while (chars_copied < n)
	{
        	*dest++ = 0;
        	chars_copied++;
    	}
    
	// Always guarantee complete string termination
	*dest=0; 

	return saved_dest;
}

#ifdef _T_HIST

size_t utf8_strlen(const char *s)
{
    size_t count = 0;
    while (*s) {
        // 0xC0 is binary 11000000. 0x80 is binary 10000000.
        // This checks if the top two bits are NOT '10' (continuation byte).
        if ((*s & 0xC0) != 0x80) {
            count++;
        }
        s++;
    }
    return count;
}
#endif
#endif
