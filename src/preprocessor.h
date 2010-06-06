#ifndef __PREPROCESSOR_H__
#define __PREPROCESSOR_H__

#include <list>
#include <map>
#include <string>

class DefineConstant
{
	public:
		DefineConstant(const std::string &name, const std::string &replacement, short numVars=NULL, const char* const varList[]=NULL);

		std::string			DoReplace(const char* const parameters[]) const;
		const std::string	&GetName() const { return name; }
		short				GetNumParameters() const { return numVars; }
	protected:
		struct Replace
		{
			public:
				int		position;
				short	index;
				int		length;
		};

		const std::string	name;
		std::string			replacement;
		std::list<Replace>	replaces;
		const short			numVars;
};

class Preprocessor
{
	public:
		void		AddDefine(const DefineConstant &constant);
		std::string	ProcessCode(const char* filename);
	protected:
		std::map<std::string, const DefineConstant>	constantMap;
};

#endif /* __PREPROCESSOR_H__ */
