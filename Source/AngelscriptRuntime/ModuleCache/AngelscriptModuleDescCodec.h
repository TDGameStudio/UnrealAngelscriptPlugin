#pragma once

#include "CoreMinimal.h"
#include "Core/AngelscriptDescriptors.h"

namespace UE::Angelscript::ModuleCache
{
	class ANGELSCRIPTRUNTIME_API FModuleDescCodec
	{
	public:
		static constexpr uint16 CurrentVersion = 3;

		static bool Encode(const FAngelscriptModuleDesc& Desc, TArray<uint8>& OutBytes);
		static bool Decode(TConstArrayView<uint8> Bytes, TSharedPtr<FAngelscriptModuleDesc>& OutDesc);
	};
}
