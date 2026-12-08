#include "as_compile_output.h"

BEGIN_AS_NAMESPACE

asCDefinitionCompileOutput::~asCDefinitionCompileOutput() = default;

asCDefinitionCompileOutput::asCDefinitionCompileOutput(asCDefinitionCompileOutput&& Other) noexcept
	: ModulesOwner(MoveTemp(Other.ModulesOwner))
	, ModulesData(Other.ModulesData)
	, ModulesNum(Other.ModulesNum)
{
	Other.ModulesData = nullptr;
	Other.ModulesNum = 0;
}

asCDefinitionCompileOutput& asCDefinitionCompileOutput::operator=(asCDefinitionCompileOutput&& Other) noexcept
{
	if (this != &Other)
	{
		ModulesOwner = MoveTemp(Other.ModulesOwner);
		ModulesData = Other.ModulesData;
		ModulesNum = Other.ModulesNum;
		Other.ModulesData = nullptr;
		Other.ModulesNum = 0;
	}
	return *this;
}

END_AS_NAMESPACE
