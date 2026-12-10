#include "BindTestHarness.h"
#include "Core/AngelscriptBindsInternal.h"
#include "NativeEngine/SourceExecution/NativeSourceExecutionTestSupport.h"
#include "frontend/AST/as_ast_codec.h"
#include "frontend/AST/as_ast_projection.h"
#include "Misc/Guid.h"
#if WITH_ANGELSCRIPT_TESTS
namespace
{
	struct FNativeArrayForeachFixture
	{
		UE::Angelscript::Private::FAngelscriptBindCollection Collection;
		asCDefinitionGraphLease Host;
		TUniquePtr<FSourceExecutionInput> Input;
		TUniquePtr<asCBuilder> Builder;
		FNativeEngineOwner Engine;
		asCDefinitions* Definitions = nullptr;
		asCExecutableSnapshot* Snapshot = nullptr;
		FString Error;
		~FNativeArrayForeachFixture()
		{
			if (Engine.Ptr) { Engine.Ptr->ShutDownAndRelease(); Engine.Ptr = nullptr; }
			if (Snapshot) Snapshot->Release();
		}
		bool Start(const FString& Source, bool bSerialize = false)
		{
			for (const FName Name : {FName(TEXT("TArray.Declaration")), FName(TEXT("TArray.MethodSurface")),
				FName(TEXT("TMap.Declaration")), FName(TEXT("TMap.MethodSurface")),
				FName(TEXT("TSet.Declaration")), FName(TEXT("TSet.MethodSurface"))})
			{
				bool Found = false;
				for (const FAngelscriptBindRecord& Record : FAngelscriptBind::GetRegisteredCollection().GetRecords())
					if (Record.BindName == Name) { if (!Collection.Append(Record, Error)) return false; Found = true; break; }
				if (!Found) { Error = TEXT("Missing production container binding"); return false; }
			}
			if (!Collection.Finalize(Error) || !Collection.ExecuteToHost(Error)) return false;
			Host = Collection.RetainHostGraph();
			auto Types = ConstCastSharedPtr<asCTypeContext>(Host->GetIdentityContext());
			Input = MakeUnique<FSourceExecutionInput>(Source, Types, Host.Get());
			Input->Options.StableScope = TEXT("native-array-foreach-") + FGuid::NewGuid().ToString(EGuidFormats::Digits);
			Builder = MakeUnique<asCBuilder>(Input->Sources, Input->Options);
			if (!Builder->RunThrough())
			{
				for (uint8 Stage = 0; Stage <= uint8(asEBuilderStage::ByteCodeEmitted); ++Stage)
					if (const auto* Result = Builder->GetStageResult(asEBuilderStage(Stage)); Result && !Result->Succeeded)
						Error += FString::Printf(TEXT("stage=%d %s\n"), int(Stage), *Result->Error);
				return false;
			}
			Definitions = Builder->GetDefinitions();
            if (bSerialize)
            {
                const auto* Session = Builder->GetCompilationSession(); asCASTProjection Projection, Decoded; FString Why;
                if (!asCASTProjection::Build(Session->GetASTContext(), Session->GetTranslationUnit(), Projection, Why)) { Error = Why; return false; }
                if (!Projection.ValidateIdentities(Types->GetIdentityRegistry(), Why)) { Error = TEXT("Foreach source AST identities: ") + Why; return false; }
                TArray<uint8> Bytes;
                const auto Encoded = asCASTCodec::Encode(Projection, Bytes);
                if (Encoded != asEASTCodecStatus::Succeeded) { Error = FString::Printf(TEXT("Foreach AST encode=%d"), int32(Encoded)); return false; }
                const auto DecodedStatus = asCASTCodec::Decode(Bytes, Decoded);
                if (DecodedStatus != asEASTCodecStatus::Succeeded) { Error = FString::Printf(TEXT("Foreach AST decode=%d"), int32(DecodedStatus)); return false; }
                if (!Projection.Equals(Decoded)) { Error = TEXT("Foreach decoded AST differs"); return false; }
                if (!Decoded.ValidateIdentities(Types->GetIdentityRegistry(), Why)) { Error = TEXT("Foreach AST identities: ") + Why; return false; }
            }
			auto Emitted = EmitFromSession(*Builder);
			if (!Emitted.Image) { Error = TEXT("No emitted container image"); return false; }
            if (bSerialize)
            {
                TArray<uint8> Bytes; TUniquePtr<asCByteCodeImage> Decoded;
                if (asCByteCodeImageCodec::Encode(*Emitted.Image, Bytes) != asEByteCodeImageStatus::Succeeded
                    || asCByteCodeImageCodec::Decode(Bytes, Decoded) != asEByteCodeImageStatus::Succeeded) { Error = TEXT("Foreach bytecode round-trip"); return false; }
                Emitted.Image = MoveTemp(Decoded);
            }
			if (Engine.Ptr->InjectDefinitions(*Host) != asERegistrationResult::Succeeded
				|| RegisterCompiledDefinitions(*Engine.Ptr, *Builder) != asERegistrationResult::Succeeded)
			{ Error = TEXT("Could not register source container definitions"); return false; }
			if (asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) != asEByteCodeLinkStatus::Succeeded)
			{ Error = TEXT("Could not link source container image"); return false; }
			return Engine.Ptr->InitializeScriptGlobals(Error) == asSUCCESS;
		}
		bool Run(int32& Result)
		{
			asCScriptFunction* Function = nullptr;
			for (auto* Candidate : Definitions->GetFunctions())
				if (Candidate && Candidate->name == "Run") Function = Candidate;
			asIScriptContext* Context = Engine.Ptr->CreateContext();
			const int Prepared = Function ? Context->Prepare(Function) : -999;
			const int Executed = Prepared >= 0 ? Context->Execute() : -999;
			if (Executed == asEXECUTION_FINISHED) Result = static_cast<int32>(Context->GetReturnDWord());
			else Error = FString::Printf(TEXT("Run prepare=%d execution=%d: %s"), Prepared, Executed,
				Context->GetExceptionString() ? UTF8_TO_TCHAR(Context->GetExceptionString()) : TEXT("no exception"));
			Context->Release();
			return Executed == asEXECUTION_FINISHED;
		}
	};
}
struct FBindFixture_RuntimeNativeArrayForeachTests_NativeArrayForeach_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
    void ExpectRun(const TCHAR* Source, int32 Expected, bool bSerialize = false)
    {
        FNativeArrayForeachFixture Fixture;
        const bool Ready = Fixture.Start(Source, bSerialize);
        ASSERT_THAT(IsTrue(Ready, *Fixture.Error)); if (!Ready) return;
        int32 Result = -99; ASSERT_THAT(IsTrue(Fixture.Run(Result), *Fixture.Error)); ASSERT_THAT(AreEqual(Expected, Result));
    }
    void PrimitiveValuesIterateInOrder()
    { ExpectRun(TEXT("int Run() { TArray<int> Values; Values.Add(2); Values.Add(3); int Sum=0; for (int Value : Values) { Sum=Sum*10+Value; } return Sum; }"),23); }
    void EmptyRangeDoesNotEnterBody()
    { ExpectRun(TEXT("int Run() { TArray<int> Values; int Count=0; for (int Value : Values) { Count++; } return Count; }"),0); }
    void KeysBreakAndContinueUseTheActualIndex()
    { ExpectRun(TEXT("int Run() { TArray<int> Values; Values.Add(4); Values.Add(8); Values.Add(12); Values.Add(16); int Sum=0; int Index=0; for (int Value : Values) { int Key=Index; Index++; if(Key==0) continue; Sum += Value+Key; if(Key==2) break; } return Sum; }"),23); }
    void MutableReferencesUpdateTheOriginalArray()
    { ExpectRun(TEXT("int Run() { TArray<int> Values; Values.Add(2); Values.Add(4); for (int& Value : Values) { Value += 3; } return Values[0]+Values[1]; }"),12); }
    void ReferenceHandlesPreserveIdentityAndNull()
    { ExpectRun(TEXT("class Node { int Value=7; } int Run() { Node@ Original=Node(); TArray<Node@> Values; Values.Add(nullptr); Values.Add(Original); int Mask=0; for (Node@ Value : Values) { if(Value==nullptr) Mask|=1; else if(Value==Original) { Value.Value=11; Mask|=2; } } return Mask+Original.Value; }"),14); }
    void TemporaryRangeRunsOnceAcrossSerialization()
    { ExpectRun(TEXT("int Calls=0; TArray<int> Make() { Calls++; TArray<int> Values; Values.Add(7); Values.Add(9); return Values; } int Run() { int Sum=0; for (int Value : Make()) { Sum+=Value; } return Calls*100+Sum; }"),116,true); }
    void ConstRangeAllowsValues()
    { ExpectRun(TEXT("int Sum(const TArray<int>& Values) { int Total=0; for (int Value : Values) { Total+=Value; } return Total; } int Run() { TArray<int> Values; Values.Add(5); return Sum(Values); }"),5); }
    void ConstRangeRejectsWritableReferences()
    {
        FNativeArrayForeachFixture Fixture;
        ASSERT_THAT(IsFalse(Fixture.Start(TEXT("void Run(const TArray<int>& Values) { for (int& Value : Values) { Value=1; } }"))));
        ASSERT_THAT(IsTrue(Fixture.Error.Contains(TEXT("initializer")) || Fixture.Error.Contains(TEXT("const")) || Fixture.Error.Contains(TEXT("foreach-variable")), *Fixture.Error));
    }
};

