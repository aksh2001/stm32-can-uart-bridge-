
#include "wec_std_library.h"
#include <stdarg.h>
#include <string.h>
#include <stdlib.h>

void* WEC_STD_Library_memset(void *buffer, int32_t constant, int32_t size)
{
	int32_t counter = 0;

    if(buffer != NULL)
    {
    	for(counter = 0; counter < size; counter ++)
    	{
    		*((uint8_t *)buffer + counter) = constant;
    	}
    }

    return buffer;
}

void *WEC_STD_Library_memcpy(void *restrict dest, const void *restrict src, int32_t length)
{
    int32_t counter = 0;

    if((dest != NULL) && (src != NULL))
    {
    	for(counter = 0; counter < length; counter ++)
    	{
    		*((uint8_t *)dest + counter) = *((uint8_t *)src + counter);
    	}
    }

    return dest;
}

uint32_t WEC_STD_Library_strlen(const char *sBuffer)
{
    uint32_t lengthCounter = 0;
	uint32_t bufferPosition = 0;

	if(sBuffer != NULL)
	{
    	for(bufferPosition = 0; sBuffer[bufferPosition] != '\0'; bufferPosition++)
    	{
    		lengthCounter++;
    	}
	}

	return lengthCounter;
}

char *WEC_STD_Library_strcpy(char *restrict dest, const char *src)
{
	uint32_t bufferPosition = 0;

	if((dest != NULL) && (src != NULL))
	{
    	for(bufferPosition = 0; src[bufferPosition] != '\0'; bufferPosition++)
    	{
    		dest[bufferPosition] = src[bufferPosition];
    	}

    	dest[bufferPosition] = src[bufferPosition];
	}

	return dest;
}


int WEC_STD_Library_sprintf(char * printBuffer, const char * readBuffer, ...)
{
    char * errorCheck;
    
    uint16_t readBufferIndex, printBufferIndex;
    
    uint8_t formatSpecifierFlag = 0;
    
    va_list listPointer;
    
    va_start(listPointer, readBuffer);
    
    for(readBufferIndex = 0, printBufferIndex = 0; readBuffer[readBufferIndex] != '\0'; readBufferIndex ++)
    {
       if(readBuffer[readBufferIndex] == '%')
       {
           formatSpecifierFlag = 1;
       }
       /*If input string contain %% then print only one % */
       else if( (formatSpecifierFlag == 1) && (readBuffer[readBufferIndex] == '%'))
       {
            printBuffer[printBufferIndex] = '%'; 
            printBufferIndex++;
            formatSpecifierFlag = 0;
       }
       else if( (formatSpecifierFlag == 1) && (readBuffer[readBufferIndex] != '%'))
       {
            if((readBuffer[readBufferIndex] == 'd') || (readBuffer[readBufferIndex] == 'i') || (readBuffer[readBufferIndex] == 'l'))
            {
               errorCheck  = itoa(va_arg(listPointer, int), &printBuffer[printBufferIndex], 10);
               if(errorCheck == NULL)
               {
                   return -1;
               }
               /*update the index number of @printBuffer*/
                printBufferIndex = strlen(printBuffer);
                formatSpecifierFlag = 0;
            }
            else if(readBuffer[readBufferIndex] == 'u')
            {
               errorCheck  = itoa(va_arg(listPointer, unsigned int), &printBuffer[printBufferIndex], 10);
               if(errorCheck == NULL)
               {
                   return -1;
               }
               
                printBufferIndex = strlen(printBuffer);
                formatSpecifierFlag = 0;
            }
            else if(readBuffer[readBufferIndex] == 'x')
            {
               errorCheck  = itoa(va_arg(listPointer, int), &printBuffer[printBufferIndex], 16);
               if(errorCheck == NULL)
               {
                   return -1;
               }
               
               printBufferIndex = strlen(printBuffer);
               formatSpecifierFlag = 0;
            }
            else if(readBuffer[readBufferIndex] == 'o')
            {
               errorCheck  = itoa(va_arg(listPointer, int), &printBuffer[printBufferIndex], 8);
               if(errorCheck == NULL)
               {
                   return -1;
               }
               
               printBufferIndex = strlen(printBuffer);
               formatSpecifierFlag = 0;
            }
            else if(readBuffer[readBufferIndex] == 'b')
            {
               errorCheck  = itoa(va_arg(listPointer, int), &printBuffer[printBufferIndex], 2);
               if(errorCheck == NULL)
               {
                   return -1;
               }
               
               printBufferIndex = strlen(printBuffer);
               formatSpecifierFlag = 0;
            }
       }
       else if(formatSpecifierFlag == 0)
       {
           printBuffer[printBufferIndex] = readBuffer[readBufferIndex];
           
           printBufferIndex++;
       }  
    }
    
    printBuffer[printBufferIndex] = '\0'; 
    va_end(listPointer);
   
    return 0;
}

