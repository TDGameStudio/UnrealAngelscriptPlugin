#include "BindTestHarness.h"
#include "Core/AngelscriptBindsInternal.h"
#include "NativeEngine/SourceExecution/NativeSourceExecutionTestSupport.h"
#include "frontend/AST/as_ast_codec.h"
#include "frontend/AST/as_ast_projection.h"
#include "Misc/Guid.h"
#if WITH_ANGELSCRIPT_TESTS
namespace
{
	struct FNativeArrayContractFixture
	{
		UE::Angelscript::Private::FAngelscriptBindCollection Collection;
		asCDefinitionGraphLease Host;
		TUniquePtr<FSourceExecutionInput> Input;
		TUniquePtr<asCBuilder> Builder;
		FNativeEngineOwner Engine;
		asCDefinitions* Definitions = nullptr;
		asCExecutableSnapshot* Snapshot = nullptr;
		FString Error;
		~FNativeArrayContractFixture()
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
			Input->Options.StableScope = TEXT("native-array-contract-") + FGuid::NewGuid().ToString(EGuidFormats::Digits);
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
		bool Run(int32& Result,const char* Name="Run")
		{
			asCScriptFunction* Function = nullptr;
			for (auto* Candidate : Definitions->GetFunctions())
				if (Candidate && Candidate->name == Name) Function = Candidate;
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
struct FBindFixture_RuntimeNativeArrayContractTests_NativeArrayContracts_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
    void ExpectRun(const TCHAR* Source,int32 Expected)
    {
        FNativeArrayContractFixture Fixture; const bool Ready=Fixture.Start(Source);
        ASSERT_THAT(IsTrue(Ready,*Fixture.Error)); if(!Ready)return;
        int32 Result=-99; ASSERT_THAT(IsTrue(Fixture.Run(Result),*Fixture.Error));
        if (FCString::Strstr(Source,TEXT("int LifetimeCount()")))
        {
            int32 Count=-99; ASSERT_THAT(IsTrue(Fixture.Run(Count,"LifetimeCount"),*Fixture.Error));
            TestRunner->AddInfo(FString::Printf(TEXT("ArrayLifetimeObservation DuringRun=%d AfterRun=%d"),Result,Count));
        }
        ASSERT_THAT(AreEqual(Expected,Result));
    }
    void ExpectException(const TCHAR* Source,const TCHAR* Expected,int32 ExpectedCount=INDEX_NONE)
    {
        FNativeArrayContractFixture Fixture; const bool Ready=Fixture.Start(Source);
        ASSERT_THAT(IsTrue(Ready,*Fixture.Error)); if(!Ready)return;
        int32 Result=-99; ASSERT_THAT(IsFalse(Fixture.Run(Result)));
        ASSERT_THAT(IsTrue(Fixture.Error.Contains(TEXT("execution=3:")),*Fixture.Error));
        ASSERT_THAT(IsTrue(Fixture.Error.Contains(Expected),*Fixture.Error));
        if(ExpectedCount!=INDEX_NONE)
        {
            ASSERT_THAT(IsTrue(Fixture.Run(Result,"Count"),*Fixture.Error));
            ASSERT_THAT(AreEqual(ExpectedCount,Result));
        }
    }
    void LastReferenceWritesThroughAndConstReadsDefaultOffset()
    { ExpectRun(TEXT("int Read(const TArray<int>&in Values) { return Values.Last(); } int Run() { TArray<int> Values; if(!Values.IsEmpty()) return -1; Values.Add(3); Values.Add(7); int& Last=Values.Last(); Last=9; return Values.Last(1)==3 && Read(Values)==9 && Values[1]==9?1:0; }"),1); }
    void ReadonlyLastHandleRetainsIdentityAndNull()
    { ExpectRun(TEXT("class Node { int Value=7; } Node@ Read(const TArray<Node@>&in Values) { return Values.Last(); } int Run() { TArray<Node@> Values; Values.Add(nullptr); if(Read(Values)!=nullptr) return -1; Values.Add(Node()); Node@ Selected=Read(Values); Values.Empty(); return Selected!=nullptr && Selected.Value==7?1:0; }"),1); }
    void RemoveSingleRemovesFirstMatchAndPreservesRemainingOrder()
    { ExpectRun(TEXT("int Run() { TArray<int> Values; Values.Add(2); Values.Add(7); Values.Add(2); int Removed=Values.RemoveSingle(Values[2]); if(Removed!=1 || Values.Num()!=2 || Values[0]!=7 || Values[1]!=2) return -1; if(Values.RemoveSingle(99)!=0 || Values.Num()!=2) return -2; return 1; }"),1); }
    void RemoveSingleCountedHandleReleasesExactlyOneSlot()
    { ExpectRun(TEXT("int Destroyed=0; class Node { ~Node() { Destroyed++; } } int Run() { TArray<Node@> Values; Node@ Item=Node(); Values.Add(Item); Values.Add(Item); Item=nullptr; int Removed=Values.RemoveSingle(Values[1]); if(Removed!=1 || Values.Num()!=1 || Destroyed!=0) return -1; Values.Empty(); return Destroyed; } int LifetimeCount() { return Destroyed; }"),1); }
    void MoveDestroysOldElementsAndTransfersSourceOwnership()
    { ExpectRun(TEXT("int Destroyed=0; class Node { ~Node() { Destroyed++; } } int Run() { TArray<Node@> Source; Source.Add(Node()); Source.Add(nullptr); TArray<Node@> Destination; Destination.Add(Node()); Destination.MoveAssignFrom(Source); if(Destroyed!=1 || !Source.IsEmpty() || Destination.Num()!=2 || Destination[0]==nullptr || Destination[1]!=nullptr) return -1; Destination.Empty(); return Destroyed==2?1:0; }"),1); }
    void RemoveSingleRejectsNonComparableValues()
    { ExpectException(TEXT("struct Payload { int Value=1; } int Run() { TArray<Payload> Values; Payload P; Values.Add(P); return Values.RemoveSingle(P); }"),TEXT("Cannot RemoveSingle, array element type cannot be compared for equality")); }
    void RemoveSingleRejectsEqualityCallbackMutationWithoutErasing()
    { ExpectException(TEXT("struct Payload { int Value=1; bool opEquals(const Payload&in Other) const { Values.Empty(); return Value==Other.Value; } } TArray<Payload> Values; int Run() { Payload P; Values.Add(P); Values.Add(P); return Values.RemoveSingle(P); } int Count() { return Values.Num(); }"),TEXT("Cannot modify an array during equality comparison."),2); }
    void MoveIntoSelfReportsOriginalErrorWithoutChangingCount()
    { ExpectException(TEXT("TArray<int> Values; int Run() { Values.Add(3); Values.MoveAssignFrom(Values); return 0; } int Count() { return Values.Num(); }"),TEXT("Cannot move assign an array into itself."),1); }
    void LastRejectsEmptyNegativeAndOversizedOffsets()
    {
        for(const TCHAR* Source : {
            TEXT("int Run() { TArray<int> Values; return Values.Last(); }"),
            TEXT("int Run() { TArray<int> Values; Values.Add(1); return Values.Last(-1); }"),
            TEXT("int Run() { TArray<int> Values; Values.Add(1); return Values.Last(1); }"),
            TEXT("int Run() { TArray<int> Values; Values.Add(1); return Values.Last(2147483647); }")})
            ExpectException(Source,TEXT("Array index out of bounds."));
    }
    void MoveRejectsIteratorsOnBothSourceAndDestination()
    {
        for(const TCHAR* Iterated : {TEXT("Source"),TEXT("Destination")})
        {
            const FString Script=FString::Printf(TEXT("TArray<int> Source; TArray<int> Destination; int Run() { Source.Add(3); Destination.Add(7); TArrayIterator<int> Iterator=%s.Iterator(); Destination.MoveAssignFrom(Source); return 0; } int Count() { return Source.Num()*10+Destination.Num(); }"),Iterated);
            ExpectException(*Script,TEXT("Cannot modify an array during iteration."),11);
        }
    }
    void LocalHandleNullAssignmentObservesItsActualLifetime()
    { ExpectRun(TEXT("int Destroyed=0; class Node { ~Node() { Destroyed++; } } int Run() { Node@ Item=Node(); Item=nullptr; return Destroyed; } int LifetimeCount() { return Destroyed; }"),1); }
    void RemoveSingleWithOnlyArrayOwnersReleasesAfterClear()
    { ExpectRun(TEXT("int Destroyed=0; class Node { ~Node() { Destroyed++; } } int Run() { TArray<Node@> Values; Values.Add(Node()); Values.Add(Values[0]); int Removed=Values.RemoveSingle(Values[1]); if(Removed!=1 || Values.Num()!=1 || Destroyed!=0) return -1; Values.Empty(); return Destroyed; } int LifetimeCount() { return Destroyed; }"),1); }
};

TEST_CASE("AngelscriptBind.Bindings.NativeArrayContracts.LastReferenceWritesThroughAndConstReadsDefaultOffset", "[Bindings][NativeArrayContracts]")
{
	FBindFixture_RuntimeNativeArrayContractTests_NativeArrayContracts_0 FixtureInstance;
	FixtureInstance.LastReferenceWritesThroughAndConstReadsDefaultOffset();
}
TEST_CASE("AngelscriptBind.Bindings.NativeArrayContracts.ReadonlyLastHandleRetainsIdentityAndNull", "[Bindings][NativeArrayContracts]")
{
	FBindFixture_RuntimeNativeArrayContractTests_NativeArrayContracts_0 FixtureInstance;
	FixtureInstance.ReadonlyLastHandleRetainsIdentityAndNull();
}
TEST_CASE("AngelscriptBind.Bindings.NativeArrayContracts.RemoveSingleRemovesFirstMatchAndPreservesRemainingOrder", "[Bindings][NativeArrayContracts]")
{
	FBindFixture_RuntimeNativeArrayContractTests_NativeArrayContracts_0 FixtureInstance;
	FixtureInstance.RemoveSingleRemovesFirstMatchAndPreservesRemainingOrder();
}
TEST_CASE("AngelscriptBind.Bindings.NativeArrayContracts.RemoveSingleCountedHandleReleasesExactlyOneSlot", "[Bindings][NativeArrayContracts]")
{
	FBindFixture_RuntimeNativeArrayContractTests_NativeArrayContracts_0 FixtureInstance;
	FixtureInstance.RemoveSingleCountedHandleReleasesExactlyOneSlot();
}
TEST_CASE("AngelscriptBind.Bindings.NativeArrayContracts.MoveDestroysOldElementsAndTransfersSourceOwnership", "[Bindings][NativeArrayContracts]")
{
	FBindFixture_RuntimeNativeArrayContractTests_NativeArrayContracts_0 FixtureInstance;
	FixtureInstance.MoveDestroysOldElementsAndTransfersSourceOwnership();
}
TEST_CASE("AngelscriptBind.Bindings.NativeArrayContracts.RemoveSingleRejectsNonComparableValues", "[Bindings][NativeArrayContracts]")
{
	FBindFixture_RuntimeNativeArrayContractTests_NativeArrayContracts_0 FixtureInstance;
	FixtureInstance.RemoveSingleRejectsNonComparableValues();
}
TEST_CASE("AngelscriptBind.Bindings.NativeArrayContracts.RemoveSingleRejectsEqualityCallbackMutationWithoutErasing", "[Bindings][NativeArrayContracts]")
{
	FBindFixture_RuntimeNativeArrayContractTests_NativeArrayContracts_0 FixtureInstance;
	FixtureInstance.RemoveSingleRejectsEqualityCallbackMutationWithoutErasing();
}
TEST_CASE("AngelscriptBind.Bindings.NativeArrayContracts.MoveIntoSelfReportsOriginalErrorWithoutChangingCount", "[Bindings][NativeArrayContracts]")
{
	FBindFixture_RuntimeNativeArrayContractTests_NativeArrayContracts_0 FixtureInstance;
	FixtureInstance.MoveIntoSelfReportsOriginalErrorWithoutChangingCount();
}
TEST_CASE("AngelscriptBind.Bindings.NativeArrayContracts.LastRejectsEmptyNegativeAndOversizedOffsets", "[Bindings][NativeArrayContracts]")
{
	FBindFixture_RuntimeNativeArrayContractTests_NativeArrayContracts_0 FixtureInstance;
	FixtureInstance.LastRejectsEmptyNegativeAndOversizedOffsets();
}
#if AS_ITERATOR_DEBUGGING
TEST_CASE("AngelscriptBind.Bindings.NativeArrayContracts.MoveRejectsIteratorsOnBothSourceAndDestination", "[Bindings][NativeArrayContracts]")
{
	FBindFixture_RuntimeNativeArrayContractTests_NativeArrayContracts_0 FixtureInstance;
	FixtureInstance.MoveRejectsIteratorsOnBothSourceAndDestination();
}
#endif
TEST_CASE("AngelscriptBind.Bindings.NativeArrayContracts.LocalHandleNullAssignmentObservesItsActualLifetime", "[Bindings][NativeArrayContracts]")
{
	FBindFixture_RuntimeNativeArrayContractTests_NativeArrayContracts_0 FixtureInstance;
	FixtureInstance.LocalHandleNullAssignmentObservesItsActualLifetime();
}
TEST_CASE("AngelscriptBind.Bindings.NativeArrayContracts.RemoveSingleWithOnlyArrayOwnersReleasesAfterClear", "[Bindings][NativeArrayContracts]")
{
	FBindFixture_RuntimeNativeArrayContractTests_NativeArrayContracts_0 FixtureInstance;
	FixtureInstance.RemoveSingleWithOnlyArrayOwnersReleasesAfterClear();
}

#endif