TEST_CASE("AngelscriptBind.Bindings.NativeArrayForeach.PrimitiveValuesIterateInOrder", "[Bindings][NativeArrayForeach]")
{
	FBindFixture_RuntimeNativeArrayForeachTests_NativeArrayForeach_0 FixtureInstance;
	FixtureInstance.PrimitiveValuesIterateInOrder();
}
TEST_CASE("AngelscriptBind.Bindings.NativeArrayForeach.EmptyRangeDoesNotEnterBody", "[Bindings][NativeArrayForeach]")
{
	FBindFixture_RuntimeNativeArrayForeachTests_NativeArrayForeach_0 FixtureInstance;
	FixtureInstance.EmptyRangeDoesNotEnterBody();
}
TEST_CASE("AngelscriptBind.Bindings.NativeArrayForeach.KeysBreakAndContinueUseTheActualIndex", "[Bindings][NativeArrayForeach]")
{
	FBindFixture_RuntimeNativeArrayForeachTests_NativeArrayForeach_0 FixtureInstance;
	FixtureInstance.KeysBreakAndContinueUseTheActualIndex();
}
TEST_CASE("AngelscriptBind.Bindings.NativeArrayForeach.MutableReferencesUpdateTheOriginalArray", "[Bindings][NativeArrayForeach]")
{
	FBindFixture_RuntimeNativeArrayForeachTests_NativeArrayForeach_0 FixtureInstance;
	FixtureInstance.MutableReferencesUpdateTheOriginalArray();
}
TEST_CASE("AngelscriptBind.Bindings.NativeArrayForeach.ReferenceHandlesPreserveIdentityAndNull", "[Bindings][NativeArrayForeach]")
{
	FBindFixture_RuntimeNativeArrayForeachTests_NativeArrayForeach_0 FixtureInstance;
	FixtureInstance.ReferenceHandlesPreserveIdentityAndNull();
}
TEST_CASE("AngelscriptBind.Bindings.NativeArrayForeach.TemporaryRangeRunsOnceAcrossSerialization", "[Bindings][NativeArrayForeach]")
{
	FBindFixture_RuntimeNativeArrayForeachTests_NativeArrayForeach_0 FixtureInstance;
	FixtureInstance.TemporaryRangeRunsOnceAcrossSerialization();
}
TEST_CASE("AngelscriptBind.Bindings.NativeArrayForeach.ConstRangeAllowsValues", "[Bindings][NativeArrayForeach]")
{
	FBindFixture_RuntimeNativeArrayForeachTests_NativeArrayForeach_0 FixtureInstance;
	FixtureInstance.ConstRangeAllowsValues();
}
TEST_CASE("AngelscriptBind.Bindings.NativeArrayForeach.ConstRangeRejectsWritableReferences", "[Bindings][NativeArrayForeach]")
{
	FBindFixture_RuntimeNativeArrayForeachTests_NativeArrayForeach_0 FixtureInstance;
	FixtureInstance.ConstRangeRejectsWritableReferences();
}

#endif
