#pragma once

#include "as_config.h"
#include "frontend/Basic/as_diagnostics.h"

struct FAngelscriptModuleDesc;

BEGIN_AS_NAMESPACE

class ANGELSCRIPTCORE_API asCDefinitionCompileOutput
{
public:
	asCDefinitionCompileOutput() = default;
	~asCDefinitionCompileOutput();
	asCDefinitionCompileOutput(asCDefinitionCompileOutput&& Other) noexcept;
	asCDefinitionCompileOutput& operator=(asCDefinitionCompileOutput&& Other) noexcept;
	asCDefinitionCompileOutput(const asCDefinitionCompileOutput&) = delete;
	asCDefinitionCompileOutput& operator=(const asCDefinitionCompileOutput&) = delete;

	TConstArrayView<TSharedRef<FAngelscriptModuleDesc>> GetModules() const
	{
		return MakeArrayView(ModulesData, ModulesNum);
	}

	template <typename TModuleDesc = FAngelscriptModuleDesc>
	void ReplaceModules(TArray<TSharedRef<TModuleDesc>> InModules)
	{
		TSharedRef<TArray<TSharedRef<TModuleDesc>>> Holder =
			MakeShared<TArray<TSharedRef<TModuleDesc>>>(MoveTemp(InModules));
		ModulesData = Holder->GetData();
		ModulesNum = Holder->Num();
		ModulesOwner = Holder;
	}

private:
	TSharedPtr<void> ModulesOwner;
	const TSharedRef<FAngelscriptModuleDesc>* ModulesData = nullptr;
	int32 ModulesNum = 0;
};

// Diagnostics plus ClassGen descriptors. Does not own TypeInfo or bytecode.
class ANGELSCRIPTCORE_API asCCompileOutput
{
public:
	TConstArrayView<asSDiagnosticRecord> GetDiagnostics() const { return MakeArrayView(Diagnostics); }
	TSharedRef<const asCDiagnosticResult, ESPMode::ThreadSafe> GetDiagnosticResult() const
	{
		return DiagnosticResult.IsValid()
			? DiagnosticResult.ToSharedRef()
			: MakeShared<asCDiagnosticResult, ESPMode::ThreadSafe>();
	}
	const asCDefinitionCompileOutput& GetDefinitionOutput() const { return DefinitionOutput; }
	asCDefinitionCompileOutput& GetDefinitionOutput() { return DefinitionOutput; }
	void ReplaceDiagnosticResult(TSharedRef<const asCDiagnosticResult, ESPMode::ThreadSafe> Result)
	{
		DiagnosticResult = Result;
		Diagnostics.Reset();
		for (const asSDiagnosticGroup& Group : Result->GetVisibleGroups())
		{
			Diagnostics.Add(Group.Primary);
		}
	}
	void ReplaceDiagnostics(TArray<asSDiagnosticRecord> InDiagnostics) { Diagnostics = MoveTemp(InDiagnostics); }

private:
	TSharedPtr<const asCDiagnosticResult, ESPMode::ThreadSafe> DiagnosticResult;
	TArray<asSDiagnosticRecord> Diagnostics;
	asCDefinitionCompileOutput DefinitionOutput;
};

END_AS_NAMESPACE
