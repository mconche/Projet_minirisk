#include <stdlib.h>
#include <stdio.h>
#include "platform.h"

#define MEMORY_BASE  0x80000000u            // adresse de début de la mémoire
#define MEMORY_SIZE  (32u * 1024u * 1024u)  // taille de la mémoire, en OCTETS (32 Mio)
#define CHAROUT_BASE 0x10000000u            // adresse de début du CharOut (3 registres de 4 octets)


platform_t* platform_new()
{
	platform_t* plt = calloc(1, sizeof(platform_t));
	plt->memory = calloc(MEMORY_SIZE / 4, sizeof(uint32_t));   // 8 Mio cases de 4 octets = 32 Mio
	return plt;
}

void platform_free(platform_t *platform)
{
	free(platform->memory);
	free(platform);
}


int platform_load_program(platform_t *plt, const char *file_name)
{
	FILE *f = fopen(file_name, "rb");
	if (f == NULL)
		return -1;

	size_t n = fread(plt->memory, 1, MEMORY_SIZE, f);   // copie les octets du fichier au début de la mémoire
	fclose(f);

	if (n == 0 || n >= MEMORY_SIZE)   // fichier vide, ou trop grand pour la mémoire
		return -1;

	printf("Loaded %zu bytes in memory.\n", n);
	return 0;
}


// Nombre d'octets d'un accès (1, 2 ou 4), ou 0 si le type est inconnu.
static uint32_t access_size(platform_access_type_t access_type)
{
	if (access_type == PLATFORM_ACCESS_BYTE)
		return 1;
	if (access_type == PLATFORM_ACCESS_HALF)
		return 2;
	if (access_type == PLATFORM_ACCESS_WORD)
		return 4;
	return 0;
}


int platform_read(platform_t *plt, platform_access_type_t access_type, uint32_t addr, uint32_t *data)
{
	uint32_t size = access_size(access_type);
	if (size == 0)
		return -1;

	// alignement : un demi-mot à une adresse paire, un mot à une adresse multiple de 4
	if ((addr & (size - 1)) != 0)
		return -1;

	// CharOut : la lecture renvoie toujours 0
	if (addr >= CHAROUT_BASE && addr < CHAROUT_BASE + 12)
	{
		*data = 0;
		return 0;
	}

	// mémoire : d = numéro de l'octet (une adresse sous MEMORY_BASE donne un très grand d, donc rejetée)
	uint32_t d = addr - MEMORY_BASE;
	if (d > MEMORY_SIZE - size)
		return -1;

	uint32_t i = d / 4;   // la case de 4 octets
	uint32_t r = d % 4;   // la position de l'octet dans la case

	if (access_type == PLATFORM_ACCESS_BYTE)
		*data = (plt->memory[i] >> (8 * r)) & 0xFF;
	else if (access_type == PLATFORM_ACCESS_HALF)
		*data = (plt->memory[i] >> (8 * r)) & 0xFFFF;
	else
		*data = plt->memory[i];

	return 0;
}


int platform_write(platform_t *plt, platform_access_type_t access_type, uint32_t addr, uint32_t data)
{
	uint32_t size = access_size(access_type);
	if (size == 0)
		return -1;

	// alignement
	if ((addr & (size - 1)) != 0)
		return -1;

	// CharOut : on affiche selon le registre visé
	if (addr >= CHAROUT_BASE && addr < CHAROUT_BASE + 12)
	{
		if (addr == CHAROUT_BASE)
			putchar(data & 0xFF);              // un caractère
		else if (addr == CHAROUT_BASE + 4)
			printf("%d", (int32_t)data);       // un nombre en décimal signé
		else if (addr == CHAROUT_BASE + 8)
			printf("%x", data);                // un nombre en hexadécimal
		fflush(stdout);
		return 0;
	}

	// mémoire
	uint32_t d = addr - MEMORY_BASE;
	if (d > MEMORY_SIZE - size)
		return -1;

	uint32_t i = d / 4;   // la case de 4 octets
	uint32_t r = d % 4;   // la position de l'octet dans la case

	if (access_type == PLATFORM_ACCESS_BYTE)
	{
		uint32_t mask = 0xFFu << (8 * r);                                    // les 8 bits visés
		plt->memory[i] = (plt->memory[i] & ~mask) | ((data & 0xFF) << (8 * r));
	}
	else if (access_type == PLATFORM_ACCESS_HALF)
	{
		uint32_t mask = 0xFFFFu << (8 * r);                                  // les 16 bits visés
		plt->memory[i] = (plt->memory[i] & ~mask) | ((data & 0xFFFF) << (8 * r));
	}
	else
		plt->memory[i] = data;

	return 0;
}