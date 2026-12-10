#pragma once

#include "Framework/Source/AngelscriptTestCodeBuildResult.h"
#include "Framework/Source/AngelscriptTestSourceResult.h"
#include "Framework/Source/AngelscriptTestSourceTypes.h"

#include "Templates/UniquePtr.h"

namespace AngelscriptTest
{
class FAngelscriptTestCodeRegistration;
class FAngelscriptTestCodeRegistry;
struct FAngelscriptTestCodeDatabaseTestAccess;
struct FAngelscriptTestCodeRegistrationTestAccess;

struct FAngelscriptTestCaseQuery
{
	TArray<FString> RequiredTopics;
	TArray<FString> AnyTopics;
	TArray<FString> ExcludedTopics;
	FString FileTagPrefix;
};

class ANGELSCRIPTTESTCODE_API FAngelscriptTestCode
{
public:
	~FAngelscriptTestCode();
	FAngelscriptTestCode(const FAngelscriptTestCode&) = delete;
	FAngelscriptTestCode& operator=(const FAngelscriptTestCode&) = delete;

	static FAngelscriptTestCode& GetInstance();
	static FString ResolveTestCodeRootDir();
	FAngelscriptTestStatus ActivateRegistrations();

	FAngelscriptTestSourceResult Get(FStringView FileTag, FStringView VersionTag) const;
	FAngelscriptTestStatus FindCases(
		FStringView FileTag,
		TConstArrayView<FString> RequiredVersionTopics,
		TArray<FAngelscriptTestSourceCase>& OutCases) const;
	FAngelscriptTestStatus FindFiles(
		TConstArrayView<FString> RequiredFileTopics,
		TArray<FAngelscriptTestFileMeta>& OutFiles) const;
	FAngelscriptTestStatus QueryCases(
		const FAngelscriptTestCaseQuery& Query,
		TArray<FAngelscriptTestSourceCase>& OutCases) const;
	FAngelscriptTestStatus QueryCasesByExpression(
		FStringView Expression,
		TArray<FAngelscriptTestSourceCase>& OutCases,
		FStringView FileTagPrefix = FStringView()) const;
	FAngelscriptTestStatus GetReloadChain(
		FStringView FileTag,
		FStringView LeafVersionTag,
		TArray<FAngelscriptTestSourceCase>& OutChain) const;

	[[nodiscard]] bool IsActivated() const;
	TArray<FAngelscriptTestError> GetRegistrationErrors() const;

private:
	struct FAdmissionBatch
	{
		FString OwnerModule;
		FString SourceFile;
		int32 SourceLine = 0;
		TArray<FAngelscriptTestCodeBuildResult> Files;
		TArray<FAngelscriptTestError> Errors;
	};

	FAngelscriptTestCode();
	FAngelscriptTestStatus ActivateRegistrations(FAngelscriptTestCodeRegistry& Registry, bool bLoadDiskSources = false);
	FAngelscriptTestStatus AdmitDetachedBatches(TArray<FAdmissionBatch> Batches);
	void RetainRegistrationError(FAngelscriptTestError Error);

	struct FData;
	TUniquePtr<FData> Data;

	friend class FAngelscriptTestCodeRegistration;
	friend class FAngelscriptTestCodeRegistry;
	friend struct FAngelscriptTestCodeDatabaseTestAccess;
	friend struct FAngelscriptTestCodeRegistrationTestAccess;
};
}
