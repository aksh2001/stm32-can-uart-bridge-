/*
 * wec_std_library.h
 *
 *  Created on: May 24, 2022
 *      Author: Admin
 */

#ifndef INC_APPLICATION_HEADERS_WEC_STD_LIBRARY_H_
#define INC_APPLICATION_HEADERS_WEC_STD_LIBRARY_H_

#include <stdint.h>

void* WEC_STD_Library_memset(void *buffer, int32_t constant, int32_t size);
void *WEC_STD_Library_memcpy(void *restrict dest, const void *restrict src, int32_t length);
uint32_t WEC_STD_Library_strlen(const char *sBuffer);
char *WEC_STD_Library_strcpy(char *restrict dest, const char *src);
int WEC_STD_Library_sprintf(char * printBuffer, const char * readBuffer, ...);


#endif /* INC_APPLICATION_HEADERS_WEC_STD_LIBRARY_H_ */
