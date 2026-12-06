#pragma once

#include "CoreMinimal.h"
#include "Core/AngelscriptSnippet.h"

class FAngelscriptEditorCodeModeHook final : public IAngelscriptCodeModeExecutionHook
{
public:
	void Register();
	void Unregister();

	virtual TUniquePtr<IAngelscriptCodeModeScopeGuard> BeginExecution(
		const FAngelscriptSnippetRequest& Request,
		UWorld* ResolvedWorld) override;
};
