#pragma once

#include "Containers/Array.h"
#include "Containers/UnrealString.h"
#include "Misc/Optional.h"

namespace AngelscriptTest
{
struct ANGELSCRIPTTESTCODE_API FAngelscriptTestFileMeta
{
	FString Version;
	FString Tag;
	FString Summary;
	TArray<FString> Topics;
};

struct ANGELSCRIPTTESTCODE_API FAngelscriptTestExpectation
{
	FString Target;
	FString ExpectedValue;
	bool bIsProperty = false;
	bool bExpectOk = false;
	bool bExpectThrow = false;
};

struct ANGELSCRIPTTESTCODE_API FAngelscriptTestVersionMeta
{
	FString Tag;
	TOptional<FString> Parent;
	FString Summary;
	TArray<FString> Topics;
	TArray<FAngelscriptTestExpectation> Expectations;
};

struct ANGELSCRIPTTESTCODE_API FAngelscriptTestError
{
	FString Code;
	FString Message;
	FString OwnerModule;
	FString FileTag;
	FString VersionTag;
	FString SourcePath;
	int32 SourceLine = 0;
	int32 ByteOffset = INDEX_NONE;
};

class ANGELSCRIPTTESTCODE_API FAngelscriptTestStatus
{
public:
	static FAngelscriptTestStatus Success();
	static FAngelscriptTestStatus Failure(FAngelscriptTestError Error);
	static FAngelscriptTestStatus Failure(TArray<FAngelscriptTestError> Errors);

	[[nodiscard]] bool IsSuccess() const;
	const TArray<FAngelscriptTestError>& GetErrors() const &;
	const TArray<FAngelscriptTestError>& GetErrors() const && = delete;

private:
	explicit FAngelscriptTestStatus(TArray<FAngelscriptTestError> Errors);

	TArray<FAngelscriptTestError> Errors;
};
}
