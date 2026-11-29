#include "TestHarness.h"
#include "NativeSourceExecutionTestSupport.h"
#include "Definitions/NativeDetachedDefinitionTestSupport.h"
#include "as_scriptfunction.h"
#include "frontend/AST/as_ast_cast.h"
#include "frontend/Compile/as_compilation_session.h"
#include "frontend/AST/as_decl.h"
#include "frontend/AST/as_stmt.h"
#include "frontend/AST/as_type_context.h"


namespace VMSourceAdmissionPrivate
{
	asCScriptFunction* RequireFunction(asCBuilder& Builder, const char* Name)
	{
		return FindSourceFunction(Builder, Name);
	}

	TArray<int> CopyParameterOffsets(const asCScriptFunction& Function)
	{
		TArray<int> Offsets;
		for (asUINT Index = 0; Index < Function.parameterOffsets.GetLength(); ++Index)
		{
			Offsets.Add(Function.parameterOffsets[Index]);
		}
		return Offsets;
	}
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceAdmission.NullSessionOrDefinitionsReturnInvalidInput", "[SourceExecution][VMSourceAdmission]")
{
	asSByteCodeEmissionOptions Options;
	FSessionEmission NullSession = EmitSessionImage(
		nullptr, static_cast<const asCDefinitions*>(nullptr), Options);
	CHECK(NullSession.EmissionStatus == asEByteCodeEmissionStatus::InvalidInput);
	CHECK(NullSession.Image.Get() == nullptr);

	FSourceExecutionInput Input(TEXT("int Run() { return 42; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	CHECK(Builder.RunThrough());
	FSessionEmission NullDefs = EmitSessionImage(
		Builder.GetCompilationSession(), static_cast<const asCDefinitions*>(nullptr), Options);
	CHECK(NullDefs.EmissionStatus == asEByteCodeEmissionStatus::InvalidInput);
	CHECK(NullDefs.Image.Get() == nullptr);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceAdmission.UnverifiedSessionReturnsNotReady", "[SourceExecution][VMSourceAdmission]")
{
	FSourceExecutionInput Input(TEXT("int Run() { return 42; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	CHECK(Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::DeclarationsResolved));
	const asCCompilationSession* Session = Builder.GetCompilationSession();
	REQUIRE(Session != nullptr);
	CHECK_FALSE(Session->IsASTVerified());
	FSessionEmission Emitted = EmitSessionImage(Session, Builder.GetDefinitions(), asSByteCodeEmissionOptions());
	CHECK(Emitted.EmissionStatus == asEByteCodeEmissionStatus::NotReady);
	CHECK(Emitted.Image.Get() == nullptr);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceAdmission.BodiesOnlySessionReturnsNotReady", "[SourceExecution][VMSourceAdmission]")
{
	FSourceExecutionInput Input(TEXT("int Run() { return 42; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	CHECK(Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed));
	const asCCompilationSession* Session = Builder.GetCompilationSession();
	REQUIRE(Session != nullptr);
	CHECK(Session->AreBodiesAnalyzed());
	CHECK_FALSE(Session->IsASTVerified());
	FSessionEmission Emitted = EmitFromSession(Builder);
	CHECK(Emitted.EmissionStatus == asEByteCodeEmissionStatus::NotReady);
	CHECK(Emitted.Image.Get() == nullptr);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceAdmission.RecoverySessionReturnsInvalidInput", "[SourceExecution][VMSourceAdmission]")
{
	FSourceExecutionInput Input(TEXT("asset Old of Payload { Values = { 1, { 2 } }; } int Run() { return 1; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	CHECK_FALSE(Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::DeclarationsCollected));
	const asCCompilationSession* Session = Builder.GetCompilationSession();
	REQUIRE(Session != nullptr);
	REQUIRE(Session->GetTranslationUnit() != nullptr);
	bool bRecovery = Session->HasRecoveryNodes();
	for (AS_NAMESPACE_QUALIFIER asCDecl* Decl : Session->GetTranslationUnit()->GetDecls())
	{
		if (AS_NAMESPACE_QUALIFIER isa<AS_NAMESPACE_QUALIFIER asCRecoveryDecl>(Decl))
		{
			bRecovery = true;
			break;
		}
	}
	CHECK(bRecovery);
	FSessionEmission Emitted = EmitSessionImage(Session, Builder.GetDefinitions(), asSByteCodeEmissionOptions());
	CHECK(Emitted.EmissionStatus == asEByteCodeEmissionStatus::InvalidInput);
	CHECK(Emitted.Image.Get() == nullptr);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceAdmission.UnfrozenDefinitionsReturnNotReady", "[SourceExecution][VMSourceAdmission]")
{
	FSourceExecutionInput Input(TEXT("int Run() { return 42; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	CHECK(Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::DefinitionsBuilt));
	REQUIRE(Builder.GetDefinitions() != nullptr);
	CHECK_FALSE(Builder.GetDefinitions()->IsFrozen());
	const asCCompilationSession* Session = Builder.GetCompilationSession();
	CHECK(Session->IsASTVerified());
	FSessionEmission Emitted = EmitFromSession(Builder);
	CHECK(Emitted.EmissionStatus == asEByteCodeEmissionStatus::NotReady);
	CHECK(Emitted.Image.Get() == nullptr);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceAdmission.ForeignEqualKeyDefinitionsReturnInvalidInput", "[SourceExecution][VMSourceAdmission]")
{
	TSharedRef<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe> TypeContext =
		MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe>();
	FSourceExecutionInput Input(TEXT("int Run() { return 42; }"), TypeContext, nullptr);
	asCBuilder Builder(Input.Sources, Input.Options);
	CHECK(Builder.RunThrough());
	asCScriptFunction* SourceRun = VMSourceAdmissionPrivate::RequireFunction(Builder, "Run");
	REQUIRE(SourceRun != nullptr);
	const asSStableKey ExpectedKey = SourceRun->GetStableKey();

	FDetachedDefinitionFixture Foreign;
	Foreign.Context = TypeContext;
	Foreign.Scope = TEXT("vm-source");
	asCScriptFunction* ForeignRun = Foreign.DefineFunction(
		TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Foreign.Set->Primitive(ttInt), {});
	REQUIRE(ForeignRun != nullptr);
	CHECK(ExpectedKey == ForeignRun->GetStableKey());
	CHECK(Foreign.FinalizeAndFreeze());

	FSessionEmission Emitted = EmitSessionImage(
		Builder.GetCompilationSession(), Foreign.Set.Get(), asSByteCodeEmissionOptions());
	CHECK(Emitted.EmissionStatus == asEByteCodeEmissionStatus::InvalidInput);
	CHECK(Emitted.Image.Get() == nullptr);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceAdmission.UnsupportedTargetReturnsUnsupportedLowering", "[SourceExecution][VMSourceAdmission]")
{
	FSourceExecutionInput Input(TEXT("int Run() { return 42; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	CHECK(Builder.RunThrough());
	asSByteCodeEmissionOptions Options;
	Options.PointerByteSize = 4;
	FSessionEmission Emitted = EmitFromSession(Builder, Options);
	CHECK(Emitted.EmissionStatus == asEByteCodeEmissionStatus::UnsupportedLowering);
	CHECK(Emitted.Image.Get() == nullptr);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceAdmission.ResourceBudgetReturnsResourceLimit", "[SourceExecution][VMSourceAdmission]")
{
	FSourceExecutionInput Input(TEXT("int Run() { return 42; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	CHECK(Builder.RunThrough());
	asSByteCodeEmissionOptions Options;
	Options.MaxFrameDWords = 1;
	FSessionEmission Emitted = EmitFromSession(Builder, Options);
	CHECK(Emitted.EmissionStatus == asEByteCodeEmissionStatus::ResourceLimit);
	CHECK(Emitted.Image.Get() == nullptr);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceAdmission.VerifiedSupportedBodySucceedsEngineFree", "[SourceExecution][VMSourceAdmission]")
{
	FSourceExecutionInput Input(TEXT("int Run() { return 42; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	CHECK(Builder.RunThrough());
	asCScriptFunction* Function = VMSourceAdmissionPrivate::RequireFunction(Builder, "Run");
	REQUIRE(Function != nullptr);
	CHECK(Function->GetEngine() == nullptr);
	FSessionEmission Emitted = EmitFromSession(Builder);
	CHECK(Emitted.EmissionStatus == asEByteCodeEmissionStatus::Succeeded);
	CHECK(Emitted.Status == asEByteCodeImageStatus::Succeeded);
	REQUIRE(Emitted.Image.Get() != nullptr);
	CHECK(Function->GetEngine() == nullptr);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceAdmission.UnsupportedBodyPublishesNoPartialImage", "[SourceExecution][VMSourceAdmission]")
{
	FSourceExecutionInput Input(TEXT(
		"int Good() { return 1; } "
		"class Range { int opForBegin() const; bool opForEnd(int Iterator) const; "
		"void opForNext(int Iterator) const; int opForValue(int Iterator) const; } "
		"int Bad(Range Values) { int Sum = 0; foreach (auto Value : Values) { Sum += Value; } return Sum; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough(asEBuilderStage::DefinitionsFrozen)); }
	FSessionEmission Emitted = EmitFromSession(Builder);
	CHECK(Emitted.EmissionStatus == asEByteCodeEmissionStatus::UnsupportedLowering);
	CHECK(Emitted.Image.Get() == nullptr);
	CHECK(Emitted.Failure.NodeKind == static_cast<uint16>(AS_NAMESPACE_QUALIFIER asEStmtKind::Foreach));
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceAdmission.DiagnosticsSurviveProducerDestruction", "[SourceExecution][VMSourceAdmission]")
{
	FSessionEmission Emitted;
	asSStableKey FunctionKey;
	{
		FSourceExecutionInput Input(TEXT("int Run() { return 42; }"));
		asCBuilder Builder(Input.Sources, Input.Options);
		CHECK(Builder.RunThrough());
		asCScriptFunction* Function = VMSourceAdmissionPrivate::RequireFunction(Builder, "Run");
		REQUIRE(Function != nullptr);
		FunctionKey = Function->GetStableKey();
		asSByteCodeEmissionOptions Options;
		Options.MaxFrameDWords = 1;
		Emitted = EmitFromSession(Builder, Options);
	}
	CHECK(Emitted.EmissionStatus == asEByteCodeEmissionStatus::ResourceLimit);
	CHECK(Emitted.Image.Get() == nullptr);
	CHECK(Emitted.Failure.FunctionKey == FunctionKey);
	CHECK(Emitted.Failure.Diagnostics.Num() > 0);
	CHECK(Emitted.Failure.StableFragmentKey.Len() > 0);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceAdmission.AdapterDoesNotMutateFrozenParameterOffsets", "[SourceExecution][VMSourceAdmission]")
{
	FSourceExecutionInput Input(TEXT("int Add(int a, int b) { return a+b; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	CHECK(Builder.RunThrough());
	asCScriptFunction* Function = VMSourceAdmissionPrivate::RequireFunction(Builder, "Add");
	REQUIRE(Function != nullptr);
	const TArray<int> Before = VMSourceAdmissionPrivate::CopyParameterOffsets(*Function);
	FSessionEmission Emitted = EmitFromSession(Builder);
	CHECK(Emitted.EmissionStatus == asEByteCodeEmissionStatus::Succeeded);
	REQUIRE(Emitted.Image.Get() != nullptr);
	const TArray<int> After = VMSourceAdmissionPrivate::CopyParameterOffsets(*Function);
	CHECK(After.Num() == Before.Num());
	for (int32 Index = 0; Index < Before.Num(); ++Index)
	{
		CHECK(After[Index] == Before[Index]);
	}
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceAdmission.ValidEmissionLinksThroughAtomicPublish", "[SourceExecution][VMSourceAdmission]")
{
	FSourceExecutionInput Input(TEXT("int Run() { return 42; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	CHECK(Builder.RunThrough());
	asCScriptFunction* Function = VMSourceAdmissionPrivate::RequireFunction(Builder, "Run");
	REQUIRE(Function != nullptr);
	FSessionEmission Emitted = EmitFromSession(Builder);
	CHECK(Emitted.EmissionStatus == asEByteCodeEmissionStatus::Succeeded);
	REQUIRE(Emitted.Image.Get() != nullptr);
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	asIScriptContext* Context = Engine.Ptr->CreateContext();
	CHECK(Context->Prepare(Function) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == 42);
	Context->Release();
	Snapshot->Release();
}

