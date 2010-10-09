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

using namespace std;

Type::Type(const string &name, const Type *parent) : parent(parent), status(FORWARD), name(name)
{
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
	static const char* primitives[NUM_TYPES] = {"void", "char", "int", "fixed", "str"};

	for(unsigned int i = 0;i < NUM_TYPES;i++)
	{
		primitiveTypes[i] = CreateType(primitives[i], NULL);
		primitiveTypes[i]->MakePrimitive();
	}
}

Type *TypeHierarchy::CreateType(const string &name, const Type *parent)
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

	return &types.insert(pair<std::string, Type>(name, Type(name, parent))).first->second;
}

const Type *TypeHierarchy::GetType(const string &name) const
{
	TypeMap::const_iterator item = types.find(name);
	if(item == types.end())
		return NULL;
	return &item->second;
}
