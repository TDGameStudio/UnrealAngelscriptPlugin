#include "CQTest.h"
#include "as_builder.h"
#include "as_definitions.h"
#include "as_objecttype.h"
#include "NativeEngine/NativeEngineTestSupport.h"
#include "NativeEngine/VM/NativeVMTestSupport.h"
#include "NativeEngine/Definitions/NativeDetachedDefinitionTestSupport.h"
#include "frontend/AST/as_type_context.h"
#include <atomic>
#include <thread>

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace NativeTemplateMaterializationTests
{
	std::atomic<int32>* GFactoryCalls = nullptr;
	bool CountFactory(asCDefinitions&, asCObjectType&)
	{
		GFactoryCalls->fetch_add(1);
		return true;
	}
    bool CompletedSourceValueFactory(asCDefinitions&,asCObjectType& Instance)
    {
        GFactoryCalls->fetch_add(1);
        const auto* Argument=Instance.templateSubTypes[0].GetTypeInfo();
        const auto* Value=Argument&&(Argument->flags&asOBJ_VALUE)?static_cast<const asCObjectType*>(Argument):nullptr;
        return Value&&Value->size==8&&Value->alignment==4&&Value->properties.GetLength()==2
            &&Value->properties[0]->byteOffset==0&&Value->properties[1]->byteOffset==4;
    }
	bool NestedFactory(asCDefinitions& Definitions, asCObjectType& Instance)
	{
		GFactoryCalls->fetch_add(1);
		if (Instance.templateSubTypes[0].GetTokenType() == ttUInt8) return true;
		auto Context = ConstCastSharedPtr<asCTypeContext>(Definitions.GetIdentityContext()); if (!Context) return false;
		asSStableKey Byte, Key; if (Context->InternPrimitiveTypeUse(asEPrimitiveType::UInt8, Byte) != asETypeIdentityStatus::Succeeded) return false;
		asSStableTypeUseDescriptor Use; Use.Kind = asETypeUseKind::Nominal; Use.Declaration = Instance.GetTemplateDefinition()->GetStableKey(); Use.Arguments = {Byte};
		if (Context->GetIdentityRegistry().InternTypeUse(Use, Key) != asETypeIdentityStatus::Succeeded) return false;
		auto Argument = Definitions.Primitive(ttUInt8); asCDefinitionGraphLease Nested;
		auto* Root = Instance.GetTemplateDefinition()->GetDefinitions();
		return Root->MaterializeNativeTemplate(*Instance.GetTemplateDefinition(), Key, MakeArrayView(&Argument, 1), Nested, Definitions.GetIdentityContext()) == asEDefinitionResult::Succeeded
			&& Nested && Definitions.AddDependency(Nested.Get()) == asEDefinitionResult::Succeeded
			&& Definitions.RetainNativeResource(MakeShared<asCDefinitionGraphLease, ESPMode::ThreadSafe>(Nested)) == asEDefinitionResult::Succeeded;
	}
	bool CyclicFactory(asCDefinitions& Definitions, asCObjectType& Instance)
	{
		GFactoryCalls->fetch_add(1); asCDefinitionGraphLease Recursive;
		const auto Arguments = MakeArrayView(Instance.templateSubTypes.AddressOf(), int32(Instance.templateSubTypes.GetLength()));
		return Instance.GetTemplateDefinition()->GetDefinitions()->MaterializeNativeTemplate(*Instance.GetTemplateDefinition(), Instance.GetStableKey(), Arguments, Recursive, Definitions.GetIdentityContext()) == asEDefinitionResult::InvalidState
			&& !Recursive;
	}
	asCTypeInfo* GFactoryDependency = nullptr;
	bool CaptureNestedFactory(asCDefinitions& Definitions, asCObjectType& Instance)
	{
		if (!NestedFactory(Definitions, Instance)) return false;
		if (Instance.templateSubTypes[0].GetTokenType() == ttUInt8) return true;
		const auto Byte = Definitions.Primitive(ttUInt8);
		for (auto* Dependency : Definitions.GetDependencies())
		{
			if (auto* Sibling = Dependency->FindTemplateInstance(Instance.GetTemplateDefinition(), MakeArrayView(&Byte, 1)))
			{
				GFactoryDependency = Sibling;
				return true;
			}
		}
		return false;
	}
	struct FFixture
	{
		asSDefinitionDestroyCounters Counts;
		TSharedRef<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe> Context = MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe>();
		asCDefinitionGraphLease Root;
		asCObjectType* Template = nullptr;
		AS_NAMESPACE_QUALIFIER asSStableKey InstanceKey;
		asCDataType Argument;
		bool Initialize(asCDefinitions::asFNativeTemplateFactory Factory = &CountFactory)
		{
			asSDefinitionOptions Options; Options.Kind = asETypeInfoKind::HostProcess;
			auto Definitions = asCDefinitions::Create(Options);
			Definitions->SetDestroyCounters(&Counts);
			if (Definitions->SetIdentityContext(Context) != asEDefinitionResult::Succeeded) return false;
			AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor Descriptor;
			Descriptor.StableScope = TEXT("native-template-materialization"); Descriptor.Name = TEXT("Box");
			Descriptor.Kind = AS_NAMESPACE_QUALIFIER asETypeDeclKind::Struct; Descriptor.GenericArity = 1;
			AS_NAMESPACE_QUALIFIER asSStableKey Declaration, Int;
			auto& Registry = Context->GetIdentityRegistry();
			if (Registry.InternNominalType(Descriptor, Declaration) != AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded) return false;
			Context->InternPrimitiveTypeUse(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32, Int);
			AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor Use;
			Use.Kind = AS_NAMESPACE_QUALIFIER asETypeUseKind::Nominal; Use.Declaration = Declaration; Use.Arguments = {Int};
			if (Int.IsZero() || Registry.InternTypeUse(Use, InstanceKey) != AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded) return false;
			if (Definitions->CreateObjectType(Declaration, "Box", "", asOBJ_VALUE | asOBJ_POD | asOBJ_APP_CLASS | asOBJ_TEMPLATE, Template) != asEDefinitionResult::Succeeded
				|| Definitions->SetTypeDeclarationFacts(*Template, AS_NAMESPACE_QUALIFIER asETypeDeclKind::Struct, 1) != asEDefinitionResult::Succeeded
				|| Definitions->SetFixedTemplateLayout(*Template, sizeof(int32), alignof(int32)) != asEDefinitionResult::Succeeded
				|| Definitions->SetNativeTemplateFactory(*Template, Factory) != asEDefinitionResult::Succeeded
				|| Definitions->FinalizeLayouts() != asEDefinitionResult::Succeeded || Definitions->Freeze() != asEDefinitionResult::Succeeded) return false;
			Argument = Definitions->Primitive(ttInt);
			Root = asCDefinitions::AdoptGraph(MoveTemp(Definitions));
			return bool(Root);
		}
	};
	TEST_CLASS_WITH_FLAGS(NativeTemplateMaterialization, "Angelscript.UnitTest.NativeEngine.Definitions",
		EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
	{
		TEST_METHOD(BuilderRetainsDependenciesCreatedBySourceValueFactories)
		{
			std::atomic<int32> Calls{0};
			TGuardValue<std::atomic<int32>*> CallsGuard(GFactoryCalls, &Calls);
			TGuardValue<asCTypeInfo*> DependencyGuard(GFactoryDependency, nullptr);
			FFixture Fixture;
			ASSERT_THAT(IsTrue(Fixture.Initialize(&CaptureNestedFactory)));
			auto Sources = AngelscriptNativeEngineTest::MakeSourceList(TEXT("FactoryDependency.as"),
				TEXT("struct Payload { int X; int Y; }; struct Holder { Box<Payload> Item; };"));
			asSBuilderOptions Options;
			Options.StableScope = TEXT("source-value-factory-dependency");
			Options.TypeContext = Fixture.Context;
			Options.Dependencies.Add(Fixture.Root.Get());
			asCBuilder Builder(Sources, Options);
			ASSERT_THAT(IsTrue(Builder.RunThrough(asEBuilderStage::DefinitionsFrozen)));
			ASSERT_THAT(AreEqual(2, Calls.load()));
			ASSERT_THAT(IsNotNull(GFactoryDependency));
			const auto* Definitions = Builder.GetDefinitions();
			ASSERT_THAT(IsNotNull(Definitions));
			if (!Definitions || !GFactoryDependency) return;
			ASSERT_THAT(IsTrue(Definitions->CanReference(GFactoryDependency),
				TEXT("The frozen module must retain the sibling graph created by its native value factory")));
			ASSERT_THAT(IsTrue(Definitions->ValidateFrozenDefinitions()));
		}

        TEST_METHOD(SourceValueFactoryWaitsForCompleteFieldsAndRejectsEarlyFreeze)
        {
            std::atomic<int32> Calls{0};TGuardValue<std::atomic<int32>*> Guard(GFactoryCalls,&Calls);
            FFixture Fixture;ASSERT_THAT(IsTrue(Fixture.Initialize(&CompletedSourceValueFactory)));
            auto Set=asCDefinitions::Create();ASSERT_THAT(IsTrue(Set.IsValid()));
            ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,Set->SetIdentityContext(Fixture.Context)));
            ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,Set->AddDependency(Fixture.Root.Get())));
            asSNominalTypeDescriptor Descriptor;Descriptor.StableScope=TEXT("deferred-source-value");Descriptor.Name=TEXT("Payload");Descriptor.Kind=asETypeDeclKind::Struct;
            asSStableKey Declaration,ArgumentKey,InstanceKey;auto& Registry=Fixture.Context->GetIdentityRegistry();
            ASSERT_THAT(AreEqual(asETypeIdentityStatus::Succeeded,Registry.InternNominalType(Descriptor,Declaration)));
            asSStableTypeUseDescriptor ArgumentUse;ArgumentUse.Kind=asETypeUseKind::Nominal;ArgumentUse.Declaration=Declaration;
            ASSERT_THAT(AreEqual(asETypeIdentityStatus::Succeeded,Registry.InternTypeUse(ArgumentUse,ArgumentKey)));
            asCObjectType* Value=nullptr;ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,Set->CreateObjectType(Declaration,"Payload","",asOBJ_VALUE|asOBJ_SCRIPT_OBJECT,Value)));
            asCObjectProperty* First=nullptr;ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,Set->AddProperty(*Value,"First",Set->Primitive(ttInt),First)));
            asSStableTypeUseDescriptor Use;Use.Kind=asETypeUseKind::Nominal;Use.Declaration=Fixture.Template->GetStableKey();Use.Arguments={ArgumentKey};
            ASSERT_THAT(AreEqual(asETypeIdentityStatus::Succeeded,Registry.InternTypeUse(Use,InstanceKey)));
            const asCDataType Argument=asCDataType::CreateType(Value,false);asCObjectType* Instance=nullptr;
            ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,Set->CreateTemplateInstance(*Fixture.Template,InstanceKey,MakeArrayView(&Argument,1),Instance)));
            ASSERT_THAT(AreEqual(0,Calls.load()));
            asCObjectProperty* Second=nullptr;ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,Set->AddProperty(*Value,"Second",Set->Primitive(ttInt),Second)));
            ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,Set->FinalizeLayouts()));
            ASSERT_THAT(AreEqual(asEDefinitionResult::IncompleteDefinition,Set->Freeze()));ASSERT_THAT(AreEqual(0,Calls.load()));
            ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,Set->FinalizeNativeTemplateInstances()));ASSERT_THAT(AreEqual(1,Calls.load()));
            ASSERT_THAT(AreEqual(8,Value->size));ASSERT_THAT(AreEqual(4,Second->byteOffset));
            ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,Set->FinalizeLayouts()));ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,Set->Freeze()));
        }

		TEST_METHOD(MaterializedGraphsRetainTheirRootWithoutACacheCycle)
		{
			std::atomic<int32> Calls{0}; TGuardValue<std::atomic<int32>*> Guard(GFactoryCalls, &Calls);
			FFixture Fixture; ASSERT_THAT(IsTrue(Fixture.Initialize()));
			asCDefinitions* Root = Fixture.Root.Get();
			asCDefinitionGraphLease First, Second;
			ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded, Root->MaterializeNativeTemplate(*Fixture.Template, Fixture.InstanceKey, MakeArrayView(&Fixture.Argument, 1), First)));
			ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded, Root->MaterializeNativeTemplate(*Fixture.Template, Fixture.InstanceKey, MakeArrayView(&Fixture.Argument, 1), Second)));
			ASSERT_THAT(IsTrue(First.Get() == Second.Get()));
			ASSERT_THAT(AreEqual(1, Calls.load()));
			Fixture.Root = {};
			ASSERT_THAT(AreEqual(0, Fixture.Counts.Types.load()));
			ASSERT_THAT(IsTrue(Root->IsFrozen()));
			ASSERT_THAT(IsNotNull(First->FindType(Fixture.InstanceKey)));
			First = {}; Second = {};
			ASSERT_THAT(AreEqual(1, Fixture.Counts.Types.load()));
		}
		TEST_METHOD(FrozenInstancesCanBeAdmittedByTwoIndependentEngines)
		{
			std::atomic<int32> Calls{0}; TGuardValue<std::atomic<int32>*> Guard(GFactoryCalls, &Calls);
			FFixture Fixture; ASSERT_THAT(IsTrue(Fixture.Initialize()));
			asCDefinitionGraphLease Graph;
			ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded, Fixture.Root->MaterializeNativeTemplate(*Fixture.Template, Fixture.InstanceKey, MakeArrayView(&Fixture.Argument, 1), Graph)));
			FNativeEngineOwner First, Second;
			ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded, First.Ptr->InjectDefinitions(*Graph)));
			ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded, Second.Ptr->InjectDefinitions(*Graph)));
			ASSERT_THAT(IsTrue(First.Ptr->FindType(Fixture.InstanceKey) == Graph->FindType(Fixture.InstanceKey)));
			ASSERT_THAT(IsTrue(Second.Ptr->FindType(Fixture.InstanceKey) == Graph->FindType(Fixture.InstanceKey)));
			ASSERT_THAT(AreEqual(1, Calls.load()));
		}
		TEST_METHOD(CompilationContextsKeepTheirNativeTemplateCachesIndependent)
		{
			std::atomic<int32> Calls{0}; TGuardValue<std::atomic<int32>*> Guard(GFactoryCalls, &Calls);
			FFixture Fixture; ASSERT_THAT(IsTrue(Fixture.Initialize()));
			auto First = MakeShared<asCTypeContext, ESPMode::ThreadSafe>(Fixture.Context->GetOptions(), MakeShared<asCStableIdentityRegistry, ESPMode::ThreadSafe>(Fixture.Context->GetIdentityRegistryOwner()));
			auto Second = MakeShared<asCTypeContext, ESPMode::ThreadSafe>(Fixture.Context->GetOptions(), MakeShared<asCStableIdentityRegistry, ESPMode::ThreadSafe>(Fixture.Context->GetIdentityRegistryOwner()));
			asCDefinitionGraphLease A, Again, B;
			ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded, Fixture.Root->MaterializeNativeTemplate(*Fixture.Template, Fixture.InstanceKey, MakeArrayView(&Fixture.Argument, 1), A, First)));
			ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded, Fixture.Root->MaterializeNativeTemplate(*Fixture.Template, Fixture.InstanceKey, MakeArrayView(&Fixture.Argument, 1), Again, First)));
			ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded, Fixture.Root->MaterializeNativeTemplate(*Fixture.Template, Fixture.InstanceKey, MakeArrayView(&Fixture.Argument, 1), B, Second)));
			ASSERT_THAT(IsTrue(A.Get() == Again.Get() && A.Get() != B.Get())); ASSERT_THAT(AreEqual(2, Calls.load()));
			ASSERT_THAT(IsTrue(A->GetIdentityContext()->GetIdentityRegistryOwner() == First->GetIdentityRegistryOwner()));
			ASSERT_THAT(IsTrue(B->GetIdentityContext()->GetIdentityRegistryOwner() == Second->GetIdentityRegistryOwner()));
			ASSERT_THAT(IsTrue(A->ValidateFrozenDefinitions())); ASSERT_THAT(IsTrue(B->ValidateFrozenDefinitions()));
		}
		TEST_METHOD(ChildOnlySpecializationIdentityDoesNotLeakToHost)
		{
			std::atomic<int32> Calls{0}; TGuardValue<std::atomic<int32>*> Guard(GFactoryCalls, &Calls);
			FFixture Fixture; ASSERT_THAT(IsTrue(Fixture.Initialize()));
			auto Child = MakeShared<asCTypeContext, ESPMode::ThreadSafe>(Fixture.Context->GetOptions(), MakeShared<asCStableIdentityRegistry, ESPMode::ThreadSafe>(Fixture.Context->GetIdentityRegistryOwner()));
			asSStableKey Byte; ASSERT_THAT(AreEqual(asETypeIdentityStatus::Succeeded, Child->InternPrimitiveTypeUse(asEPrimitiveType::UInt8, Byte)));
			asSStableTypeUseDescriptor Use; Use.Kind = asETypeUseKind::Nominal; Use.Declaration = Fixture.Template->GetStableKey(); Use.Arguments = {Byte};
			asSStableKey Key; ASSERT_THAT(AreEqual(asETypeIdentityStatus::Succeeded, Child->GetIdentityRegistry().InternTypeUse(Use, Key)));
			asSStableTypeUseDescriptor Absent; ASSERT_THAT(AreEqual(asETypeIdentityStatus::InvalidRecord, Fixture.Context->GetIdentityRegistry().ResolveTypeUse(Key, Absent)));
			auto Argument = Fixture.Root->Primitive(ttUInt8); asCDefinitionGraphLease Graph;
			ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded, Fixture.Root->MaterializeNativeTemplate(*Fixture.Template, Key, MakeArrayView(&Argument, 1), Graph, Child)));
			ASSERT_THAT(IsNotNull(Graph->FindType(Key))); ASSERT_THAT(IsTrue(Graph->ValidateFrozenDefinitions()));
			ASSERT_THAT(AreEqual(asETypeIdentityStatus::InvalidRecord, Fixture.Context->GetIdentityRegistry().ResolveTypeUse(Key, Absent)));
		}
		TEST_METHOD(UnrelatedCompilationContextCannotMaterializeHostTemplate)
		{
			std::atomic<int32> Calls{0}; TGuardValue<std::atomic<int32>*> Guard(GFactoryCalls, &Calls);
			FFixture Fixture; ASSERT_THAT(IsTrue(Fixture.Initialize()));
			auto Foreign = MakeShared<asCTypeContext, ESPMode::ThreadSafe>(); asCDefinitionGraphLease Graph;
			ASSERT_THAT(AreEqual(asEDefinitionResult::ForeignOwner, Fixture.Root->MaterializeNativeTemplate(*Fixture.Template, Fixture.InstanceKey, MakeArrayView(&Fixture.Argument, 1), Graph, Foreign)));
			ASSERT_THAT(IsFalse(bool(Graph))); ASSERT_THAT(AreEqual(0, Calls.load()));
		}
		TEST_METHOD(ConcurrentRequestsPublishOneSharedFrozenInstance)
		{
			std::atomic<int32> Calls{0}; TGuardValue<std::atomic<int32>*> Guard(GFactoryCalls, &Calls);
			FFixture Fixture; ASSERT_THAT(IsTrue(Fixture.Initialize()));
			asCDefinitionGraphLease Graphs[2];
			asEDefinitionResult Results[2] = {asEDefinitionResult::InvalidState, asEDefinitionResult::InvalidState};
			std::thread First([&] { Results[0] = Fixture.Root->MaterializeNativeTemplate(*Fixture.Template, Fixture.InstanceKey, MakeArrayView(&Fixture.Argument, 1), Graphs[0]); });
			std::thread Second([&] { Results[1] = Fixture.Root->MaterializeNativeTemplate(*Fixture.Template, Fixture.InstanceKey, MakeArrayView(&Fixture.Argument, 1), Graphs[1]); });
			First.join(); Second.join();
			ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded, Results[0]));
			ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded, Results[1]));
			ASSERT_THAT(IsTrue(Graphs[0].Get() == Graphs[1].Get()));
			ASSERT_THAT(IsTrue(Graphs[0]->IsFrozen()));
			ASSERT_THAT(AreEqual(1, Calls.load()));
			ASSERT_THAT(AreEqual(1, Graphs[0]->GetTypes().Num()));
		}
		TEST_METHOD(NestedFactoriesReuseFrozenDependenciesWithinOneCompilationContext)
		{
			std::atomic<int32> Calls{0}; TGuardValue<std::atomic<int32>*> Guard(GFactoryCalls, &Calls);
			FFixture Fixture; ASSERT_THAT(IsTrue(Fixture.Initialize(&NestedFactory)));
			auto Child = MakeShared<asCTypeContext, ESPMode::ThreadSafe>(Fixture.Context->GetOptions(), MakeShared<asCStableIdentityRegistry, ESPMode::ThreadSafe>(Fixture.Context->GetIdentityRegistryOwner()));
			asCDefinitionGraphLease Outer;
			ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded, Fixture.Root->MaterializeNativeTemplate(*Fixture.Template, Fixture.InstanceKey, MakeArrayView(&Fixture.Argument, 1), Outer, Child)));
			ASSERT_THAT(IsTrue(Outer->ValidateFrozenDefinitions())); ASSERT_THAT(AreEqual(2, Calls.load()));
			asSStableKey Byte, Key; ASSERT_THAT(AreEqual(asETypeIdentityStatus::Succeeded, Child->InternPrimitiveTypeUse(asEPrimitiveType::UInt8, Byte)));
			asSStableTypeUseDescriptor Use; Use.Kind = asETypeUseKind::Nominal; Use.Declaration = Fixture.Template->GetStableKey(); Use.Arguments = {Byte};
			ASSERT_THAT(AreEqual(asETypeIdentityStatus::Succeeded, Child->GetIdentityRegistry().InternTypeUse(Use, Key)));
			auto Argument = Fixture.Root->Primitive(ttUInt8); asCDefinitionGraphLease Nested;
			ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded, Fixture.Root->MaterializeNativeTemplate(*Fixture.Template, Key, MakeArrayView(&Argument, 1), Nested, Child)));
			ASSERT_THAT(IsTrue(Outer->GetDependencies().Contains(Nested.Get()))); ASSERT_THAT(AreEqual(2, Calls.load()));
			FNativeEngineOwner First, Second; ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded, First.Ptr->InjectDefinitions(*Outer)));
			ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded, Second.Ptr->InjectDefinitions(*Outer)));
			ASSERT_THAT(IsTrue(First.Ptr->FindType(Key) == Nested->FindType(Key))); ASSERT_THAT(IsTrue(Second.Ptr->FindType(Key) == Nested->FindType(Key)));
		}
		TEST_METHOD(CyclicFactoryRequestsFailWithoutPublishingPartialDefinitions)
		{
			std::atomic<int32> Calls{0}; TGuardValue<std::atomic<int32>*> Guard(GFactoryCalls, &Calls);
			FFixture Fixture; ASSERT_THAT(IsTrue(Fixture.Initialize(&CyclicFactory)));
			asCDefinitionGraphLease Graph;
			ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded, Fixture.Root->MaterializeNativeTemplate(*Fixture.Template, Fixture.InstanceKey, MakeArrayView(&Fixture.Argument, 1), Graph)));
			ASSERT_THAT(AreEqual(1, Calls.load())); ASSERT_THAT(AreEqual(1, Graph->GetTypes().Num())); ASSERT_THAT(IsTrue(Graph->ValidateFrozenDefinitions()));
			asCDefinitionGraphLease Again;
			ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded, Fixture.Root->MaterializeNativeTemplate(*Fixture.Template, Fixture.InstanceKey, MakeArrayView(&Fixture.Argument, 1), Again)));
			ASSERT_THAT(IsTrue(Graph.Get() == Again.Get())); ASSERT_THAT(AreEqual(1, Calls.load()));
		}
		TEST_METHOD(RegisteredNativeLayoutIsReadableBeforeFinalization)
		{
			FDetachedDefinitionFixture Fixture; Fixture.Scope = TEXT("native-layout-facts");
			auto* Type = Fixture.DefineType(TEXT("NativeLayoutValue"), TEXT(""), asOBJ_VALUE | asOBJ_POD | asOBJ_APP_CLASS);
			ASSERT_THAT(IsNotNull(Type));
			asUINT Size = 99, Alignment = 99;
			ASSERT_THAT(IsFalse(Fixture.Set->TryGetNativeLayout(*Type, Size, Alignment)));
			ASSERT_THAT(AreEqual(asUINT(0), Size)); ASSERT_THAT(AreEqual(asUINT(0), Alignment));
			ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded, Fixture.Set->SetNativeLayout(*Type, 16, 8)));
			ASSERT_THAT(IsTrue(Fixture.Set->TryGetNativeLayout(*Type, Size, Alignment)));
			ASSERT_THAT(AreEqual(asUINT(16), Size)); ASSERT_THAT(AreEqual(asUINT(8), Alignment));
			ASSERT_THAT(IsTrue(Fixture.FinalizeAndFreeze()));
			ASSERT_THAT(IsTrue(Fixture.Set->TryGetNativeLayout(*Type, Size, Alignment)));
			ASSERT_THAT(AreEqual(asUINT(16), Size)); ASSERT_THAT(AreEqual(asUINT(8), Alignment));
		}
	};
}
#endif
