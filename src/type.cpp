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

#include "type.h"
#include "main.h"
#include "lib/string.h"

#include <cassert>
#include <sstream>

using namespace std;
using namespace ACCPP;

Type::Type(const String &name, const Type *parent) : parent(parent), status(FORWARD), name(name)
{
}

const Function *Type::LookupFunction(const FunctionPrototype &function) const
{
#if 0
	String argumentProtocol;
	for(unsigned int i = 0;i < function.GetArgCount();++i)
	{
		argumentProtocol += function.GetArgType(i).GetType()->GetName();
		if(i != function.GetArgCount()-1)
			argumentProtocol += ", ";
	}
	Print(ML_NOTICE, "Looking up function %s::%s(%s)", name.c_str(), function.GetName().c_str(), argumentProtocol.c_str());
#endif

	// Lookup the function.
	pair<FunctionMap::const_iterator, FunctionMap::const_iterator> range = functions.equal_range(function.GetName());
	for(FunctionMap::const_iterator iter = range.first;iter != range.second;++iter)
	{
		if(iter->second.CheckPrototype(function))
			return &iter->second;
	}
	if(parent != NULL)
		return parent->LookupFunction(function);
	return NULL;
}

bool Type::IsKindOf(const Type *other) const
{
	if(other == this)
		return true;
	if(parent != NULL)
		return parent->IsKindOf(parent);
	return false;
}

void Type::MakePrimitive()
{
	status = PRIMITIVE;
}

////////////////////////////////////////////////////////////////////////////////

TypeHierarchy::TypeHierarchy()
{
	static const char* primitives[NUM_TYPES] = {"void", "str", "char", "int", "fixed"};

	for(unsigned int i = 0;i < NUM_TYPES;++i)
	{
		primitiveTypes[i] = CreateType(primitives[i], NULL);
		primitiveTypes[i]->MakePrimitive();
	}
}

Type *TypeHierarchy::CreateType(const String &name, const Type *parent)
{
	// Check for an already existing type.
	TypeMap::iterator existing = types.find(name);
	if(existing != types.end())
	{
		if(existing->second.IsForwardDeclared())
			return &existing->second;
		else
			return NULL;
	}

	return &types.insert(pair<String, Type>(name, Type(name, parent))).first->second;
}

const Type *TypeHierarchy::GetType(const String &name) const
{
	TypeMap::const_iterator item = types.find(name);
	if(item == types.end())
		return NULL;
	return &item->second;
}

////////////////////////////////////////////////////////////////////////////////

FunctionPrototype::FunctionPrototype(String name, unsigned int argc, const TypeRef* argt) : name(name), argc(argc)
{
	TypeRef *paramTypes = new TypeRef[argc];
	for(unsigned int i = 0;i < argc;++i)
		paramTypes[i] = argt[i];
	this->argt = paramTypes;
}

FunctionPrototype::~FunctionPrototype()
{
	delete[] argt;
}

bool FunctionPrototype::operator==(const FunctionPrototype &other) const
{
	if(GetArgCount() != other.GetArgCount())
		return false;

	for(unsigned int i = 0;i < GetArgCount();++i)
	{
		if(other.GetArgType(i).GetType()->IsKindOf(GetArgType(i).GetType()))
			return false;
	}
	return GetName().Compare(other.GetName()) == 0;
}

////////////////////////////////////////////////////////////////////////////////

Function::Function(const TypeRef &returnType, const FunctionPrototype &function) :
	returnType(returnType), prototype(function)
{
}

bool Function::CheckPrototype(const FunctionPrototype &function) const
{
	return prototype == function;
}

////////////////////////////////////////////////////////////////////////////////

Symbol::Symbol(unsigned int local, Scope scope, const String &name, const TypeRef &type) :
	name(name), isFunction(false), scope(scope), local(local), index(0),
	type(type), func(NULL)
{
}

Symbol::Symbol(unsigned int local, const Function *func) :
	name(func->GetPrototype().GetName()), isFunction(true), scope(GLOBAL), local(local), index(0),
	type(NULL), func(func)
{
}

String Symbol::AssignSymbol() const
{
	static const char* const instructions[7] = {"assignscriptvar", "assignmapvar", "assignworldvar", "assignglobalvar", "assignmaparray", "assignworldarray", "assignglobalarray"};
	stringstream ss;
	ss << instructions[scope];
	ss << " ";
	ss << local;
	return ss.str().c_str();
}

String Symbol::CallFunction() const
{
	assert(IsFunction());

	stringstream ss;
	ss << "call " << local;
	return ss.str().c_str();
}

String Symbol::PushSymbol() const
{
	static const char* const instructions[7] = {"pushscriptvar", "pushmapvar", "pushworldvar", "pushglobalvar", "pushmaparray", "pushworldarray", "pushglobalarray"};
	stringstream ss;
	ss << instructions[scope];
	ss << " ";
	ss << local;
	return ss.str().c_str();
}
