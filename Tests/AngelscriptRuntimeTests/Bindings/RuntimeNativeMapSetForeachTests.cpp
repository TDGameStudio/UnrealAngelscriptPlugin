#include "BindTestHarness.h"
#include "Core/AngelscriptBindsInternal.h"
#include "NativeEngine/SourceExecution/NativeSourceExecutionTestSupport.h"
#include "frontend/AST/as_ast_codec.h"
#include "frontend/AST/as_ast_projection.h"
#include "Misc/Guid.h"
#if WITH_ANGELSCRIPT_TESTS
namespace
{
	struct FNativeMapSetForeachFixture
	{
		UE::Angelscript::Private::FAngelscriptBindCollection Collection;
		asCDefinitionGraphLease Host;
		TUniquePtr<FSourceExecutionInput> Input;
		TUniquePtr<asCBuilder> Builder;
		FNativeEngineOwner Engine;
		asCDefinitions* Definitions = nullptr;
		asCExecutableSnapshot* Snapshot = nullptr;
		FString Error;
		~FNativeMapSetForeachFixture()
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
			Input->Options.StableScope = TEXT("native-map-set-foreach-") + FGuid::NewGuid().ToString(EGuidFormats::Digits);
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
struct FBindFixture_RuntimeNativeMapSetForeachTests_NativeMapSetForeach_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
    void ExpectRun(const TCHAR* Source,int32 Expected,bool bSerialize=false)
    {
        FNativeMapSetForeachFixture Fixture;
        const bool Ready=Fixture.Start(Source,bSerialize);
        ASSERT_THAT(IsTrue(Ready,*Fixture.Error)); if(!Ready)return;
        int32 Result=-99;
        ASSERT_THAT(IsTrue(Fixture.Run(Result),*Fixture.Error));
        ASSERT_THAT(AreEqual(Expected,Result));
    }
    void SetTemporaryRunsOnceAcrossSerialization()
    { ExpectRun(TEXT("int Calls=0; TSet<int> Make() { Calls++; TSet<int> Values; Values.Add(1); Values.Add(2); Values.Add(2); return Values; } int Run() { int Sum=0; for (int Value : Make()) { Sum+=Value; } return Calls*100+Sum; }"),103,true); }
    void SetSparseValuesAreVisitedExactlyOnce()
    { ExpectRun(TEXT("int Run() { TSet<int> Values; Values.Add(3); Values.Add(5); Values.Add(7); Values.Remove(5); int Count=0; int Sum=0; for (int Value : Values) { Count++; Sum+=Value; } return Count*100+Sum; }"),210); }
    void SparseMapKeysStayPairedWithValues()
    { ExpectRun(TEXT("int Run() { TMap<int,int> Values; Values.Add(1,11); Values.Add(2,22); Values.Add(3,33); Values.Remove(2); int Count=0; for (auto& Elem : Values) { if(Elem.Value!=Elem.Key*11) return -1; Count++; } return Count; }"),2); }
    void MapReferencesWriteTheOriginalValues()
    { ExpectRun(TEXT("int Run() { TMap<int,int> Values; Values.Add(1,11); Values.Add(2,22); for (auto& Elem : Values) { Elem.Value+=Elem.Key; } return Values[1]+Values[2]; }"),36); }
    void MapTemporaryRunsOnceAcrossSerialization()
    { ExpectRun(TEXT("int Calls=0; TMap<int,int> Make() { Calls++; TMap<int,int> Values; Values.Add(1,5); Values.Add(2,7); return Values; } int Run() { int Sum=0; for (auto& Elem : Make()) { Sum+=Elem.Value+Elem.Key; } return Calls*100+Sum; }"),115,true); }
    void LoopExitReleasesMapIterationBeforeMutation()
    { ExpectRun(TEXT("int Run() { TMap<int,int> Values; Values.Add(1,11); Values.Add(2,22); for (auto& Elem : Values) { break; } Values.Add(3,33); for (auto& Elem : Values) { continue; } Values.Add(4,44); return Values.Num(); }"),4); }
    void MapHandlesRetainIdentityAndNull()
    { ExpectRun(TEXT("class Node { int Value=7; } int Run() { Node@ Original=Node(); TMap<int,Node@> Values; Values.Add(1,nullptr); Values.Add(2,Original); int Mask=0; auto It = Values.Iterator(); while (It.CanProceed) { It.Proceed(); if(It.GetValue()==nullptr && It.GetKey()==1) Mask|=1; else if(It.GetValue()==Original && It.GetKey()==2) { It.GetValue().Value=11; Mask|=2; } } return Mask+Original.Value; }"),14); }
    void ConstMapRejectsWritableReferences()
    {
        FNativeMapSetForeachFixture Fixture;
        ASSERT_THAT(IsFalse(Fixture.Start(TEXT("void Run(const TMap<int,int>& Values) { for (auto& Elem : Values) { Elem.Value=1; } }"))));
        ASSERT_THAT(IsTrue(Fixture.Error.Contains(TEXT("initializer")) || Fixture.Error.Contains(TEXT("const")) || Fixture.Error.Contains(TEXT("read-only")) || Fixture.Error.Contains(TEXT("foreach-variable")) || Fixture.Error.Contains(TEXT("assignment-requires-modifiable-lvalue")),*Fixture.Error));
    }
    void SetRejectsWritableReferences()
    {
        FNativeMapSetForeachFixture Fixture;
        ASSERT_THAT(IsFalse(Fixture.Start(TEXT("void Run(TSet<int>& Values) { for (int& Value : Values) { Value=1; } }"))));
        ASSERT_THAT(IsTrue(Fixture.Error.Contains(TEXT("initializer")) || Fixture.Error.Contains(TEXT("const")) || Fixture.Error.Contains(TEXT("foreach-variable")),*Fixture.Error));
    }
};

TEST_CASE("AngelscriptBind.Bindings.NativeMapSetForeach.SetTemporaryRunsOnceAcrossSerialization", "[Bindings][NativeMapSetForeach]")
{
	FBindFixture_RuntimeNativeMapSetForeachTests_NativeMapSetForeach_0 FixtureInstance;
	FixtureInstance.SetTemporaryRunsOnceAcrossSerialization();
}
TEST_CASE("AngelscriptBind.Bindings.NativeMapSetForeach.SetSparseValuesAreVisitedExactlyOnce", "[Bindings][NativeMapSetForeach]")
{
	FBindFixture_RuntimeNativeMapSetForeachTests_NativeMapSetForeach_0 FixtureInstance;
	FixtureInstance.SetSparseValuesAreVisitedExactlyOnce();
}
TEST_CASE("AngelscriptBind.Bindings.NativeMapSetForeach.SparseMapKeysStayPairedWithValues", "[Bindings][NativeMapSetForeach]")
{
	FBindFixture_RuntimeNativeMapSetForeachTests_NativeMapSetForeach_0 FixtureInstance;
	FixtureInstance.SparseMapKeysStayPairedWithValues();
}
TEST_CASE("AngelscriptBind.Bindings.NativeMapSetForeach.MapReferencesWriteTheOriginalValues", "[Bindings][NativeMapSetForeach]")
{
	FBindFixture_RuntimeNativeMapSetForeachTests_NativeMapSetForeach_0 FixtureInstance;
	FixtureInstance.MapReferencesWriteTheOriginalValues();
}
TEST_CASE("AngelscriptBind.Bindings.NativeMapSetForeach.MapTemporaryRunsOnceAcrossSerialization", "[Bindings][NativeMapSetForeach]")
{
	FBindFixture_RuntimeNativeMapSetForeachTests_NativeMapSetForeach_0 FixtureInstance;
	FixtureInstance.MapTemporaryRunsOnceAcrossSerialization();
}
TEST_CASE("AngelscriptBind.Bindings.NativeMapSetForeach.LoopExitReleasesMapIterationBeforeMutation", "[Bindings][NativeMapSetForeach]")
{
	FBindFixture_RuntimeNativeMapSetForeachTests_NativeMapSetForeach_0 FixtureInstance;
	FixtureInstance.LoopExitReleasesMapIterationBeforeMutation();
}
TEST_CASE("AngelscriptBind.Bindings.NativeMapSetForeach.MapHandlesRetainIdentityAndNull", "[Bindings][NativeMapSetForeach]")
{
	FBindFixture_RuntimeNativeMapSetForeachTests_NativeMapSetForeach_0 FixtureInstance;
	FixtureInstance.MapHandlesRetainIdentityAndNull();
}
TEST_CASE("AngelscriptBind.Bindings.NativeMapSetForeach.ConstMapRejectsWritableReferences", "[Bindings][NativeMapSetForeach]")
{
	FBindFixture_RuntimeNativeMapSetForeachTests_NativeMapSetForeach_0 FixtureInstance;
	FixtureInstance.ConstMapRejectsWritableReferences();
}
TEST_CASE("AngelscriptBind.Bindings.NativeMapSetForeach.SetRejectsWritableReferences", "[Bindings][NativeMapSetForeach]")
{
	FBindFixture_RuntimeNativeMapSetForeachTests_NativeMapSetForeach_0 FixtureInstance;
	FixtureInstance.SetRejectsWritableReferences();
}

#endif
