#include <stdlib.h>
#include <stdio.h>
#include "minirisc.h"
#include "platform.h"


minirisc_t* minirisc_new(uint32_t initial_PC, platform_t *platform)
{
	minirisc_t *mini = calloc(1, sizeof(minirisc_t)); // calloc : tous les champs démarrent à 0
	mini -> PC = initial_PC;
	mini -> next_PC = initial_PC;
	mini ->platform = platform; // The platform this core is connected to
	return mini;
}


void minirisc_free(minirisc_t *mr)
{
	free(mr) ;
}


void minirisc_fetch(minirisc_t *mr)
{
	uint32_t a;
		platform_read(mr ->platform, PLATFORM_ACCESS_WORD,mr ->PC, &a ); // on lit à l'adresse PC une instruction
	mr -> IR = a; //on met cette instruction dans IR
}


void minirisc_decode_and_execute(minirisc_t *mr)
{
	uint32_t str= mr -> IR;
	uint32_t opcode = str & 0X7F ;  // on prend les 7 premiers bits

	mr->next_PC = mr->PC + 4;  // par défaut : instruction suivante

	switch (opcode)
	{
		case 0X01: // LUI
		{
			uint32_t rd= str & 0XF80; // je prend rd avec un masque
			rd = rd >> 7;
			uint32_t imm =str & 0XFFFFF000 ;
			if (rd != 0)
				mr ->regs[rd]= imm;
			break;
		}

		case 0X02: // AUIPC
		{
			uint32_t rd= str & 0XF80;
			rd = rd >> 7;
			uint32_t offset = str & 0XFFFFF000 ;
			if (rd != 0)
				mr ->regs[rd]= mr -> PC + offset;
			break;
		}

		case 0X03: // JALe
		{
			uint32_t rd= (str >> 7) & 0X1F;             
			uint32_t offset = (str >> 11) & 0X1FFFFE;      
			if ((offset & 0X100000)!=0)                  
				offset = offset | 0XFFE00000;              
			uint32_t target = mr ->PC +offset ;
			if (rd != 0)                                   
				mr ->regs[rd]= mr -> PC + 4;
			mr -> next_PC =target;
			break;
		}

		case 0X04: // JALR
		{
			uint32_t rd= (str >> 7) & 0X1F;       
			uint32_t imm= str & 0XFFF00000 ;
			uint32_t offset = imm >>20 ;
			if ((offset & 0X800)!=0)                  
				offset = offset | 0XFFFFF000;
			uint32_t rs = (str >> 12) & 0X1F;
			uint32_t target = mr -> regs[rs] +offset;
			if ((target &0X1)!=0)
				target = target -1 ;
			if (rd != 0)                              
				mr ->regs[rd]= mr -> PC + 4;
			mr -> next_PC =target;
			break;
		}

		case 0X05: // BEQ
		{
			uint32_t rs1 = (str >> 12) & 0X1F;
			uint32_t rs2 = (str >> 7) & 0X1F;
			uint32_t offset = (str >> 19) & 0X1FFE;
			if ((offset & 0X1000)!=0)
				offset = offset | 0XFFFFE000;
			uint32_t target = mr -> PC +offset;
			if (mr->regs[rs1] == mr->regs[rs2])
				mr -> next_PC = target;
			break;
		}

		case 0X06: // BNE
		{
			uint32_t rs1 = (str >> 12) & 0X1F;
			uint32_t rs2 = (str >> 7) & 0X1F;
			uint32_t offset = (str >> 19) & 0X1FFE;
			if ((offset & 0X1000)!=0)
				offset = offset | 0XFFFFE000;
			uint32_t target = mr -> PC +offset;
			if (mr->regs[rs1] != mr->regs[rs2])
				mr -> next_PC = target;
			break;
		}

		case 0X07: // BLT
		{
			uint32_t rs1 = (str >> 12) & 0X1F;
			uint32_t rs2 = (str >> 7) & 0X1F;
			uint32_t offset = (str >> 19) & 0X1FFE;
			if ((offset & 0X1000)!=0)
				offset = offset | 0XFFFFE000;
			uint32_t target = mr -> PC +offset;
			if ((int32_t)mr->regs[rs1] < (int32_t)mr->regs[rs2])   // signé
				mr -> next_PC = target;
			break;
		}

		case 0X08: // BGE
		{
			uint32_t rs1 = (str >> 12) & 0X1F;
			uint32_t rs2 = (str >> 7) & 0X1F;
			uint32_t offset = (str >> 19) & 0X1FFE;
			if ((offset & 0X1000)!=0)
				offset = offset | 0XFFFFE000;
			uint32_t target = mr -> PC +offset;
			if ((int32_t)mr->regs[rs1] >= (int32_t)mr->regs[rs2])  // signé
				mr -> next_PC = target;
			break;
		}

		case 0X09: // BLTU
		{
			uint32_t rs1 = (str >> 12) & 0X1F;
			uint32_t rs2 = (str >> 7) & 0X1F;
			uint32_t offset = (str >> 19) & 0X1FFE;
			if ((offset & 0X1000)!=0)
				offset = offset | 0XFFFFE000;
			uint32_t target = mr -> PC +offset;
			if (mr->regs[rs1] < mr->regs[rs2]) 
				mr -> next_PC = target;
			break;
		}

		case 0X0A: // BGEU
		{
			uint32_t rs1 = (str >> 12) & 0X1F;
			uint32_t rs2 = (str >> 7) & 0X1F;
			uint32_t offset = (str >> 19) & 0X1FFE;
			if ((offset & 0X1000)!=0)
				offset = offset | 0XFFFFE000;
			uint32_t target = mr -> PC +offset;
			if (mr->regs[rs1] >= mr->regs[rs2])
				mr -> next_PC = target;
			break;
		}

		case 0X0B: // LB
		{
			uint32_t imm= str & 0XFFF00000 ;
			uint32_t rs = (str >> 12) & 0X1F;
			uint32_t offset = (imm>>20) & 0XFFF ; //pour i de 0 à 11 je met imm i
			if ((offset & 0X800)!=0) // je mets tous les autres au bit imm_11
				offset = offset | 0XFFFFF000;
			uint32_t target = mr->regs[rs] +offset;
			uint32_t data;
			uint32_t rd= (str >> 7) & 0X1F;
			if (platform_read(mr -> platform, PLATFORM_ACCESS_BYTE , target, &data)==0)
			{
				if((data & 0X80)!=0)          // bit de signe d'un octet = bit 7
					data= data | 0XFFFFFF00;
				if (rd != 0)
					mr -> regs[rd]= data;
			}
			break;
		}

		case 0X0C: // LH
		{
			uint32_t imm= str & 0XFFF00000 ;
			uint32_t rs = (str >> 12) & 0X1F;
			uint32_t offset = (imm>>20) & 0XFFF ; //pour i de 0 à 11 je met imm i
			if ((offset & 0X800)!=0) // je mets tous les autres au bit imm_11
				offset = offset | 0XFFFFF000;
			uint32_t target = mr->regs[rs] +offset;
			uint32_t data;
			uint32_t rd= (str >> 7) & 0X1F;
			if (platform_read(mr -> platform, PLATFORM_ACCESS_HALF , target, &data)==0)
			{
				if((data & 0X8000)!=0)
					data= data | 0XFFFF0000;
				if (rd != 0)
					mr -> regs[rd]= data;
			}
			break;
		}

		case 0X0D: // LW
		{
			uint32_t imm= str & 0XFFF00000 ;
			uint32_t rs = (str >> 12) & 0X1F;
			uint32_t offset = (imm>>20) & 0XFFF ; //pour i de 0 à 11 je met imm i
			if ((offset & 0X800)!=0) // je mets tous les autres au bit imm_11
				offset = offset | 0XFFFFF000;
			uint32_t target = mr->regs[rs] +offset;
			uint32_t data;
			uint32_t rd= (str >> 7) & 0X1F;
			if (platform_read(mr -> platform, PLATFORM_ACCESS_WORD , target, &data)==0)
			{
				// pas d'extension de signe : un mot fait déjà 32 bits
				if (rd != 0)
					mr -> regs[rd]= data;
			}
			break;
		}

		case 0X0E: // LBU
		{
			uint32_t imm= str & 0XFFF00000 ;
			uint32_t rs = (str >> 12) & 0X1F;
			uint32_t offset = (imm>>20) & 0XFFF ; //pour i de 0 à 11 je met imm i
			if ((offset & 0X800)!=0) // je mets tous les autres au bit imm_11
				offset = offset | 0XFFFFF000;
			uint32_t target = mr->regs[rs] +offset;
			uint32_t data;
			uint32_t rd= (str >> 7) & 0X1F;
			if (platform_read(mr -> platform, PLATFORM_ACCESS_BYTE , target, &data)==0)
			{
				data= data & 0X000000FF;  // non signé : des 0 au-dessus de l'octet
				if (rd != 0)
					mr -> regs[rd]= data;
			}
			break;
		}

		case 0X0F: // LHU
		{
			uint32_t imm= str & 0XFFF00000 ;
			uint32_t rs = (str >> 12) & 0X1F;
			uint32_t offset = (imm>>20) & 0XFFF ; //pour i de 0 à 11 je met imm i
			if ((offset & 0X800)!=0) // je mets tous les autres au bit imm_11
				offset = offset | 0XFFFFF000;
			uint32_t target = mr->regs[rs] +offset;
			uint32_t data;
			uint32_t rd= (str >> 7) & 0X1F;
			if (platform_read(mr -> platform, PLATFORM_ACCESS_HALF , target, &data)==0)
			{
				data= data & 0X0000FFFF;  // non signé : des 0 au-dessus du demi-mot
				if (rd != 0)
					mr -> regs[rd]= data;
			}
			break;
		}

		case 0X10: // SB
		{
			uint32_t imm= str & 0XFFF00000 ;
			uint32_t rs1 = (str >> 12) & 0X1F;
			uint32_t offset = (imm>>20) & 0XFFF ; //pour i de 0 à 11 je met imm i
			if ((offset & 0X800)!=0) // je mets tous les autres au bit imm_11
				offset = offset | 0XFFFFF000;
			uint32_t target = mr->regs[rs1] +offset;
			uint32_t rs2= (str >> 7) & 0X1F;
			uint32_t data = mr ->regs[rs2];
			platform_write(mr -> platform, PLATFORM_ACCESS_BYTE , target, data);
			break;
		}

		case 0X11: // SH
		{
			uint32_t imm= str & 0XFFF00000 ;
			uint32_t rs1 = (str >> 12) & 0X1F;
			uint32_t offset = (imm>>20) & 0XFFF ; //pour i de 0 à 11 je met imm i
			if ((offset & 0X800)!=0) // je mets tous les autres au bit imm_11
				offset = offset | 0XFFFFF000;
			uint32_t target = mr->regs[rs1] +offset;
			uint32_t rs2= (str >> 7) & 0X1F;
			uint32_t data = mr ->regs[rs2];
			platform_write(mr -> platform, PLATFORM_ACCESS_HALF , target, data);
			break;
		}

		case 0X12: // SW
		{
			uint32_t imm= str & 0XFFF00000 ;
			uint32_t rs1 = (str >> 12) & 0X1F;
			uint32_t offset = (imm>>20) & 0XFFF ; //pour i de 0 à 11 je met imm i
			if ((offset & 0X800)!=0) // je mets tous les autres au bit imm_11
				offset = offset | 0XFFFFF000;
			uint32_t target = mr->regs[rs1] +offset;
			uint32_t rs2= (str >> 7) & 0X1F;
			uint32_t data = mr ->regs[rs2];
			platform_write(mr -> platform, PLATFORM_ACCESS_WORD , target, data);
			break;
		}

		case 0X13: // ADDI
		{
			uint32_t imm= str & 0XFFF00000 ;
			uint32_t rs = (str >> 12) & 0X1F;
			uint32_t imm32 = (imm >> 20) ;
			if ((imm32 & 0X800) != 0)
				imm32 = imm32 | 0XFFFFF000 ;
			uint32_t rd= (str >> 7) & 0X1F;
			if (rd != 0)
				mr ->regs[rd]= mr->regs[rs]+imm32 ;
			break;
		}

		case 0X14 : //SLTI
		{
			uint32_t imm= str & 0XFFF00000 ;
			uint32_t rs = (str >> 12) & 0X1F;
			uint32_t rd= (str >> 7) & 0X1F;
			uint32_t imm32 = (imm >> 20) ;
			if ((imm32 & 0X800) != 0)
				imm32 = imm32 | 0XFFFFF000 ;
			if (rd != 0)
			{
				if ((int32_t)mr->regs[rs] < (int32_t)imm32)   // comparaison signée
					mr ->regs[rd]=1;
				else
					mr ->regs[rd]=0;
			}
			break;
		}

		case 0X15 :  //SLTIU
		{
			uint32_t imm= str & 0XFFF00000 ;
			uint32_t rs = (str >> 12) & 0X1F;
			uint32_t rd= (str >> 7) & 0X1F;
			uint32_t imm32 = (imm >> 20) ;
			if ((imm32 & 0X800) != 0)
				imm32 = imm32 | 0XFFFFF000 ;
			if (rd != 0)
			{
				if (mr->regs[rs] < imm32)   // comparaison non signée
					mr ->regs[rd]=1;
				else
					mr ->regs[rd]=0;
			}
			break;
		}

		case 0X16 : //XORI
		{
			uint32_t imm= str & 0XFFF00000 ;
			uint32_t rs = (str >> 12) & 0X1F;
			uint32_t rd= (str >> 7) & 0X1F;
			uint32_t imm32 = (imm >> 20) ;
			if ((imm32 & 0X800) != 0)
				imm32 = imm32 | 0XFFFFF000 ;
			if (rd != 0)
				mr -> regs[rd] = mr ->regs[rs]^imm32;
			break;
		}

		case 0X17 : //ORI
		{
			uint32_t imm= str & 0XFFF00000 ;
			uint32_t rs = (str >> 12) & 0X1F;
			uint32_t rd= (str >> 7) & 0X1F;
			uint32_t imm32 = (imm >> 20) ;
			if ((imm32 & 0X800) != 0)
				imm32 = imm32 | 0XFFFFF000 ;
			if (rd != 0)
				mr -> regs[rd] = mr ->regs[rs] | imm32;
			break;
		}

		case 0X18 : // ANDI
		{
			uint32_t imm= str & 0XFFF00000 ;
			uint32_t rs = (str >> 12) & 0X1F;
			uint32_t rd= (str >> 7) & 0X1F;
			uint32_t imm32 = (imm >> 20) ;
			if ((imm32 & 0X800) != 0)
				imm32 = imm32 | 0XFFFFF000 ;
			if (rd != 0)
				mr -> regs[rd] = mr ->regs[rs] & imm32;
			break;
		}

		case 0X19 :  // SLLI
		{
			uint32_t rs = (str >> 12) & 0X1F;
			uint32_t n = (str >> 20) & 0x1F;
			uint32_t rd= (str >> 7) & 0X1F;
			if (rd != 0)
				mr->regs[rd] = mr->regs[rs] << n ;
			break;
		}

		case 0X1A : //SRLI
		{
			uint32_t rs = (str >> 12) & 0X1F;
			uint32_t n = (str >> 20) & 0x1F;
			uint32_t rd= (str >> 7) & 0X1F;
			if (rd != 0)
				mr->regs[rd] = mr->regs[rs] >> n ;
			break;
		}

		case 0X1B : //SRAI
		{
			uint32_t rs = (str >> 12) & 0X1F;
			uint32_t n = (str >> 20) & 0x1F;
			uint32_t rd= (str >> 7) & 0X1F;
			if (rd != 0)
				mr->regs[rd] = (int32_t)mr->regs[rs] >> n ;
			break;
		}

		case 0X1C : //ADD
		{
			uint32_t rs1 = (str >> 12) & 0X1F;
			uint32_t rs2 = (str >> 17) & 0X1F;
			uint32_t rd= (str >> 7) & 0X1F;
			if (rd != 0)
				mr ->regs[rd]= mr -> regs [rs1] + mr -> regs [rs2];
			break;
		}

		case 0X1D: //SUB
		{
			uint32_t rs1 = (str >> 12) & 0X1F;
			uint32_t rs2 = (str >> 17) & 0X1F;
			uint32_t rd= (str >> 7) & 0X1F;
			if (rd != 0)
				mr ->regs[rd]= mr -> regs [rs1] - mr -> regs [rs2];
			break;
		}

		case 0X1E: //SLL
		{
			uint32_t rs1 = (str >> 12) & 0X1F;
			uint32_t rs2 = (str >> 17) & 0X1F;
			uint32_t rd= (str >> 7) & 0X1F;
			uint32_t n = mr->regs[rs2] & 0x1F;
			if (rd != 0)
				mr->regs[rd] = mr->regs[rs1] << n;
			break;
		}

		case 0X1F: //SRL
		{
			uint32_t rs1 = (str >> 12) & 0X1F;
			uint32_t rs2 = (str >> 17) & 0X1F;
			uint32_t rd= (str >> 7) & 0X1F;
			uint32_t n = mr->regs[rs2] & 0x1F;
			if (rd != 0)
				mr->regs[rd] = mr->regs[rs1] >> n;
			break;
		}

		case 0X20: //SRA
		{
			uint32_t rs1 = (str >> 12) & 0X1F;
			uint32_t rs2 = (str >> 17) & 0X1F;
			uint32_t rd= (str >> 7) & 0X1F;
			uint32_t n = mr->regs[rs2] & 0x1F;
			if (rd != 0)
				mr->regs[rd] = (int32_t)mr->regs[rs1] >> n;   // arithmétique : recopie le bit de signe
			break;
		}

		case 0X21: //SLT
		{
			uint32_t rs1 = (str >> 12) & 0X1F;
			uint32_t rs2 = (str >> 17) & 0X1F;
			uint32_t rd= (str >> 7) & 0X1F;
			if (rd != 0)
			{
				if ((int32_t)mr->regs[rs1] < (int32_t)mr->regs[rs2])
					mr -> regs[rd] = 1;
				else
					mr -> regs[rd] = 0;
			}
			break;
		}

		case 0X22: //SLTU
		{
			uint32_t rs1 = (str >> 12) & 0X1F;
			uint32_t rs2 = (str >> 17) & 0X1F;
			uint32_t rd= (str >> 7) & 0X1F;
			if (rd != 0)
			{
				if (mr ->regs[rs1] < mr -> regs [rs2])
					mr -> regs[rd] = 1;
				else
					mr -> regs[rd] = 0;
			}
			break;
		}

		case 0X23: // XOR
		{
			uint32_t rs1 = (str >> 12) & 0X1F;
			uint32_t rs2 = (str >> 17) & 0X1F;
			uint32_t rd= (str >> 7) & 0X1F;
			if (rd != 0)
				mr ->regs[rd]= mr -> regs [rs1] ^ mr -> regs [rs2];
			break;
		}

		case 0X24: // OR
		{
			uint32_t rs1 = (str >> 12) & 0X1F;
			uint32_t rs2 = (str >> 17) & 0X1F;
			uint32_t rd= (str >> 7) & 0X1F;
			if (rd != 0)
				mr ->regs[rd]= mr -> regs [rs1] | mr -> regs [rs2];
			break;
		}

		case 0X25: // AND
		{
			uint32_t rs1 = (str >> 12) & 0X1F;
			uint32_t rs2 = (str >> 17) & 0X1F;
			uint32_t rd= (str >> 7) & 0X1F;
			if (rd != 0)
				mr ->regs[rd]= mr -> regs [rs1] & mr -> regs [rs2];
			break;
	
		}
		case 0X27: // EBREAK
		{
			mr -> halt = 1; 
			break;
	
		}
		case 0X38 : //MUL
		{
			uint32_t rs1 = (str >> 12) & 0X1F;
			uint32_t rs2 = (str >> 17) & 0X1F;
			uint32_t rd= (str >> 7) & 0X1F;
			if (rd != 0)
				mr ->regs[rd]= (mr -> regs [rs1] * mr -> regs [rs2]);
			break;
		}
		case 0X39 : //MULH
		{
			uint32_t rs1 = (str >> 12) & 0X1F;
			uint32_t rs2 = (str >> 17) & 0X1F;
			uint32_t rd= (str >> 7) & 0X1F;
			int64_t res = (int64_t)(int32_t)mr->regs[rs1] * (int64_t)(int32_t)mr->regs[rs2];
			if (rd != 0)
				mr ->regs[rd]= res >>32;
			break;
		}
		case 0X3A : //MULHSU
		{
			uint32_t rs1 = (str >> 12) & 0X1F;
			uint32_t rs2 = (str >> 17) & 0X1F;
			uint32_t rd= (str >> 7) & 0X1F;
			int64_t res = (int64_t)(int32_t)mr->regs[rs1] * (uint64_t)(uint32_t)mr->regs[rs2];
			if (rd != 0)
				mr ->regs[rd]= res >>32;
			break;
		}
		case 0X3B : //DIV
		{
			uint32_t rs1 = (str >> 12) & 0X1F;
			uint32_t rs2 = (str >> 17) & 0X1F;
			uint32_t rd= (str >> 7) & 0X1F;
			if (mr -> regs[rs2] == 0)
				mr -> regs[rd]= -1;  
			else if ( mr ->regs[rs1]== -1*(1 << 31) && mr ->regs[rs2] == -1)
				mr -> regs[rd]= -(1 << 31); 
			else
				 mr -> regs[rd]= mr->regs[rs1] /mr->regs[rs2]; 
			break;
		}
		case 0X3C : //DIVU
		{
			uint32_t rs1 = (str >> 12) & 0X1F;
			uint32_t rs2 = (str >> 17) & 0X1F;
			uint32_t rd= (str >> 7) & 0X1F;
			if (mr -> regs[rs2] == 0)
				mr -> regs[rd]= -1;  		
			else
				 mr -> regs[rd]= mr->regs[rs1] /mr->regs[rs2]; 
			break;
		}
		case 0X3D : //REM
		{
			uint32_t rs1 = (str >> 12) & 0X1F;
			uint32_t rs2 = (str >> 17) & 0X1F;
			uint32_t rd= (str >> 7) & 0X1F;
			if (mr -> regs[rs2] == 0)
				mr -> regs[rd]= mr ->regs[rs1];  
			else if ( mr ->regs[rs1]== -(1 << 31) && mr ->regs[rs2] == -1)
				mr -> regs[rd]= 0; 
			else
				 mr -> regs[rd]= mr -> regs[rs1] - mr ->regs[rs2] * (mr->regs[rs1] /mr->regs[rs2]); 
			break;
		}
		case 0X3E : //REM
		{
			uint32_t rs1 = (str >> 12) & 0X1F;
			uint32_t rs2 = (str >> 17) & 0X1F;
			uint32_t rd= (str >> 7) & 0X1F;
			if (mr -> regs[rs2] == 0)
				mr -> regs[rd]= mr ->regs[rs1];   
			else
				 mr -> regs[rd]= mr -> regs[rs1] - mr ->regs[rs2] * (mr->regs[rs1] /mr->regs[rs2]); 
			break;
		}
		default:
			break;
	}
	
}



int minirisc_run(minirisc_t *mr)
{
	while ((mr -> halt) ==0)
	{
		minirisc_fetch(mr);
		minirisc_decode_and_execute(mr) ; 
		mr -> PC = mr -> next_PC; 
	}
	return 0 ;
}