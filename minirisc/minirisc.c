#include <stdlib.h>
#include <stdio.h>
#include "minirisc.h"
#include "platform.h"


minirisc_t* minirisc_new(uint32_t initial_PC, platform_t *platform)
{
	this -> PC = initial_PC;  
	this -> regs = malloc(32*size_of(uint32_t))     // Program counter register
	this-> *platform= platform; // The platform this core is connected to
}


void minirisc_free(minirisc_t *mr)
{
	free(mr->regs); 
	mr->regs=NULL; 
}


void minirisc_fetch(minirisc_t *mr)
{
	uint32_t a = mr -> platform -> (mr -> PC ); // on lit à l'adresse PC une instruction
	mr -> IR = a; //on met cette instruction dans IR 
}


void minirisc_decode_and_execute(minirisc_t *mr)
{
	uint32_t str= mr -> IR; 
	int opcode = str & 0X7F ;  // on prend les 7 premier bites 

	if (opcode == 0X1) // si c'est égale à 000001
	{
		uint32_t rd= str & 0XF80; // je prend rd avec un masque
		rd >> 7; 
		uint32_t imm =str & 0XFFFFF000 ; 
		imm >>12 ; 
		mr ->regs[rd]= imm; 
	}
	
	if opcode = 0X02; 
	{
		uint32_t rd= str & 0XF80; 
		rd >> 7; 
		uint32_t offset = str & 0XFFFFF000 ;
		offset >> 12; 
		mr ->regs[rd]= mr -> PC + offset;
	}

	if (opcode == 0X03) 
	{
		uint32_t rd= str & 0XF80;  
		uint32_t imm= str & 0XFFFFF000 ; // 
		uint32_t offset = imm & 0X0001FFFF ; //pour i de 0 à 20 je met imm i
		if ((offset & 0X1)==1)
			offset = offset -1; 
		uint32_t im20 = imm & 0X100000 ; // je prend im20
		if (im20!=0)
			offset = offset | 0XFFFE0000 ;
		uint32_t target = mr ->PC +offset ; 
		mr ->regs[rd]= mr -> PC + 4;
		mr -> PC =target; 
	}
	if (opcode == 0X04) 
	{
		uint32_t rd= str & 0XF80;  
		uint32_t imm= str & 0XFFF00000 ; // 
		uint32_t offset = imm & 0XFFF ; //pour i de 0 à 11 je met imm i
		if ((offset & 0X800)==1)
			offset = offset | 0XFFFFF000; 
		uint32_t rs = str & 0XF000; 
		uint32_t target = rs +offset; 
		if ((target &0X1)==1)
			target = target -1 ; 
		mr ->regs[rd]= mr -> PC + 4;
		mr -> PC =target; 
	}
	if (opcode == 0X05) 
	{
		int32_t rs2= str & 0XF80;  
		uint32_t imm= str & 0XFFF00000 ; // 
		int32_t rs1 = str & 0XF000;
		uint32_t offset = imm & 0X1FFF ; //pour i de 0 à 11 je met imm i
		if ((offset & 0X1000)==1) // je met offset_12 
			offset = offset | 0XFFFFE000; 
		if ((offset &0X1)==1)
			offset = offset -1 ; // je met à 0 le premier terme 
		uint32_t target = mr -> PC +offset; 
		if (rs1==rs2)
			mr -> PC =target;
		else : 
			mr -> PC = mr -> PC +4 ; 		 
	}
	if (opcode == 0X06) 
	{
		int32_t rs2= str & 0XF80;  
		uint32_t imm= str & 0XFFF00000 ; // 
		int32_t rs1 = str & 0XF000;
		uint32_t offset = imm & 0X1FFF ; //pour i de 0 à 11 je met imm i
		if ((offset & 0X1000)==1) // je mets offset_12 
			offset = offset | 0XFFFFE000; 
		if ((offset &0X1)==1)
			offset = offset -1 ; // je mets à 0 le premier terme 
		uint32_t target = mr -> PC +offset; 
		if (rs1!=rs2)
			mr -> PC =target;
		else : 
			mr -> PC = (mr -> PC) +4 ; 		 
	}
	if (opcode == 0X07) 
	{
		int32_t rs2= str & 0XF80;  
		uint32_t imm= str & 0XFFF00000 ; // 
		int32_t rs1 = str & 0XF000;
		uint32_t offset = imm & 0X1FFF ; //pour i de 0 à 11 je met imm i
		if ((offset & 0X1000)==1) // je met offset_12 
			offset = offset | 0XFFFFE000; 
		if ((offset &0X1)==1)
			offset = offset -1 ; // je met à 0 le premier terme 
		uint32_t target = mr -> PC +offset; 
		if (rs1<rs2)
			mr -> PC =target;
		else : 
			mr -> PC = mr -> PC +4 ; 		 
	}
		if (opcode == 0X08) 
	{
		int32_t rs2= str & 0XF80;  
		uint32_t imm= str & 0XFFF00000 ; // 
		int32_t rs1 = str & 0XF000;
		uint32_t offset = imm & 0X1FFF ; //pour i de 0 à 11 je met imm i
		if ((offset & 0X1000)==1) // je met offset_12 
			offset = offset | 0XFFFFE000; 
		if ((offset &0X1)==1)
			offset = offset -1 ; // je met à 0 le premier terme 
		uint32_t target = mr -> PC +offset; 
		if (rs1>=rs2)
			mr -> PC =target;
		else : 
			mr -> PC = mr -> PC +4 ; 		 
	}
	if (opcode == 0XB) //BLTU
	{
		uint32_t rs2= str & 0XF80;  
		uint32_t imm= str & 0XFFF00000 ; // 
		int32_t rs1 = str & 0XF000;
		uint32_t offset = imm & 0X1FFF ; //pour i de 0 à 11 je met imm i
		if ((offset & 0X1000)==1) // je met offset_12 
			offset = offset | 0XFFFFE000; 
		if ((offset &0X1)==1)
			offset = offset -1 ; // je met à 0 le premier terme 
		uint32_t target = mr -> PC +offset; 
		if (rs1>=rs2)
			mr -> PC =target;
		else : 
			mr -> PC = mr -> PC +4 ; 		 
	}
	if (opcode == 0XC) //LB
	{
		uint32_t imm= str & 0XFFF00000 ; 
		platform_t *p = mr ->platform;
		 // 
		uint32_t offset = imm & 0XFFF ; //pour i de 0 à 11 je met imm i
		if ((offset & 0X800)==1)
			offset = offset | 0XFFFFF000; 
		uint32_t rs = str & 0XF000; 
		uint32_t target = rs +offset; 
		uint32_t data; 
		uint32_t rd ; 
		if (platform_read(p, PLATFORM_ACCESS_BYTE , rd, *data))
		{
			if ((rd & 0X8)==1)
				rd= rd | 0XFFFFFF00;  
		}

	}
	if (opcode == 0XC) //LH
	{
		uint32_t imm= str & 0XFFF00000 ;
		uint32_t rs = str & 0XF000;

		uint32_t offset = imm & 0XFFF ; //pour i de 0 à 11 je met imm i
		if ((offset & 0X800)==1) // je mets tous les autres au bit imm_11
			offset = offset | 0XFFFFF000; 
		uint32_t target = rs +offset; 
		rd  = &target; 
		rd = rd & 0XFF; 
		(rd>>8) = &
	}





	mr->next_PC = mr ->PC +1;  //on incrémente le PC 
	
}


int minirisc_run(minirisc_t *mr)
{

}


