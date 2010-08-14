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
#include <sstream>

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
		ByteCode() : args(NULL), opcode(NULL), offset(0), labeled(false), next(NULL)
		{
		}
		~ByteCode()
		{
			if(args != NULL)
				delete[] args;

			if(HasNext())
				delete next;
		}

		void			Allocate(Assembler::Instruction *opcode)
		{
			this->opcode = opcode;
			if(args != NULL)
				delete[] args;
			args = new int[opcode->args];
			numArgs = opcode->args;
		}

		void			AllocateArgumentSpace(unsigned int numIndex)
		{
			unsigned int oldSize = GetSize();
			numArgs += args[numIndex];
			int* newArgs = new int[numArgs];
			memcpy(newArgs, args, opcode->args*sizeof(int));
			delete[] args;
			args = newArgs;
			if(next != NULL)
				PushOffset(GetSize() - oldSize);
		}

		bool			IsLabeled() const
		{
			return labeled;
		}

		bool			IsNull() const
		{
			return opcode == NULL;
		}

		bool			HasNext() const
		{
			return next == NULL || next->IsNull();
		}

		int				GetArgument(unsigned int i) const
		{
			if(i >= numArgs)
				return 0;
			return args[i];
		}

		unsigned int	GetNumArguments() const
		{
			return numArgs;
		}

		unsigned int	GetOffset() const
		{
			return offset;
		}

		unsigned int	GetSize() const
		{
			unsigned int i = 0;
			unsigned int size = 4;
			int lastValue = 0;
			char lastType = '\0';
			for(string::const_iterator iter = opcode->argFormat.begin();iter != opcode->argFormat.end();iter++)
			{
				switch(*iter)
				{
					default:
						size += 4;
						break;
					case 'S':
						size += 2;
						break;
					case 'B':
						size += 1;
						break;
					case '-':
						size += lastValue*(lastType == 'B' ? 1 : (lastType == 'S' ? 2 : 4));
						break;
				}
				if(*iter != '-')
				{
					lastValue = GetArgument(i++);
					lastType = *iter;
				}
				else
					i += lastValue;
			}
			return size;
		}

		ByteCode		*Next()
		{
			// Nothing here, so don't waste space.
			if(opcode == NULL)
				return this;

			if(next == NULL)
			{
				next = new ByteCode();
				next->offset = offset + GetSize();
			}
			return next;
		}

		const Assembler::Instruction	*OpCode() const
		{
			return opcode;
		}

		void			PushOffset(int offset)
		{
			this->offset += offset;
			if(next != NULL)
				next->PushOffset(offset);
		}

		void			Relink(ByteCode *next)
		{
			this->next = next;
			// Recalculate the offsets
			next->offset = offset + GetSize();
			if(next->next != NULL)
				next->Relink(next->next);
		}

		void			SetArgument(unsigned int index, int value)
		{
			if(index >= numArgs)
				return;
			args[index] = value;
		}

		void			SetLabeled(bool labeled)
		{
			this->labeled = labeled;
		}

		unsigned int	SetToAlternate(ByteCode *orig)
		{
			unsigned int i;

			Allocate(orig->OpCode()->alternate);
			for(i = 0;i < orig->numArgs && i < numArgs;i++)
				args[i] = orig->args[i];

			return i;
		}

		void			Unlink()
		{
			next = NULL;
		}

	protected:
		const Assembler::Instruction *opcode;
		unsigned int			numArgs;
		int*					args;
		unsigned int			offset;

		bool					labeled;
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

std::string Assembler::Assemble(const string &input)
{
	Scanner sc(input.c_str());
	return Assemble(sc);
}

std::string Assembler::Assemble(Scanner &sc)
{
	stringstream out(ios_base::out|ios_base::binary);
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
			string identifier = sc.str;
			if(sc.CheckToken(':'))
			{
				labelIndex[identifier] = code[0]->Next();
				code[0]->Next()->SetLabeled(true);
				continue;
			}

			ToUpper(identifier);
			Instruction *instr = InstructionByMnemonic(identifier);
			if(instr == NULL)
				sc.ScriptMessage(Scanner::ERROR, "Unknown mnemonic '%s'.", identifier.c_str());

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
	Optimize();

	ByteCode *pCode = code[1];
	while(pCode->OpCode() != NULL)
	{
		char data[4] = {WriteLittleLongDirect(pCode->OpCode()->opcode)};
		out.write(data, 4);

		// Write out the arguments.  We need to scan for the width of the
		// argument as well.
		string::const_iterator type = pCode->OpCode()->argFormat.begin();
		int lastValue = 0;
		char lastType = '\0';
		for(unsigned int i = 0;i < pCode->GetNumArguments();i++)
		{
			WriteLittleLong(data, pCode->GetArgument(i));
			if(*type != '-')
				lastValue = pCode->GetArgument(i);

			if(*type == '-')
			{
				if(lastValue-- <= 0)
				{
					type++;
					lastType = *type;
				}
			}
			else
			{
				lastType = *type;
				type++;
			}

			switch(lastType)
			{
				default:
					out.write(data, 4);
					break;
				case 'S':
					out.write(data, 2);
					break;
				case 'B':
					out.write(data, 1);
					break;
			}
		}

		pCode = pCode->Next();
	}

	return out.str();
}

Assembler::Instruction *Assembler::InstructionByMnemonic(const string &name)
{
	InstructionMap::iterator iter = instructionMap.find(name);
	if(iter != instructionMap.end())
		return iter->second;
	return NULL; // Can't find instruction
}

void Assembler::Optimize()
{
	// This function handles switching constant pushes to direct mnemonics.

	ByteCode *pCode = code[1];

	ByteCode *firstConstPush = NULL;
	ByteCode *lastConstPush = NULL;
	unsigned short constPushes = 0;
	while(pCode->OpCode() != NULL)
	{
		if(pCode->IsLabeled()) // Only optimize past labels.
			constPushes = 0;

		if(pCode->OpCode()->name.compare("PUSHNUMBER") == 0)
		{
			if(constPushes == 0)
				firstConstPush = pCode;
			lastConstPush = pCode;
			constPushes++;
		}
		else
		{
			if(!pCode->OpCode()->direct && pCode->OpCode()->alternate != NULL &&
				(pCode->OpCode()->alternate->args - pCode->OpCode()->args == constPushes))
			{
				int value = firstConstPush->GetArgument(0);
				unsigned int nextArgIndex = firstConstPush->SetToAlternate(pCode);
				firstConstPush->SetArgument(nextArgIndex++, value);

				ByteCode *relinkPoint = pCode->Next();
				// Copy and clean up if needed
				if(firstConstPush != lastConstPush)
				{
					ByteCode *start = firstConstPush->Next();
					do
					{
						firstConstPush->SetArgument(nextArgIndex++, start->GetArgument(0));
						start = start->Next();
					}
					while(start != lastConstPush);

					pCode->Unlink();
					delete firstConstPush->Next();
				}
				firstConstPush->Relink(relinkPoint);
				pCode = firstConstPush;
			}

			constPushes = 0;
		}

		pCode = pCode->Next();
	}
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

Assembler::ByteCode *Assembler::ResolveLabel(const string &label) const
{
	LabelIndex::const_iterator idx = labelIndex.find(label);
	if(idx != labelIndex.end())
		return idx->second;
	return NULL;
}
