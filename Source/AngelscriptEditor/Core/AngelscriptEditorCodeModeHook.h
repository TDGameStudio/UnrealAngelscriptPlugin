#pragma once

#include "CoreMinimal.h"
#include "Core/AngelscriptSnippet.h"

struct ANGELSCRIPTEDITOR_API FAngelscriptCodeModeContextSnapshot
{
	FString LevelName;
	FString WorldName;
	int32 SelectedActorCount = 0;
	int32 DirtyPackageCount = 0;
	int32 UndoQueueLength = 0;
	bool bCanEverRender = false;
};

class ANGELSCRIPTEDITOR_API FAngelscriptEditorCodeModeHook final : public IAngelscriptCodeModeExecutionHook
{
public:
	void Register();
	void Unregister();

	virtual TUniquePtr<IAngelscriptCodeModeScopeGuard> BeginExecution(
		const FAngelscriptSnippetRequest& Request,
		UWorld* ResolvedWorld) override;

	static FAngelscriptCodeModeContextSnapshot CaptureContextSnapshot();
	static int32 CleanupTrackedFixturePackages();
};
