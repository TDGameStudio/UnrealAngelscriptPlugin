#pragma once

#include "Commandlets/Commandlet.h"
#include "AngelscriptCodeModeCommandlet.generated.h"

/**
 * Direct Editor commandlet entrypoint for AngelScript Code Mode batch execution
 * Usage: UnrealEditor-Cmd.exe <Project>.uproject -run=AngelscriptCodeMode -as-force-preprocess-editor-code -Script=<path> [-LibRoot=<dir>] [-InputJson=<json>|-InputJsonFile=<path>] [-OutputJson=<path>] [-ArtifactDir=<dir>] [-Mutate]
 */
UCLASS()
class ANGELSCRIPTEDITOR_API UAngelscriptCodeModeCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	UAngelscriptCodeModeCommandlet();

	virtual int32 Main(const FString& Params) override;
};
