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

#include <cstring>
#include <sstream>
#include <stack>

#include "main.h"
#include "preprocessor.h"
#include "scanner.h"

using namespace std;

typedef map<string, const DefineConstant>::const_iterator DefineIterator;

DefineConstant::DefineConstant(const std::string &name, const std::string &replacement, short numVars, const char* const varList[]) : name(name), replacement(replacement), numVars(numVars)
{
	if(numVars != 0)
	{
		// Define is a macro, so scan for identifiers and match it with the variables.
		Scanner sc(replacement.c_str(), replacement.length());
		int offset = 0;
		bool quoteOnReplace = false;

		while(sc.GetNextToken())
		{
			if(sc->token != TK_Identifier && quoteOnReplace)
				quoteOnReplace = false;

			if(sc->token == TK_Identifier)
			{
				for(short i = 0;i < numVars;i++)
				{
					if(string((const char*)sc->str).compare(varList[i]) == 0)
					{
						Replace r;
						r.position = sc.GetPos() + offset - string((const char*)sc->str).length();
						r.index = i;
						r.length = string((const char*)sc->str).length();

						if(quoteOnReplace)
						{
							r.length--;

							this->replacement.replace(sc.GetPos() + offset - string((const char*)sc->str).length() - 1, 1, 1, '"');
							this->replacement.replace(sc.GetPos() + offset - 1, 1, 1, '"');
							quoteOnReplace = false;
						}

						replaces.push_back(r);
						break;
					}
				}
			}
			else if(sc->token == TK_MacroConcat)
			{
				this->replacement.erase(sc.GetLinePos() + offset, 2);
				offset -= 2;
			}
			else if(sc->token == '#')
			{
				// This should be true if there's no whitespace.
				if(sc.GetPos()-1 == sc.GetLinePos())
					quoteOnReplace = true;
			}
		}

		if(sc.GetPos() != replacement.length())
			this->replacement.erase(sc.GetPos() + offset);
	}
}

string DefineConstant::DoReplace(const char* const parameters[]) const
{
	if(numVars != 0 && parameters != NULL)
	{
		string out(replacement);
		int offset = 0;
		for(list<Replace>::const_iterator iter = replaces.begin();iter != replaces.end();++iter)
		{
			out.replace(iter->position + offset, iter->length, parameters[iter->index]);
			offset += strlen(parameters[iter->index]) - iter->length;
		}
		return out;
	}
	return replacement;
}

////////////////////////////////////////////////////////////////////////////////

void Preprocessor::AddDefine(const DefineConstant &constant)
{
	constantMap.insert(pair<string, DefineConstant>(constant.GetName(), constant));
}

void Preprocessor::GetImports(string* buffer) const
{
	unsigned int i = 0;
	for(list<string>::const_iterator iter = importList.begin();iter != importList.end();++iter)
	{
		buffer[i++] = *iter;
	}
}

