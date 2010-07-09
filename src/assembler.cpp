/*
** Copyright (c) 2010, Braden "Blzut3" Obrzut
** All rights reserved.
**
** Redistribution and use in source and binary forms, with or without
** modification, are permitted provided that the following conditions are met:
**     * Redistributions of source code must retain the above copyright
**       notice, this list of conditions and the following disclaimer.
**     * Redistributions in binary form must reproduce the above copyright
**       notice, this list of conditions and the following disclaimer in the
**       documentation and/or other materials provided with the distribution.
**     * The names of its contributors may be used to endorse or promote
**       products derived from this software without specific prior written
**       permission.
**
** THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
** AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
** IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
** ARE DISCLAIMED. IN NO EVENT SHALL COPYRIGHT HOLDER BE LIABLE FOR ANY DIRECT,
** INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
** (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
** LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
** ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
** (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
** THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*/

#include "assembler.h"
#include "main.h"
#include "scanner.h"

#include <algorithm>

using namespace std;

// Instructions ----------------------------------------------------------------

#define INSTR(instruction,args) PCD_##instruction,
enum Instructions
{
	#include "instructions.def"
	NUM_INSTRUCTIONS
};
#undef INSTR

struct Assembler::Instruction
{
	public:
		unsigned int	opcode;
		string			name;
		unsigned char	args;

		bool			direct;
		Instruction		*alternate;
};

#define INSTR(instruction,args) {PCD_##instruction,#instruction,args},
const Assembler::Instruction Assembler::instructions[] =
{
	#include "instructions.def"
};
#undef INSTR

//InstructionMap Assembler::instructionMap;

// Data Types ------------------------------------------------------------------

// Assembler -------------------------------------------------------------------

Assembler::Assembler()
{
}

Assembler::~Assembler()
{
	for(InstructionMap::iterator iter = instructionMap.begin();iter != instructionMap.end();iter++)
	{
		delete iter->second;
	}
}

void Assembler::Assemble(const string &input)
{
	Scanner sc(input.c_str());
	Assemble(sc);
}

void Assembler::Assemble(Scanner &sc)
{
	while(sc.GetNextToken())
	{
		if(sc.token == TK_Identifier)
		{
			if(sc.str.compare("mnemonic") == 0)
			{
				ParseMnemonic(sc, false);
				continue;
			}
			else if(sc.str.compare("constmnemonic") == 0)
			{
				ParseMnemonic(sc, true);
				continue;
			}

			transform(sc.str.begin(), sc.str.end(), sc.str.begin(), ::toupper);
			Instruction *instr = InstructionByMnemonic(sc.str);
			if(instr == NULL)
				sc.ScriptMessage(Scanner::ERROR, "Unknown mnemonic '%s'.", sc.str.c_str());
			for(unsigned char i = 0;i < instr->args;i++)
			{
				sc.MustGetToken(TK_IntConst);

				if(i != instr->args-1)
					sc.MustGetToken(',');
			}
		}
		else if(sc.token == '}')
			break;
		else
			sc.ScriptMessage(Scanner::ERROR, "Expected assembler instruction.");
	}
}

Assembler::Instruction *Assembler::InstructionByMnemonic(const string &name)
{
	InstructionMap::iterator iter = instructionMap.find(name);
	if(iter != instructionMap.end())
		return iter->second;
	return NULL; // Can't find instruction
}

void Assembler::ParseMnemonic(Scanner &sc, bool direct)
{
	sc.MustGetToken(TK_IntConst);
	Instruction *instruction = new Instruction();
	instruction->opcode = sc.number;
	instruction->direct = direct;
	instruction->alternate = NULL;

	sc.MustGetToken(TK_Identifier);
	instruction->name = sc.str;

	if(g_verbose)
		Print(ML_NOTICE, "Adding assembly mnemonic %d => %s.", instruction->opcode, instruction->name.c_str());

	// If this is a direct opcode we need to link it with it's indirect variant.
	if(direct)
	{
		sc.MustGetToken(',');
		sc.MustGetToken(TK_Identifier);

		Instruction *parent = InstructionByMnemonic(sc.str);
		if(parent == NULL)
			sc.ScriptMessage(Scanner::ERROR, "Could not find mnemonic '%s', did you define it first?", sc.str.c_str());
		if(parent->alternate != NULL)
			sc.ScriptMessage(Scanner::WARNING, "Mnemonic already had an alternate defined.");
		parent->alternate = instruction;
		instruction->alternate = parent;
	}

	sc.MustGetToken(',');
	sc.MustGetToken(TK_IntConst);
	instruction->args = sc.number;

	instructionMap.insert(InstructionMap::value_type(instruction->name, instruction));
}
