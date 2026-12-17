#include <stdlib.h>
#include <stdio.h>
#include "platform.h"

#define MEMORY_SIZE (32 * 1024 * 1024)

platform_t* platform_new()
{
	platform_t* plt =calloc(1, sizeof(platform_t)) ; 
	plt->memory = calloc(MEMORY_SIZE,1);
	return plt; 
}

void platform_free(platform_t *platform)
{
	free(platform->memory); 
	free(platform); 
}


int platform_load_program(platform_t *plt, const char *file_name)
{
	FILE *f =fopen(file_name,"rb"); 
	if (f == NULL) 
		return -1 ; 
	else
	{
		size_t n = fread(plt-> memory, 1 , MEMORY_SIZE, f);
		fclose(f); 
		if (n <MEMORY_SIZE)
			return 0;
		else
			return -1 ; 
	}
	
}


int platform_read(platform_t *plt, platform_access_type_t access_type, uint32_t addr, uint32_t *data)
{
	if (access_type==0)
	{
		uint32_t i= addr - 0x80000000; 
		*data = (uint32_t)(plt -> memory[i]); 
		return 0; 
	}
	
	else if (access_type==1)
	{
		uint32_t i= addr - 0x80000000;  
		*data = (uint32_t)(plt -> memory[i]) + (uint32_t)(plt -> memory[i+1]<<8) ; 
		return 0; 
	}
	else if (access_type==2)
	{
		uint32_t i= addr - 0x80000000;  
		*data = (uint32_t)(plt -> memory[i]) + (uint32_t)(plt -> memory[i+1]<<8) + (uint32_t)(plt -> memory[i+2]<<16) +  (uint32_t)(plt -> memory[i+3]<<24)  ; 
		return 0; 
	}
	else
		return -1; 
}


int platform_write(platform_t *plt, platform_access_type_t access_type, uint32_t addr, uint32_t data)
{
	if (access_type==0)
	{
		uint32_t i= addr - 0x80000000; 
		plt -> memory[i] = data & 0XFF; 
		return 0; 
	}
	
	else if (access_type==1)
	{
		uint32_t i= addr - 0x80000000;  
		plt -> memory[i] = data & 0XFF; 
		plt -> memory[i+1] = data>>8 & 0XFF; 
		return 0; 
	}
	else if (access_type==2)
	{
		uint32_t i= addr - 0x80000000;  
		plt -> memory[i] = data & 0XFF; 
		plt -> memory[i+1] = data>>8 & 0XFF; 
		plt -> memory[i+2] = data>>16 & 0XFF; 
		plt -> memory[i+3] = data>>24 & 0XFF; 
		return 0; 
	}
	else
		return -1; 
}


