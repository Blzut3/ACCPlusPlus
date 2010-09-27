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

#include "expression.h"
#include "scanner.h"

#include <sstream>

using namespace std;

static const struct ExpressionOperator
{
	unsigned char		token;
	unsigned char		density;
	const char* const	instruction;
} operators[] =
{
	// List should start with a NOP and end with a NOP.
	{ '\0', 0, "nop" },

	{ '*', 5, "multiply" },
	{ '/', 5, "divide" },
	{ '%', 5, "modulus" },
	{ '+', 6, "add" },
	{ '-', 6, "subtract" },
	{ TK_AndAnd, 13, "andlogical" },
	{ TK_OrOr, 14, "orlogical" },

	{ '\0', 255, "nop" }
};

ExpressionNode::ExpressionNode(ExpressionNode *parent) : op(&operators[0]), parent(parent)
{
	term[0] = term[1] = NULL;
}

ExpressionNode::~ExpressionNode()
{
	delete term[0];
	delete term[1];
}

void ExpressionNode::DumpExpression(stringstream &out) const
{
	// Check if we have a value or term to push (left)
	if(term[0] == NULL)
		out << "pushnumber " << value << "\n";
	else
		term[0]->DumpExpression(out);

	// right term
	if(term[1] != NULL)
		term[1]->DumpExpression(out);

	// Print the instruction
	if(op->token != '\0')
		out << op->instruction << "\n";
}

ExpressionNode *ExpressionNode::ParseExpression(Scanner &sc, stringstream &out, ExpressionNode *root, unsigned char opLevel)
{
	// We can't back out of our level in this recursion
	unsigned char initialLevel = opLevel;
	if(root == NULL)
		root = new ExpressionNode();

	ExpressionNode *thisNode = root;
	// We're going to basically alternate term/operator in this loop.
	bool awaitingTerm = true;
	do
	{
		if(awaitingTerm)
		{
			// Remember parenthesis are just normal terms.  So recurse.
			if(sc.CheckToken('('))
			{
				thisNode->term[0] = new ExpressionNode(thisNode);
				ParseExpression(sc, out, thisNode->term[0]);
				sc.MustGetToken(')');
			}
			else if(sc.CheckToken(TK_IntConst))
				thisNode->value = sc.number;
			else if(sc.CheckToken(TK_FloatConst))
				thisNode->value = static_cast<int>(sc.decimal*65536);
			else if(sc.CheckToken(TK_StringConst)) // TODO: String table lookups.
				thisNode->value = 0;
			else
				sc.ScriptMessage(Scanner::ERROR, "Expected expression term.");
			awaitingTerm = false;
		}
		else
		{
			// Go through the operators list until we either hit the end or an
			// operator that has too high of a priority (what I'm calling density)
			for(unsigned char i = 1;operators[i].token != '\0' && operators[i].density <= initialLevel;i++)
			{
				if(sc.CheckToken(operators[i].token))
				{
					if(operators[i].density <= opLevel)
					{
						opLevel = operators[i].density;
						thisNode->op = &operators[i];
						thisNode = thisNode->term[1] = new ExpressionNode(thisNode);
						awaitingTerm = true;
						break;
					}
					else
					{
						// We need to relink our tree to fit the new node.
						ExpressionNode *newRoot = new ExpressionNode(root->parent);
						if(root->parent != NULL)
						{
							// Figure out if we were on the left or right side.
							root->parent->term[root->parent->term[1] == root ? 1 : 0] = newRoot;
						}
						root->parent = newRoot;
						newRoot->term[0] = root;
						newRoot->term[1] = new ExpressionNode(newRoot);
						newRoot->op = &operators[i];
						ParseExpression(sc, out, newRoot->term[1], operators[i].density);
						root = newRoot;
					}
				}
			}

			// Are we done with the recursion?
			if(!awaitingTerm)
				break;
		}
	}
	while(true);

	return root;
}
