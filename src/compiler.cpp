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

#include "compiler.h"
#include "expression.h"
#include "main.h"
#include "scanner.h"
#include "type.h"

#include <cstdio>
#include <iostream>
#include <sstream>

using namespace std;

Compiler::Compiler() : out(ios_base::out), currentScope(0)
{
	types = new TypeHierarchy();
}

Compiler::~Compiler()
{
	delete types;
}

std::string Compiler::Compile(const string &in)
{
	Scanner sc(in.c_str());

	return Compile(sc);
}

std::string Compiler::Compile(Scanner &sc)
{
	// Clear
	out.str("");

	while(sc.TokensLeft())
	{
		if(sc.CheckToken(TK_Identifier))
		{
			if(string((const char*)sc->str).compare("asm") == 0)
			{
				out << ParseAssemblyBlock(sc);

				continue;
			}
			else if(string((const char*)sc->str).compare("class") == 0)
			{
				const Type *parent = NULL;
				sc.MustGetToken(TK_Identifier);
				string newClassName(string((const char*)sc->str));
				if(sc.CheckToken(':'))
				{
					sc.MustGetToken(TK_Identifier);
					parent = types->GetType(string((const char*)sc->str));
					if(!parent || parent->IsPrimitive() || parent->IsForwardDeclared())
						sc.ScriptMessage(Scanner::ERROR, "Attempt to extend an incomplete type.");
				}
				Type *newType = types->CreateType(newClassName, parent);
				sc.MustGetToken('{');
				while(!sc.CheckToken('}'))
				{
					bool asmFunction = false;

					sc.MustGetToken(TK_Identifier);
					if(string((const char*)sc->str).compare("asm") == 0)
					{
						asmFunction = true;
						sc.MustGetToken(TK_Identifier);
					}

					if(string((const char*)sc->str).compare("public") == 0 || string((const char*)sc->str).compare("protected") == 0 || string((const char*)sc->str).compare("private") == 0)
					{
						sc.MustGetToken(TK_Identifier);
						const Type *retType = types->GetType(string((const char*)sc->str));
						sc.MustGetToken(TK_Identifier);
						string functionName(string((const char*)sc->str));
						sc.MustGetToken('(');
						while(!sc.CheckToken(')'))
						{
						}
						ParseAssemblyBlock(sc);
					}
					else
						sc.ScriptMessage(Scanner::ERROR, "Expected member visibility (public/protected/private).");
				}

				continue;
			}
			else
				sc.Rewind();
		}

		out << ParseScript(sc);
	}
	

	DumpStringTable();

	return out.str();
}

void Compiler::DumpStringTable()
{
	if(stringTable.size() > 0)
	{
		out << "section strings\n";
		map<string, string>::const_iterator iter = stringTable.begin();
		while(iter != stringTable.end())
		{
			out << "\t" << iter->second << ": \"" << Scanner::Escape(iter->first.c_str()) << "\"";
			++iter;
			if(iter != stringTable.end())
				out << ",";
			out << "\n";
		}
	}
}

std::string Compiler::GetString(const std::string &lookup)
{
	map<string, string>::const_iterator item = stringTable.find(lookup);
	if(item == stringTable.end())
	{
		char label[13];
		sprintf(label, "Str%09X", static_cast<unsigned int>(stringTable.size()));

		stringTable.insert(pair<string, string>(lookup, label));
		return label;
	}
	return item->second;
}

Symbol *Compiler::FindSymbol(const string &name)
{
	map<string, Symbol>::iterator iter = symbolTable.find(name);
	if(iter != symbolTable.end())
		return &iter->second;
	return NULL;
}

std::string Compiler::ParseAssemblyBlock(Scanner &sc)
{
	stringstream out;

	sc.MustGetToken('{');
	unsigned int blockStart = sc.GetScanPos();
	unsigned int blockEnd;
	unsigned int levelCounter = 0;
	do
	{
		blockEnd = sc.GetScanPos();
		sc.GetNextToken();
		if(sc->token == '}')
		{
			if(levelCounter == 0)
			{
				out << string(sc.GetData()+blockStart, blockEnd-blockStart) << "\n";
				break;
			}
			levelCounter--;
		}
		else if(sc->token == '{')
			levelCounter++;
	}
	while(sc.TokensLeft());

	return out.str();
}

string Compiler::ParseScript(Scanner &sc)
{
	unsigned int localVar = 0;
	Symbol *localSymbol;

	stringstream out;

	sc.MustGetToken('{');
	while(!sc.CheckToken('}'))
	{
		bool assignLocal = false;

		// Variable declaration
		if(sc.CheckToken(TK_Identifier))
		{
			const Type *varType = types->GetType(string((const char*)sc->str));
			if(varType)
			{
				sc.MustGetToken(TK_Identifier);
				symbolTable.insert(pair<string, Symbol>(string((const char*)sc->str), Symbol(localVar++, Symbol::LOCAL, string((const char*)sc->str), varType)));
				assignLocal = true;
				localSymbol = FindSymbol(string((const char*)sc->str));
				if(!sc.CheckToken('='))
				{
					sc.MustGetToken(';');
					continue;
				}
			}
			else
				sc.Rewind();
		}

		ExpressionNode *node = ExpressionNode::ParseExpression(*this, sc, out);
		node->DumpExpression(out);
		delete node;
		sc.MustGetToken(';');

		if(assignLocal)
			out << localSymbol->AssignSymbol() << "\n";
	}

	return out.str();
}

void Compiler::PopScope()
{
	map<string, Symbol>::iterator item;
	for(item = symbolTable.begin();item != symbolTable.end();++item)
	{
		if(item->second.GetLocal() == currentScope)
			symbolTable.erase(item);
	}
	--currentScope;
}

void Compiler::PushScope()
{
	++currentScope;
}
