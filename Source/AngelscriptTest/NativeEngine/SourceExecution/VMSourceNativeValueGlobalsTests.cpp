#include "CQTest.h"
#include "NativeSourceExecutionTestSupport.h"
#include "as_property.h"
#include <memory>

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace
{
    struct FGlobalValueCounts
    {
        int32 Attempts = 0, Constructed = 0, Destroyed = 0, Alive = 0, FailAttempt = 0, FailDestroySerial = 0;
        bool DestructorsSawMetadata = true;
        TArray<int32> DestructionOrder;
    };
    struct alignas(32) FTrackedGlobalValue { int32 Serial = 0, Value = 73; uint8 Padding[56] = {}; };
    thread_local FGlobalValueCounts* GGlobalValueCounts = nullptr;
    void ConstructGlobalValue(asIScriptGeneric* Call)
    {
        auto& Counts = *GGlobalValueCounts;
        if (++Counts.Attempts == Counts.FailAttempt)
        {
            asGetActiveContext()->SetException("global-default-construction-failed");
            return;
        }
        auto* Value = new (Call->GetObject()) FTrackedGlobalValue();
        Value->Serial = ++Counts.Constructed; ++Counts.Alive;
    }
    void ConstructGlobalFromInt(asIScriptGeneric* Call)
    {
        ConstructGlobalValue(Call);
        if (asGetActiveContext()->GetState() == asEXECUTION_ACTIVE) static_cast<FTrackedGlobalValue*>(Call->GetObject())->Value = int32(Call->GetArgDWord(0));
    }
    void ConstructGlobalFromOwned(asIScriptGeneric* Call)
    {
        ConstructGlobalFromInt(Call);
        if (asGetActiveContext()->GetState() == asEXECUTION_ACTIVE)
            static_cast<FTrackedGlobalValue*>(Call->GetObject())->Value += static_cast<FTrackedGlobalValue*>(Call->GetArgObject(1))->Value;
    }
    void CopyGlobalValue(asIScriptGeneric* Call)
    {
        auto* Value = new (Call->GetObject()) FTrackedGlobalValue(*static_cast<const FTrackedGlobalValue*>(Call->GetArgAddress(0)));
        Value->Serial = ++GGlobalValueCounts->Constructed; ++GGlobalValueCounts->Alive;
    }
    void AssignGlobalValue(asIScriptGeneric* Call)
    {
        static_cast<FTrackedGlobalValue*>(Call->GetObject())->Value = static_cast<const FTrackedGlobalValue*>(Call->GetArgAddress(0))->Value;
    }
    void DestroyGlobalValue(asIScriptGeneric* Call)
    {
        auto* Value = static_cast<FTrackedGlobalValue*>(Call->GetObject());
        auto* Engine = static_cast<asCScriptEngine*>(Call->GetEngine());
        GGlobalValueCounts->DestructorsSawMetadata &= Engine && Engine->FindType("", "TrackedGlobal") != nullptr;
        GGlobalValueCounts->DestructionOrder.Add(Value->Serial);
        const bool Fail = Value->Serial == GGlobalValueCounts->FailDestroySerial;
        Value->~FTrackedGlobalValue();
        ++GGlobalValueCounts->Destroyed; --GGlobalValueCounts->Alive;
        if (Fail) if (auto* Context = asGetActiveContext()) Context->SetException("global-argument-cleanup-failed");
    }
    void ReadGlobalValue(asIScriptGeneric* Call) { Call->SetReturnDWord(static_cast<FTrackedGlobalValue*>(Call->GetObject())->Value); }
    struct FGlobalValueHost
    {
        FDetachedDefinitionFixture Fixture;
        asCDefinitionGraphLease Graph;
        bool Initialize(bool IncludeDefault)
        {
            asSDefinitionOptions Options; Options.Kind = asETypeInfoKind::HostProcess;
            Fixture.Set = asCDefinitions::Create(Options); Fixture.Scope = TEXT("vm-native-value-globals");
            auto* Type = Fixture.DefineType(TEXT("TrackedGlobal"), TEXT(""), asOBJ_VALUE | asOBJ_APP_CLASS);
            if (!Type || Fixture.Set->SetNativeLayout(*Type, sizeof(FTrackedGlobalValue), alignof(FTrackedGlobalValue)) != asEDefinitionResult::Succeeded) return false;
            asSDefinitionParameter Source; Source.Name = "Source"; Source.Type = asCDataType::CreateType(Type, true);
            Source.Type.MakeReference(true); Source.Flags = asTM_INREF;
            auto* Default = IncludeDefault ? Fixture.DefineFunction(TEXT("TrackedGlobal"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttVoid), {}, Type, AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::Constructor) : nullptr;
            asSDefinitionParameter Number; Number.Name = "Value"; Number.Type = Fixture.Set->Primitive(ttInt);
            asSDefinitionParameter Owned; Owned.Name = "Source"; Owned.Type = asCDataType::CreateType(Type, false);
            TArray<asSDefinitionParameter> Combined{Number, Owned};
            auto* FromInt = Fixture.DefineFunction(TEXT("TrackedGlobal"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttVoid), MakeArrayView(&Number, 1), Type, AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::Constructor);
            auto* FromOwned = Fixture.DefineFunction(TEXT("TrackedGlobal"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttVoid), Combined, Type, AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::Constructor);
            auto* Copy = Fixture.DefineFunction(TEXT("TrackedGlobal"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttVoid), MakeArrayView(&Source, 1), Type, AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::Constructor);
            auto* Destroy = Fixture.DefineFunction(TEXT("~TrackedGlobal"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttVoid), {}, Type, AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::Destructor);
            auto* Assign = Fixture.DefineFunction(TEXT("opAssign"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttVoid), MakeArrayView(&Source, 1), Type);
            auto* Read = Fixture.DefineFunction(TEXT("Read"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttInt), {}, Type);
            if ((IncludeDefault && !Default) || !Copy || !Destroy || !Assign || !Read || !FromInt || !FromOwned) return false;
            if (IncludeDefault && (Fixture.Set->AddBehaviour(*Type, asBEHAVE_CONSTRUCT, *Default) != asEDefinitionResult::Succeeded
                || Fixture.Set->BindNativeFunction(*Default, asFUNCTION(ConstructGlobalValue), asCALL_GENERIC) != asEDefinitionResult::Succeeded)) return false;
            if (Fixture.Set->AddBehaviour(*Type, asBEHAVE_CONSTRUCT, *FromInt) != asEDefinitionResult::Succeeded
                || Fixture.Set->AddBehaviour(*Type, asBEHAVE_CONSTRUCT, *FromOwned) != asEDefinitionResult::Succeeded
                || Fixture.Set->BindNativeFunction(*FromInt, asFUNCTION(ConstructGlobalFromInt), asCALL_GENERIC) != asEDefinitionResult::Succeeded
                || Fixture.Set->BindNativeFunction(*FromOwned, asFUNCTION(ConstructGlobalFromOwned), asCALL_GENERIC) != asEDefinitionResult::Succeeded
                || Fixture.Set->AddBehaviour(*Type, asBEHAVE_CONSTRUCT, *Copy) != asEDefinitionResult::Succeeded
                || Fixture.Set->AddBehaviour(*Type, asBEHAVE_DESTRUCT, *Destroy) != asEDefinitionResult::Succeeded
                || Fixture.Set->BindNativeFunction(*Copy, asFUNCTION(CopyGlobalValue), asCALL_GENERIC) != asEDefinitionResult::Succeeded
                || Fixture.Set->BindNativeFunction(*Destroy, asFUNCTION(DestroyGlobalValue), asCALL_GENERIC) != asEDefinitionResult::Succeeded
                || Fixture.Set->BindNativeFunction(*Assign, asFUNCTION(AssignGlobalValue), asCALL_GENERIC) != asEDefinitionResult::Succeeded
                || Fixture.Set->BindNativeFunction(*Read, asFUNCTION(ReadGlobalValue), asCALL_GENERIC) != asEDefinitionResult::Succeeded
                || !Fixture.FinalizeAndFreeze()) return false;
            Graph = asCDefinitions::AdoptGraph(MoveTemp(Fixture.Set));
            return bool(Graph);
        }
    };
    struct FNativeGlobalFixture
    {
        FGlobalValueHost Host;
        FNativeEngineOwner Engine;
        TUniquePtr<FSourceExecutionInput> Input;
        TUniquePtr<asCBuilder> Builder;
        asCDefinitions* Definitions = nullptr;
        asCGlobalProperty* Global = nullptr;
        asCScriptFunction* Read = nullptr;
        asCExecutableSnapshot* Snapshot = nullptr;
        FString Error;
        ~FNativeGlobalFixture() { Shutdown(); if (Snapshot) Snapshot->Release(); }
        void Shutdown() { if (Engine.Ptr) { Engine.Ptr->ShutDownAndRelease(); Engine.Ptr = nullptr; } }
        bool Start(const FString& Source = TEXT("TrackedGlobal Counter; int Read() { return Counter.Read(); }"), bool IncludeDefault = true)
        {
            if (!Host.Initialize(IncludeDefault)) { Error = TEXT("tracked host"); return false; }
            Input = MakeUnique<FSourceExecutionInput>(Source, Host.Fixture.Context, Host.Graph.Get());
            Builder = MakeUnique<asCBuilder>(Input->Sources, Input->Options);
            if (!Builder->RunThrough()) { Error = DescribeBuilderFailure(*Builder); return false; }
            Definitions = Builder->GetDefinitions(); Read = FindSourceFunction(*Builder, "Read");
            if (!Definitions || Definitions->GetGlobals().Num() == 0 || !Read) return false;
            Global = Definitions->GetGlobals()[0];
            FSessionEmission Emitted = EmitFromSession(*Builder);
            Error = FString::Printf(TEXT("emission=%d"), int32(Emitted.Status));
            return Emitted.Image && Engine.Ptr->InjectDefinitions(*Host.Graph) == asERegistrationResult::Succeeded
                && RegisterCompiledDefinitions(*Engine.Ptr, *Builder) == asERegistrationResult::Succeeded
                && asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded;
        }
        int32 CallRead()
        {
            asIScriptContext* Context = Engine.Ptr->CreateContext();
            const bool Finished = Context->Prepare(Read) >= 0 && Context->Execute() == asEXECUTION_FINISHED;
            const int32 Result = Finished ? int32(Context->GetReturnDWord()) : MIN_int32;
            Context->Release(); return Result;
        }
    };
}

