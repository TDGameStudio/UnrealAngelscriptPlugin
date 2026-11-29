#include "TestHarness.h"
#include "NativeSourceExecutionTestSupport.h"

namespace VMSourceModuloOverloadsTestHelpers
{
void CheckInt(const FString& Source, int32 Expected, int32 Argument = 0)
{
	FSourceExecutionInput Input(Source);
	asCBuilder Builder(Input.Sources, Input.Options);
	const bool bBuilt = Builder.RunThrough();
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(bBuilt); }
	FSessionEmission Emitted = EmitFromSession(Builder);
	CHECK(Emitted.Status == asEByteCodeImageStatus::Succeeded);
	asCScriptFunction* Run = FindSourceFunction(Builder, "Run");
	REQUIRE(Run != nullptr);
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	asIScriptContext* Context = Engine.Ptr->CreateContext();
	CHECK(Context->Prepare(Run) == 0);
	if (Run->GetParamCount() > 0) CHECK(Context->SetArgDWord(0, Argument) == 0);
	const int32 Status = Context->Execute();
	const int32 Result = static_cast<int32>(Context->GetReturnDWord());
	Context->Release();
	Snapshot->Release();
	CHECK(Status == asEXECUTION_FINISHED);
	CHECK(Result == Expected);
}


TEST_CASE("AngelscriptCore.SourceExecution.VMSourceModuloOverloads.SourceRemainderCallsTheAuthoredMember", "[SourceExecution][VMSourceModuloOverloads]")
{
 CheckInt(TEXT("struct Item { int Key; int opMod(int Divisor) const { return Key%Divisor; } } int Run() { Item Value; Value.Key=17; return Value%5; }"),2);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceModuloOverloads.WideArgumentsAndReturnsRetainTheirWidth", "[SourceExecution][VMSourceModuloOverloads]")
{
 CheckInt(TEXT("struct Item { int64 Key; int64 opMod(int64 Divisor) const { return Key%Divisor; } } int Run() { Item Value; Value.Key=4294967303; return int(Value%int64(4294967296)); }"),7);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceModuloOverloads.CompoundRemainderResultIsTheMutableReceiver", "[SourceExecution][VMSourceModuloOverloads]")
{
 CheckInt(TEXT("struct Item { int Key; int Calls; Item& opModAssign(int Divisor) { Key%=Divisor; Calls+=1; return this; } } void Add(Item&inout Value) { Value.Key+=10; } int Run() { Item Value; Value.Key=17; Value.Calls=0; Add(Value%=5); return Value.Key*10+Value.Calls; }"),121);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceModuloOverloads.CompoundReceiverIsEvaluatedExactlyOnce", "[SourceExecution][VMSourceModuloOverloads]")
{
 CheckInt(TEXT("struct Item { int Key; Item& opModAssign(int Divisor) { Key%=Divisor; return this; } } struct Box { Item Inner; int Calls; Item& Touch() { Calls+=1; return Inner; } } int Run() { Box Value; Value.Inner.Key=17; Value.Calls=0; Value.Touch()%=5; return Value.Inner.Key*10+Value.Calls; }"),21);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceModuloOverloads.SourceValueReturnsKeepBothOperandsIndependent", "[SourceExecution][VMSourceModuloOverloads]")
{
 CheckInt(TEXT("struct Item { int Key; Item opMod(const Item& Other) const { Item Result; Result.Key=Key%Other.Key; return Result; } } int Run() { Item Left; Item Right; Left.Key=17; Right.Key=5; Item Result=Left%Right; Result.Key+=10; return Left.Key*100+Right.Key*10+Result.Key; }"),1762);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceModuloOverloads.ConstAndTemporaryCompoundReceiversStayRejected", "[SourceExecution][VMSourceModuloOverloads]")
{
    for(const TCHAR* Source : {
        TEXT("struct Item { int Key; Item& opModAssign(int Divisor) { Key%=Divisor; return this; } } int Run(const Item& Value) { Value%=5; return 0; }"),
        TEXT("struct Item { int Key; Item& opModAssign(int Divisor) { Key%=Divisor; return this; } } Item Make() { Item Value; Value.Key=17; return Value; } int Run() { Make()%=5; return 0; }")})
    {
        FSourceExecutionInput Input(Source);
        asCBuilder Builder(Input.Sources,Input.Options);
        CHECK_FALSE(Builder.RunThrough());
        CHECK(DescribeBuilderFailure(Builder).Contains(TEXT("assignment-requires-modifiable-lvalue")));
    }
}
}

