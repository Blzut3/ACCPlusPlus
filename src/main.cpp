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

#include <iostream>
#include <fstream>
#include <cstdarg>
#include <cstdlib>
#include <cstring>

#include "main.h"
#include "preprocessor.h"

using namespace std;

bool g_verbose = true;

void Error(const char* error, ...)
{
	char* errorMsg = new char[strlen(error) + 8];
	sprintf(errorMsg, "Error: %s\n", error);
	va_list list;
	va_start(list, error);
	vfprintf(stderr, errorMsg, list);
	va_end(list);
	delete[] errorMsg;
	exit(0);
}

const char* ReadFile(const char* filename)
{
	ifstream in(filename, ios_base::binary|ios_base::in);
	if(!in.is_open())
	{
		Error("Could not open \"%s\".\n", filename);
		return NULL;
	}
	in.seekg(0, ios_base::end);
	int size = in.tellg();
	char* inBuffer = new char[size+1];
	inBuffer[size] = 0;
	in.seekg(0, ios_base::beg);
	in.read(inBuffer, size);
	if(in.fail())
	{
		delete[] inBuffer;
		Error("Could not read from \"%s\"\n", filename);
		return NULL;
	}
	in.close();

	return inBuffer;
}

int main(int argc, char* argv[])
{
	if(argc <= 1)
	{
		cout << "ACS++ Compiler: no input files.\n";
		return 0;
	}

	const char* inFile = NULL;
	for(int i = 1;i < argc;i++)
	{
		inFile = argv[i]; // To expand later.
	}

	Preprocessor preprocessor;
	preprocessor.AddDefine(DefineConstant("ACCPP", "1", 0, NULL));
	string outBuffer = preprocessor.ProcessCode(inFile);

	cout << outBuffer;
	return 0;
}
