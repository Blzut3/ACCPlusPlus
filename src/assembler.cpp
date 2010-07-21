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
#include <cstring>

using namespace std;

// Helper ----------------------------------------------------------------------

inline void ToUpper(string &str)
{
	transform(str.begin(), str.end(), str.begin(), ::toupper);
}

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
		bool			argsVariable;
		string			argFormat;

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

// Linked List structure for assembled code.
class Assembler::ByteCode
{
	public:
		ByteCode() : opcode(NULL), offset(0), next(NULL)
		{
		}
		~ByteCode()
		{
			if(args != NULL)
				delete[] args;

			if(next != NULL)
				delete next;
		}

		void			Allocate(Assembler::Instruction *opcode)
		{
			this->opcode = opcode;
			args = new int[opcode->args];
			numArgs = opcode->args;
		}

		void			AllocateArgumentSpace(unsigned int numIndex)
		{
			int* newArgs = new int[numArgs + args[numIndex]];
			memcpy(newArgs, args, opcode->args*sizeof(int));
			delete[] args;
			args = newArgs;
		}

		unsigned int	GetOffset() const
		{
			return offset;
		}

		ByteCode		*Next()
		{
			// Nothing here, so don't waste space.
			if(opcode == NULL)
				return this;

			if(next == NULL)
			{
				next = new ByteCode();
				next->offset = offset + 4*opcode->args;
			}
			return next;
		}

		void			SetArgument(unsigned int index, int value)
		{
			args[index] = value;
		}

	protected:
		const Assembler::Instruction *opcode;
		unsigned int			numArgs;
		int*					args;
		unsigned int			offset;

		Assembler::ByteCode		*next;
};

// Data Types ------------------------------------------------------------------

// Assembler -------------------------------------------------------------------

Assembler::Assembler()
{
	code[0] = code[1] = new ByteCode();
}

Assembler::~Assembler()
{
	if(code[0] != NULL)
		delete code[0];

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

			// If we get a colon we have a label
			if(sc.CheckToken(':'))
			{
				labelIndex[sc.str] = code[0]->Next();
				continue;
			}

			ToUpper(sc.str);
			Instruction *instr = InstructionByMnemonic(sc.str);
			if(instr == NULL)
				sc.ScriptMessage(Scanner::ERROR, "Unknown mnemonic '%s'.", sc.str.c_str());

			// Create our code storage.
			code[0] = code[0]->Next();
			code[0]->Allocate(instr);
			unsigned char i = 0;
			int lastValue = 0;
			for(string::iterator iter = instr->argFormat.begin();iter != instr->argFormat.end();iter++)
			{
				if(*iter == '-')
				{
					code[0]->AllocateArgumentSpace(i - 1);
					while(lastValue-- > 0)
					{
						sc.MustGetToken(',');
						sc.MustGetToken(TK_IntConst);
						code[0]->SetArgument(i++, sc.number);
					}
					continue;
				}

				if(i != 0)
					sc.MustGetToken(',');

				sc.MustGetToken(TK_IntConst);
				lastValue = sc.number;
				code[0]->SetArgument(i++, lastValue);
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
	instruction->args = 0;
	instruction->argsVariable = false;

	sc.MustGetToken(TK_Identifier);
	ToUpper(sc.str);
	instruction->name = sc.str;

	if(g_verbose)
		Print(ML_NOTICE, "Adding assembly mnemonic %d => %s.", instruction->opcode, instruction->name.c_str());

	// If this is a direct opcode we need to link it with it's indirect variant.
	if(direct)
	{
		sc.MustGetToken(',');
		sc.MustGetToken(TK_Identifier);

		ToUpper(sc.str);
		Instruction *parent = InstructionByMnemonic(sc.str);
		if(parent == NULL)
			sc.ScriptMessage(Scanner::ERROR, "Could not find mnemonic '%s', did you define it first?", sc.str.c_str());
		if(parent->alternate != NULL)
			sc.ScriptMessage(Scanner::WARNING, "Mnemonic already had an alternate defined.");
		parent->alternate = instruction;
		instruction->alternate = parent;
	}

	sc.MustGetToken(',');
	// Scan the args format string and collect some information.
	sc.MustGetToken(TK_StringConst);
	instruction->argFormat = sc.str;
	bool first = true;
	for(string::iterator iter = sc.str.begin();iter != sc.str.end();iter++)
	{
		switch(*iter)
		{
			case '-':
				if(first)
					sc.ScriptMessage(Scanner::ERROR, "Variable parameter can not be first.");
				else if(instruction->argsVariable)
					sc.ScriptMessage(Scanner::ERROR, "Only one variable parameter is supported.");
				instruction->argsVariable = true;
				break;
			case 'I':
			case 'S':
			case 'B':
				instruction->args++;
				break;
			default:
				sc.ScriptMessage(Scanner::ERROR, "Mnemonic parameters must be either 'B', 'S', 'I', or '-'.");
				break;
		}
		first = false;
	}

	instructionMap.insert(InstructionMap::value_type(instruction->name, instruction));
}
