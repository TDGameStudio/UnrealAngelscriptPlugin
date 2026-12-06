#include "Core/AngelscriptEditorCodeModeHook.h"

#include "Core/AngelscriptApiSearch.h"
#include "Core/AngelscriptBinds.h"
#include "Core/AngelscriptEngine.h"
#include "HAL/IConsoleManager.h"
#include "ScopedTransaction.h"

namespace AngelscriptEditorCodeModeHook_Private
{
	class FEditorTransactionScopeGuard final : public IAngelscriptCodeModeScopeGuard
	{
	public:
		explicit FEditorTransactionScopeGuard(const FText& Description)
			: Transaction(Description)
		{
		}

	private:
		FScopedTransaction Transaction;
	};

	static void ExecuteCodeModeEvalCommand(const TArray<FString>& Args, FOutputDevice& OutputDevice)
	{
		if (Args.IsEmpty())
		{
			OutputDevice.Logf(TEXT("Usage: as.CodeMode.Eval <statements>"));
			return;
		}
		FAngelscriptEngine* Engine = FAngelscriptEngine::TryGetCurrentEngine();
		if (Engine == nullptr && FAngelscriptEngine::IsInitialized())
		{
			Engine = &FAngelscriptEngine::Get();
		}
		if (Engine == nullptr)
		{
			OutputDevice.Logf(TEXT("as.CodeMode.Eval failed: Angelscript engine is not initialized."));
			return;
		}
		const FString Joined = FString::Join(Args, TEXT(" "));
		FAngelscriptSnippetRequest Req = FAngelscriptSnippetRequest::ForCodeMode(Joined);
		const FAngelscriptSnippetResult Res = FAngelscriptSnippetRunner::Execute(*Engine, Req);
		OutputDevice.Logf(TEXT("CodeMode Eval %s: %s"),
			Res.bSucceeded ? TEXT("OK") : TEXT("FAILED"),
			Res.bSucceeded ? *Res.ResultPayload : *Res.ErrorMessage);
	}

	static void ExecuteCodeModeSearchCommand(const TArray<FString>& Args, FOutputDevice& OutputDevice)
	{
		FAngelscriptEngine* Engine = FAngelscriptEngine::TryGetCurrentEngine();
		if (Engine == nullptr && FAngelscriptEngine::IsInitialized())
		{
			Engine = &FAngelscriptEngine::Get();
		}
		if (Engine == nullptr)
		{
			OutputDevice.Logf(TEXT("as.CodeMode.Search failed: Angelscript engine is not initialized."));
			return;
		}
		FAngelscriptApiSearchRequest Req;
		if (!Args.IsEmpty())
		{
			Req.Query = Args[0];
		}
		if (Args.Num() >= 2)
		{
			Req.OwnerType = Args[1];
		}
		const FAngelscriptApiSearchResult Res = FAngelscriptApiSearch::Search(*Engine, Req);
		OutputDevice.Logf(TEXT("%s"), *FAngelscriptApiSearch::FormatResultText(Res));
	}

#if !UE_BUILD_SHIPPING
	static FAutoConsoleCommand GCodeModeEvalCmd(
		TEXT("as.CodeMode.Eval"),
		TEXT("Evaluate an AngelScript Code Mode statement snippet. Usage: as.CodeMode.Eval <code>"),
		FConsoleCommandWithArgsAndOutputDeviceDelegate::CreateStatic(&ExecuteCodeModeEvalCommand));

	static FAutoConsoleCommand GCodeModeSearchCmd(
		TEXT("as.CodeMode.Search"),
		TEXT("Search bound AngelScript APIs. Usage: as.CodeMode.Search <query> [ownerType]"),
		FConsoleCommandWithArgsAndOutputDeviceDelegate::CreateStatic(&ExecuteCodeModeSearchCommand));
#endif
}

void FAngelscriptEditorCodeModeHook::Register()
{
	FAngelscriptSnippetRunner::RegisterExecutionHook(this);
}

void FAngelscriptEditorCodeModeHook::Unregister()
{
	FAngelscriptSnippetRunner::UnregisterExecutionHook(this);
}

TUniquePtr<IAngelscriptCodeModeScopeGuard> FAngelscriptEditorCodeModeHook::BeginExecution(
	const FAngelscriptSnippetRequest& Request,
	UWorld* ResolvedWorld)
{
	if (Request.AccessMode != EAngelscriptCodeModeAccess::Mutate)
	{
		return nullptr;
	}
	const FString Desc = Request.TransactionDescription.IsEmpty()
		? TEXT("AngelScript Code Mode Execution")
		: Request.TransactionDescription;
	return MakeUnique<AngelscriptEditorCodeModeHook_Private::FEditorTransactionScopeGuard>(FText::FromString(Desc));
}
