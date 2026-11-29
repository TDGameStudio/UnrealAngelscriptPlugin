#pragma once

#include "Framework/Source/AngelscriptTestCodeBuildResult.h"

#include "Containers/ArrayView.h"
#include "Containers/UnrealString.h"

namespace AngelscriptTest
{
class ANGELSCRIPTTESTCORE_API FAngelscriptTestSourceParser
{
public:
	static FAngelscriptTestCodeBuildResult Parse(
		FStringView FileTag,
		TConstArrayView<uint8> Bytes);
};
}