string Preprocessor::ProcessCode(const char* filename, bool importing, bool dumpImports)
{
	DefineIterator item = constantMap.find("LANG_ASM");
	bool isASM = (item != constantMap.end());

	const char* inBuffer = ReadFile(filename);
	string in = inBuffer;
	delete[] inBuffer;

	// First we want to normalize the line endings.  We'll use UNIX style.
	for(int i = 0;(i = in.find("\n\r", i)) != string::npos;)
		in.replace(i, 2, "\n");
	for(int i = 0;(i = in.find('\r', i)) != string::npos;)
		in.replace(i++, 1, 1, '\n');

	// We'll use a stringstream to make life a little easier.
	stringstream out(ios_base::out);
	Scanner sc(in.c_str(), in.length());
	sc.SetScriptIdentifier(filename);
	sc.GetNextToken();

	// Now we need to get each line.
	int pos = 0;
	int ignore = 0;
	int ifLevel = 0;
	int setLine = 0;
	while(sc->token != TK_NoToken)
	{
		if(sc->token == '#')
		{
			if(pos != sc.GetPos()-1 && ignore == 0)
			{
				if(setLine)
				{
					out << "/*meta:" << filename << ":" << setLine << "*/";
					setLine = 0;
				}
				out << in.substr(pos, sc.GetPos()-pos-1);
			}

			sc.MustGetToken(TK_Identifier);
			if(string((const char*)sc->str).compare("define") == 0)
			{
				sc.MustGetToken(TK_Identifier);
				string name = string((const char*)sc->str);
				short numVars = 0;
				stack<string> params;
				if(sc.CheckToken('('))
				{
					do
					{
						sc.MustGetToken(TK_Identifier);
						numVars++;
						params.push(string((const char*)sc->str));
					}
					while(sc.CheckToken(','));
					sc.MustGetToken(')');
				}

				char** varList = new char*[numVars];
				for(short i = numVars-1;i >= 0;i--)
				{
					string param = params.top();
					varList[i] = new char[param.length()+1];
					strcpy(varList[i], param.c_str());
					params.pop();
				}
				int newLine = sc.SkipLine();
				if(sc.GetLine() != newLine)
					setLine = newLine;

				AddDefine(DefineConstant(name.c_str(), string((const char*)sc->str), numVars, varList));
				if(g_verbose)
					Print(ML_NOTICE, "Adding Define: %s as \"%s\".", name.c_str(), string((const char*)sc->str).c_str());
				for(short i = 0;i < numVars;i++)
					delete[] varList[i];
				delete[] varList;
			}
			else if(string((const char*)sc->str).compare("library") == 0)
			{
				sc.MustGetToken(TK_StringConst);
				if(!importing)
					libName = string((const char*)sc->str);
				else
					importList.push_back(string((const char*)sc->str));
			}
			else if(string((const char*)sc->str).compare("include") == 0 || string((const char*)sc->str).compare("import") == 0)
			{
				bool import = string((const char*)sc->str).compare("import") == 0;
				sc.MustGetToken(TK_StringConst);
				// We will use import blocks to simply preprocessing work.
				// Note that we don't need to enter an import block if we're already in one.
				if(!isASM || !import)
				{
					if(import && !importing)
						out << "import{";
					out << "/*meta:" << string((const char*)sc->str).c_str() << ":1*/" << ProcessCode(string((const char*)sc->str).c_str(), import, false);
					if(import && !importing)
						out << "}";
					out << "\n";
				}
				else
					ProcessCode(string((const char*)sc->str).c_str(), import, false);
				sc.SkipLine();
				setLine = sc.GetLine();
			}
			else if(string((const char*)sc->str).compare("ifdef") == 0 || string((const char*)sc->str).compare("ifndef") == 0)
			{
				bool invert = string((const char*)sc->str).compare("ifndef") == 0;

				ifLevel++;
				if(ignore > 0)
					ignore++;
				else
				{
					sc.MustGetToken(TK_Identifier);
					DefineIterator item = constantMap.find(string((const char*)sc->str));
					if((!invert && item == constantMap.end()) || (invert && item != constantMap.end()))
						ignore++;
				}
				sc.SkipLine();
			}
			else if(string((const char*)sc->str).compare("endif") == 0)
			{
				ifLevel--;
				if(ifLevel < 0)
					sc.ScriptMessage(Scanner::ERROR, "Unmatched #endif.\n");
				if(ignore > 0)
					ignore--;
				sc.SkipLine();
				setLine = sc.GetLine();
			}
			else if(string((const char*)sc->str).compare("error") == 0)
			{
				sc.MustGetToken(TK_StringConst);
				sc.ScriptMessage(Scanner::ERROR, "%s", string((const char*)sc->str).c_str());
			}
			else if(string((const char*)sc->str).compare("warning") == 0)
			{
				sc.MustGetToken(TK_StringConst);
				sc.ScriptMessage(Scanner::WARNING, "%s", string((const char*)sc->str).c_str());
				sc.SkipLine();
			}
			if((setLine || sc.GetPos() != sc.GetScanPos()) && ignore == 0)
				setLine = sc.GetLine();
			pos = sc.GetPos();
			sc.GetNextToken();
			continue;
		}
		else
		{
			if(ignore > 0)
			{
				sc.SkipLine();
				sc.GetNextToken();
				continue;
			}

			if(setLine)
			{
				// If we skipped over some whitespace we can adjust the position
				if(setLine != sc.GetLine())
					pos = sc.GetPos()-string((const char*)sc->str).length()-sc.GetLinePos();
				out << "/*meta:" << filename << ":" << sc.GetLine() << "*/";
				setLine = 0;
			}

			int expectedLine = sc.GetLine();
			do
			{
				if(expectedLine != sc.GetLine())
					break;

				if(sc->token == TK_Identifier)
				{
					DefineIterator item = constantMap.find(string((const char*)sc->str));
					if(item != constantMap.end())
					{
						if(item->second.GetNumParameters() > 0)
						{
							// macro evaluation.
							int macroStart = sc.GetPos();
							sc.MustGetToken('(');
							char** paramList = new char*[item->second.GetNumParameters()];
							int numParameters = 0;
							int paramStart = sc.GetPos();
							int paramEnd = paramStart;
							int level = 0;
							while(sc.GetNextToken())
							{
								switch(sc->token)
								{
									case '(':
										level++;
										break;
									case ')':
										level--;
										if(level >= 0)
											break;
									case ',':
										paramEnd = sc.GetPos()-1;
										paramList[numParameters] = new char[paramEnd-paramStart+1];
										strcpy(paramList[numParameters], in.substr(paramStart, paramEnd-paramStart).c_str());
										numParameters++;
										if(numParameters > item->second.GetNumParameters())
											sc.ScriptMessage(Scanner::ERROR, "Macro %s only takes %d parameters.", item->first.c_str(), item->second.GetNumParameters());

										if(level < 0)
										{
											if(numParameters != item->second.GetNumParameters())
												sc.ScriptMessage(Scanner::ERROR, "Macro %s expected %d parameters, but got %d instead.", item->first.c_str(), item->second.GetNumParameters(), numParameters);
											goto FinishParameters;
										}
										paramStart = sc.GetPos();
										break;
								}
							}
						FinishParameters:
							if(numParameters != item->second.GetNumParameters())
								sc.ScriptMessage(Scanner::ERROR, "Macro %s requires %d parameters, but got %d instead.", item->first.c_str(), item->second.GetNumParameters(), numParameters); 
							out << in.substr(pos, macroStart-pos-item->first.length()) << item->second.DoReplace(paramList);
							for(int i = 0;i < item->second.GetNumParameters();i++)
								delete[] paramList[i];
							delete[] paramList;
						}
						else
							out << in.substr(pos, sc.GetPos()-pos-item->first.length()) << item->second.DoReplace(NULL);
						pos = sc.GetPos();
					}
				}
			}
			while(sc.GetNextToken());
		}
	}

	if(pos != sc.GetPos())
		out << in.substr(pos);

	// Dump some ASM for libraries
	if(dumpImports && importList.size() > 0)
	{
		if(!isASM)
			out << "asm {\n";

		if(importList.size() > 0)
		{
			out << "section load\n";
			for(list<string>::const_iterator iter = importList.begin();iter != importList.end();++iter)
			{
				if(iter != importList.begin())
					out << ",\n";
				out << "\t\"" << *iter << "\"";
			}
		}

		if(!isASM)
			out << "\n}";
		else
			out << "\n";
	}

	return out.str();
}
