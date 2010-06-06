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