TEST_CLASS_WITH_FLAGS(VMSourceNativeValueGlobals, "Angelscript.UnitTest.NativeEngine.SourceExecution",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(AlignedStorageConstructsOnceAndRetiresBeforeMetadata)
    {
        FGlobalValueCounts Counts; TGuardValue<FGlobalValueCounts*> Guard(GGlobalValueCounts, &Counts);
        FNativeGlobalFixture Fixture; ASSERT_THAT(IsTrue(Fixture.Start(), *Fixture.Error));
        ASSERT_THAT(AreEqual(0, Counts.Constructed, TEXT("Registration allocates storage without running constructors")));
        void* Storage = Fixture.Engine.Ptr->FindBoundGlobalStorage(Fixture.Global->GetStableKey());
        ASSERT_THAT(IsNotNull(Storage)); ASSERT_THAT(AreEqual(asPWORD(0), reinterpret_cast<asPWORD>(Storage) % alignof(FTrackedGlobalValue)));
        FString Diagnostic;
        ASSERT_THAT(AreEqual(asSUCCESS, Fixture.Engine.Ptr->InitializeScriptGlobals(Diagnostic), *Diagnostic));
        ASSERT_THAT(AreEqual(1, Counts.Alive)); ASSERT_THAT(AreEqual(73, Fixture.CallRead()));
        ASSERT_THAT(AreEqual(asSUCCESS, Fixture.Engine.Ptr->InitializeScriptGlobals(Diagnostic), *Diagnostic));
        ASSERT_THAT(AreEqual(1, Counts.Constructed));
        Fixture.Shutdown();
        ASSERT_THAT(AreEqual(0, Counts.Alive)); ASSERT_THAT(AreEqual(1, Counts.Destroyed));
        ASSERT_THAT(IsTrue(Counts.DestructorsSawMetadata));
    }
    TEST_METHOD(ReadOnlyNativeValuesOwnTheirInitializedStorage)
    {
        FGlobalValueCounts Counts; TGuardValue<FGlobalValueCounts*> Guard(GGlobalValueCounts, &Counts);
        FNativeGlobalFixture Fixture;
        const bool Started = Fixture.Start(TEXT(
            "const TrackedGlobal Explicit = TrackedGlobal(52); const TrackedGlobal Default; "
            "int Read() { TrackedGlobal A = Explicit; TrackedGlobal B = Default; return A.Read() + B.Read(); }"));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        ASSERT_THAT(AreEqual(2, Fixture.Definitions->GetGlobals().Num()));
        for (const auto* Global : Fixture.Definitions->GetGlobals())
        {
            ASSERT_THAT(IsTrue(Global->type.IsReadOnly()));
            ASSERT_THAT(IsNotNull(Fixture.Engine.Ptr->FindBoundGlobalStorage(Global->GetStableKey())));
        }
        FString Diagnostic;
        ASSERT_THAT(AreEqual(asSUCCESS, Fixture.Engine.Ptr->InitializeScriptGlobals(Diagnostic), *Diagnostic));
        ASSERT_THAT(AreEqual(2, Counts.Alive));
        ASSERT_THAT(AreEqual(125, Fixture.CallRead()));
        Fixture.Shutdown();
        ASSERT_THAT(AreEqual(0, Counts.Alive));
        ASSERT_THAT(AreEqual(Counts.Constructed, Counts.Destroyed));
    }

    TEST_METHOD(InitializerTemporariesDoNotRetainOrDoubleDestroyTheGlobal)
    {
        FGlobalValueCounts Counts; TGuardValue<FGlobalValueCounts*> Guard(GGlobalValueCounts, &Counts);
        FNativeGlobalFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Start(TEXT("TrackedGlobal Make() { TrackedGlobal Local; return Local; } TrackedGlobal Counter = Make(); int Read() { return Counter.Read(); }")), *Fixture.Error));
        FString Diagnostic;
        ASSERT_THAT(AreEqual(asSUCCESS, Fixture.Engine.Ptr->InitializeScriptGlobals(Diagnostic), *Diagnostic));
        ASSERT_THAT(AreEqual(73, Fixture.CallRead())); ASSERT_THAT(AreEqual(1, Counts.Alive));
        ASSERT_THAT(AreEqual(Counts.Constructed - 1, Counts.Destroyed));
        Fixture.Shutdown();
        ASSERT_THAT(AreEqual(0, Counts.Alive)); ASSERT_THAT(AreEqual(Counts.Constructed, Counts.Destroyed));
    }
    TEST_METHOD(FailedDefaultConstructorDoesNotDestroyUnconstructedStorage)
    {
        FGlobalValueCounts Counts; Counts.FailAttempt = 2; TGuardValue<FGlobalValueCounts*> Guard(GGlobalValueCounts, &Counts);
        FNativeGlobalFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Start(TEXT("TrackedGlobal Good; TrackedGlobal Broken; int Read() { return Good.Read(); }")), *Fixture.Error));
        FString Diagnostic;
        ASSERT_THAT(AreEqual(asINIT_GLOBAL_VARS_FAILED, Fixture.Engine.Ptr->InitializeScriptGlobals(Diagnostic)));
        ASSERT_THAT(IsTrue(Diagnostic.Contains(TEXT("Broken")) && Diagnostic.Contains(TEXT("global-default-construction-failed")), *Diagnostic));
        ASSERT_THAT(AreEqual(1, Counts.Constructed)); ASSERT_THAT(AreEqual(0, Counts.Destroyed));
        Fixture.Shutdown();
        ASSERT_THAT(AreEqual(0, Counts.Alive)); ASSERT_THAT(AreEqual(1, Counts.Destroyed));
    }
    TEST_METHOD(RetiredValuesDestroyInReverseOrderWhileSnapshotsKeepOnlyStorage)
    {
        FGlobalValueCounts Counts; TGuardValue<FGlobalValueCounts*> Guard(GGlobalValueCounts, &Counts);
        FNativeGlobalFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Start(TEXT("TrackedGlobal First; TrackedGlobal Second; int Read() { return First.Read() + Second.Read(); }")), *Fixture.Error));
        FString Diagnostic; ASSERT_THAT(AreEqual(asSUCCESS, Fixture.Engine.Ptr->InitializeScriptGlobals(Diagnostic), *Diagnostic));
        void* Storage = nullptr;
        std::weak_ptr<void> Lifetime = Fixture.Engine.Ptr->AcquireBoundGlobalStorage(Fixture.Global->GetStableKey(), Storage);
        asCDefinitions* Sets[] = {Fixture.Definitions};
        Fixture.Engine.Ptr->RetireDefinitionSets(MakeArrayView(Sets));
        ASSERT_THAT(AreEqual(0, Counts.Alive)); ASSERT_THAT(AreEqual(2, Counts.Destroyed));
        ASSERT_THAT(AreEqual(2, Counts.DestructionOrder.Num()));
        ASSERT_THAT(AreEqual(2, Counts.DestructionOrder[0])); ASSERT_THAT(AreEqual(1, Counts.DestructionOrder[1]));
        ASSERT_THAT(IsTrue(Counts.DestructorsSawMetadata)); ASSERT_THAT(IsFalse(Lifetime.expired()));
        Fixture.Shutdown(); ASSERT_THAT(AreEqual(2, Counts.Destroyed));
        Fixture.Snapshot->Release(); Fixture.Snapshot = nullptr;
        ASSERT_THAT(IsTrue(Lifetime.expired())); ASSERT_THAT(AreEqual(2, Counts.Destroyed));
    }
    TEST_METHOD(ExplicitConstructorDoesNotRequireOrRunADefaultConstructor)
    {
        FGlobalValueCounts Counts; TGuardValue<FGlobalValueCounts*> Guard(GGlobalValueCounts, &Counts);
        FNativeGlobalFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Start(TEXT("TrackedGlobal Counter = TrackedGlobal(91); int Read() { return Counter.Read(); }"), false), *Fixture.Error));
        FString Diagnostic; ASSERT_THAT(AreEqual(asSUCCESS, Fixture.Engine.Ptr->InitializeScriptGlobals(Diagnostic), *Diagnostic));
        ASSERT_THAT(AreEqual(91, Fixture.CallRead())); ASSERT_THAT(AreEqual(1, Counts.Constructed));
        Fixture.Shutdown(); ASSERT_THAT(AreEqual(1, Counts.Destroyed)); ASSERT_THAT(AreEqual(0, Counts.Alive));
    }
    TEST_METHOD(ConstructorArgumentCleanupFailureRetainsCompletedGlobalOwnership)
    {
        FGlobalValueCounts Counts; Counts.FailDestroySerial = 2; TGuardValue<FGlobalValueCounts*> Guard(GGlobalValueCounts, &Counts);
        FNativeGlobalFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Start(TEXT("TrackedGlobal Seed; TrackedGlobal Counter = TrackedGlobal(5, Seed); int Read() { return Counter.Read(); }")), *Fixture.Error));
        FString Diagnostic; ASSERT_THAT(AreEqual(asINIT_GLOBAL_VARS_FAILED, Fixture.Engine.Ptr->InitializeScriptGlobals(Diagnostic)));
        ASSERT_THAT(IsTrue(Diagnostic.Contains(TEXT("Counter")) && Diagnostic.Contains(TEXT("global-argument-cleanup-failed")), *Diagnostic));
        ASSERT_THAT(AreEqual(3, Counts.Constructed)); ASSERT_THAT(AreEqual(1, Counts.Destroyed));
        Fixture.Shutdown(); ASSERT_THAT(AreEqual(0, Counts.Alive)); ASSERT_THAT(AreEqual(3, Counts.Destroyed));
    }
    TEST_METHOD(ReceivingEnginesOwnIndependentNativeValueLifetimes)
    {
        FGlobalValueCounts Counts; TGuardValue<FGlobalValueCounts*> Guard(GGlobalValueCounts, &Counts);
        FNativeGlobalFixture A, B;
        ASSERT_THAT(IsTrue(A.Start(), *A.Error)); ASSERT_THAT(IsTrue(B.Start(), *B.Error));
        FString Diagnostic;
        ASSERT_THAT(AreEqual(asSUCCESS, A.Engine.Ptr->InitializeScriptGlobals(Diagnostic), *Diagnostic));
        ASSERT_THAT(AreEqual(asSUCCESS, B.Engine.Ptr->InitializeScriptGlobals(Diagnostic), *Diagnostic));
        ASSERT_THAT(AreEqual(2, Counts.Alive));
        A.Shutdown(); ASSERT_THAT(AreEqual(1, Counts.Alive)); ASSERT_THAT(AreEqual(73, B.CallRead()));
        B.Shutdown(); ASSERT_THAT(AreEqual(0, Counts.Alive)); ASSERT_THAT(AreEqual(2, Counts.Destroyed));
    }

    TEST_METHOD(ReplacementRetainsNativeBackupForGcAndRestoresWithoutReconstruction)
    {
        FGlobalValueCounts Counts; TGuardValue<FGlobalValueCounts*> Guard(GGlobalValueCounts, &Counts);
        FNativeGlobalFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Start(TEXT("TrackedGlobal Counter; void Change() { Counter = TrackedGlobal(91); } int Read() { return Counter.Read(); }")), *Fixture.Error));
        FString Diagnostic;
        ASSERT_THAT(AreEqual(asSUCCESS, Fixture.Engine.Ptr->InitializeScriptGlobals(Diagnostic), *Diagnostic));
        const auto Key = Fixture.Global->GetStableKey();
        void* Original = Fixture.Engine.Ptr->FindBoundGlobalStorage(Key);
        const int32 OriginalSerial = static_cast<FTrackedGlobalValue*>(Original)->Serial;
        ASSERT_THAT(AreEqual(1, Counts.Alive));
        ASSERT_THAT(IsTrue(Fixture.Engine.Ptr->BeginDefinitionReplacement(Diagnostic), *Diagnostic));
        ASSERT_THAT(AreEqual(2, Counts.Alive, TEXT("The retained native copy owns its own constructed lifetime")));
        int32 Views = 0;
        bool ValuesRetained = true;
        Fixture.Engine.Ptr->VisitScriptGlobalStorage([&](const asCDataType& Type, void* Storage)
        {
            if (Type.GetTypeInfo() && FString(UTF8_TO_TCHAR(Type.GetTypeInfo()->GetName())) == TEXT("TrackedGlobal"))
            {
                ++Views;
                ValuesRetained &= static_cast<FTrackedGlobalValue*>(Storage)->Value == 73;
            }
        });
        ASSERT_THAT(AreEqual(2, Views));
        ASSERT_THAT(IsTrue(ValuesRetained, TEXT("GC sees the original and saved native value")));
        asCScriptFunction* Change = nullptr;
        for (auto* Function : Fixture.Definitions->GetFunctions()) if (Function->name == "Change") Change = Function;
        ASSERT_THAT(IsNotNull(Change));
        auto ExecuteChange = [&]()
        {
            asIScriptContext* Context = Fixture.Engine.Ptr->CreateContext();
            const bool Finished = Context && Context->Prepare(Change) == asSUCCESS && Context->Execute() == asEXECUTION_FINISHED;
            if (Context) Context->Release();
            return Finished;
        };
        ASSERT_THAT(IsTrue(ExecuteChange()));
        ASSERT_THAT(AreEqual(91, Fixture.CallRead()));
        ASSERT_THAT(IsTrue(Fixture.Engine.Ptr->RollbackDefinitionReplacement(&Diagnostic), *Diagnostic));
        ASSERT_THAT(IsTrue(Original == Fixture.Engine.Ptr->FindBoundGlobalStorage(Key)));
        ASSERT_THAT(AreEqual(OriginalSerial, static_cast<FTrackedGlobalValue*>(Original)->Serial));
        ASSERT_THAT(AreEqual(73, Fixture.CallRead()));
        ASSERT_THAT(AreEqual(1, Counts.Alive));
        ASSERT_THAT(IsTrue(Fixture.Engine.Ptr->BeginDefinitionReplacement(Diagnostic), *Diagnostic));
        ASSERT_THAT(IsTrue(ExecuteChange()));
        Fixture.Engine.Ptr->CommitDefinitionReplacement();
        ASSERT_THAT(AreEqual(91, Fixture.CallRead()));
        ASSERT_THAT(AreEqual(1, Counts.Alive));
        Fixture.Shutdown();
        ASSERT_THAT(AreEqual(0, Counts.Alive));
        ASSERT_THAT(AreEqual(Counts.Constructed, Counts.Destroyed));
        ASSERT_THAT(IsTrue(Counts.DestructorsSawMetadata));
        TestRunner->AddInfo(TEXT("SDK replacement native backup: gcViews=2 restoredValue=73 sameOriginalLifetime=1 committedValue=91 balancedDestruction=1"));
    }

};
#endif
