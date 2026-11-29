#include "TestHarness.h"
#include "as_builder.h"
#include "as_definitions.h"
#include "as_objecttype.h"
#include "NativeEngineTestSupport.h"
#include "VM/NativeVMTestSupport.h"
#include "NativeDetachedDefinitionTestSupport.h"
#include "frontend/AST/as_type_context.h"
#include <atomic>
#include <thread>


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
	TEST_CASE("AngelscriptCore.Definitions.NativeTemplateMaterialization.BuilderRetainsDependenciesCreatedBySourceValueFactories", "[Definitions][NativeTemplateMaterialization]")
	{
		std::atomic<int32> Calls{0};
		TGuardValue<std::atomic<int32>*> CallsGuard(GFactoryCalls, &Calls);
		TGuardValue<asCTypeInfo*> DependencyGuard(GFactoryDependency, nullptr);
		FFixture Fixture;
		CHECK(Fixture.Initialize(&CaptureNestedFactory));
		auto Sources = AngelscriptNativeEngineTest::MakeSourceList(TEXT("FactoryDependency.as"),
			TEXT("struct Payload { int X; int Y; }; struct Holder { Box<Payload> Item; };"));
		asSBuilderOptions Options;
		Options.StableScope = TEXT("source-value-factory-dependency");
		Options.TypeContext = Fixture.Context;
		Options.Dependencies.Add(Fixture.Root.Get());
		asCBuilder Builder(Sources, Options);
		CHECK(Builder.RunThrough(asEBuilderStage::DefinitionsFrozen));
		CHECK(Calls.load() == 2);
		REQUIRE(GFactoryDependency != nullptr);
		const auto* Definitions = Builder.GetDefinitions();
		REQUIRE(Definitions != nullptr);
		if (!Definitions || !GFactoryDependency) return;
		{ INFO(TCHAR_TO_UTF8(TEXT("The frozen module must retain the sibling graph created by its native value factory"))); CHECK(Definitions->CanReference(GFactoryDependency)); }
		CHECK(Definitions->ValidateFrozenDefinitions());
	}

	TEST_CASE("AngelscriptCore.Definitions.NativeTemplateMaterialization.SourceValueFactoryWaitsForCompleteFieldsAndRejectsEarlyFreeze", "[Definitions][NativeTemplateMaterialization]")
	{
        std::atomic<int32> Calls{0};TGuardValue<std::atomic<int32>*> Guard(GFactoryCalls,&Calls);
        FFixture Fixture;CHECK(Fixture.Initialize(&CompletedSourceValueFactory));
        auto Set=asCDefinitions::Create();CHECK(Set.IsValid());
        CHECK(Set->SetIdentityContext(Fixture.Context) == asEDefinitionResult::Succeeded);
        CHECK(Set->AddDependency(Fixture.Root.Get()) == asEDefinitionResult::Succeeded);
        asSNominalTypeDescriptor Descriptor;Descriptor.StableScope=TEXT("deferred-source-value");Descriptor.Name=TEXT("Payload");Descriptor.Kind=asETypeDeclKind::Struct;
        asSStableKey Declaration,ArgumentKey,InstanceKey;auto& Registry=Fixture.Context->GetIdentityRegistry();
        CHECK(Registry.InternNominalType(Descriptor,Declaration) == asETypeIdentityStatus::Succeeded);
        asSStableTypeUseDescriptor ArgumentUse;ArgumentUse.Kind=asETypeUseKind::Nominal;ArgumentUse.Declaration=Declaration;
        CHECK(Registry.InternTypeUse(ArgumentUse,ArgumentKey) == asETypeIdentityStatus::Succeeded);
        asCObjectType* Value=nullptr;CHECK(Set->CreateObjectType(Declaration,"Payload","",asOBJ_VALUE|asOBJ_SCRIPT_OBJECT,Value) == asEDefinitionResult::Succeeded);
        asCObjectProperty* First=nullptr;CHECK(Set->AddProperty(*Value,"First",Set->Primitive(ttInt),First) == asEDefinitionResult::Succeeded);
        asSStableTypeUseDescriptor Use;Use.Kind=asETypeUseKind::Nominal;Use.Declaration=Fixture.Template->GetStableKey();Use.Arguments={ArgumentKey};
        CHECK(Registry.InternTypeUse(Use,InstanceKey) == asETypeIdentityStatus::Succeeded);
        const asCDataType Argument=asCDataType::CreateType(Value,false);asCObjectType* Instance=nullptr;
        CHECK(Set->CreateTemplateInstance(*Fixture.Template,InstanceKey,MakeArrayView(&Argument,1),Instance) == asEDefinitionResult::Succeeded);
        CHECK(Calls.load() == 0);
        asCObjectProperty* Second=nullptr;CHECK(Set->AddProperty(*Value,"Second",Set->Primitive(ttInt),Second) == asEDefinitionResult::Succeeded);
        CHECK(Set->FinalizeLayouts() == asEDefinitionResult::Succeeded);
        CHECK(Set->Freeze() == asEDefinitionResult::IncompleteDefinition);CHECK(Calls.load() == 0);
        CHECK(Set->FinalizeNativeTemplateInstances() == asEDefinitionResult::Succeeded);CHECK(Calls.load() == 1);
        CHECK(Value->size == 8);CHECK(Second->byteOffset == 4);
        CHECK(Set->FinalizeLayouts() == asEDefinitionResult::Succeeded);CHECK(Set->Freeze() == asEDefinitionResult::Succeeded);
	}

	TEST_CASE("AngelscriptCore.Definitions.NativeTemplateMaterialization.MaterializedGraphsRetainTheirRootWithoutACacheCycle", "[Definitions][NativeTemplateMaterialization]")
	{
		std::atomic<int32> Calls{0}; TGuardValue<std::atomic<int32>*> Guard(GFactoryCalls, &Calls);
		FFixture Fixture; CHECK(Fixture.Initialize());
		asCDefinitions* Root = Fixture.Root.Get();
		asCDefinitionGraphLease First, Second;
		CHECK(Root->MaterializeNativeTemplate(*Fixture.Template, Fixture.InstanceKey, MakeArrayView(&Fixture.Argument, 1), First) == asEDefinitionResult::Succeeded);
		CHECK(Root->MaterializeNativeTemplate(*Fixture.Template, Fixture.InstanceKey, MakeArrayView(&Fixture.Argument, 1), Second) == asEDefinitionResult::Succeeded);
		CHECK(First.Get() == Second.Get());
		CHECK(Calls.load() == 1);
		Fixture.Root = {};
		CHECK(Fixture.Counts.Types.load() == 0);
		CHECK(Root->IsFrozen());
		REQUIRE(First->FindType(Fixture.InstanceKey) != nullptr);
		First = {}; Second = {};
		CHECK(Fixture.Counts.Types.load() == 1);
	}

	TEST_CASE("AngelscriptCore.Definitions.NativeTemplateMaterialization.FrozenInstancesCanBeAdmittedByTwoIndependentEngines", "[Definitions][NativeTemplateMaterialization]")
	{
		std::atomic<int32> Calls{0}; TGuardValue<std::atomic<int32>*> Guard(GFactoryCalls, &Calls);
		FFixture Fixture; CHECK(Fixture.Initialize());
		asCDefinitionGraphLease Graph;
		CHECK(Fixture.Root->MaterializeNativeTemplate(*Fixture.Template, Fixture.InstanceKey, MakeArrayView(&Fixture.Argument, 1), Graph) == asEDefinitionResult::Succeeded);
		FNativeEngineOwner First, Second;
		CHECK(First.Ptr->InjectDefinitions(*Graph) == asERegistrationResult::Succeeded);
		CHECK(Second.Ptr->InjectDefinitions(*Graph) == asERegistrationResult::Succeeded);
		CHECK(First.Ptr->FindType(Fixture.InstanceKey) == Graph->FindType(Fixture.InstanceKey));
		CHECK(Second.Ptr->FindType(Fixture.InstanceKey) == Graph->FindType(Fixture.InstanceKey));
		CHECK(Calls.load() == 1);
	}

	TEST_CASE("AngelscriptCore.Definitions.NativeTemplateMaterialization.CompilationContextsKeepTheirNativeTemplateCachesIndependent", "[Definitions][NativeTemplateMaterialization]")
	{
		std::atomic<int32> Calls{0}; TGuardValue<std::atomic<int32>*> Guard(GFactoryCalls, &Calls);
		FFixture Fixture; CHECK(Fixture.Initialize());
		auto First = MakeShared<asCTypeContext, ESPMode::ThreadSafe>(Fixture.Context->GetOptions(), MakeShared<asCStableIdentityRegistry, ESPMode::ThreadSafe>(Fixture.Context->GetIdentityRegistryOwner()));
		auto Second = MakeShared<asCTypeContext, ESPMode::ThreadSafe>(Fixture.Context->GetOptions(), MakeShared<asCStableIdentityRegistry, ESPMode::ThreadSafe>(Fixture.Context->GetIdentityRegistryOwner()));
		asCDefinitionGraphLease A, Again, B;
		CHECK(Fixture.Root->MaterializeNativeTemplate(*Fixture.Template, Fixture.InstanceKey, MakeArrayView(&Fixture.Argument, 1), A, First) == asEDefinitionResult::Succeeded);
		CHECK(Fixture.Root->MaterializeNativeTemplate(*Fixture.Template, Fixture.InstanceKey, MakeArrayView(&Fixture.Argument, 1), Again, First) == asEDefinitionResult::Succeeded);
		CHECK(Fixture.Root->MaterializeNativeTemplate(*Fixture.Template, Fixture.InstanceKey, MakeArrayView(&Fixture.Argument, 1), B, Second) == asEDefinitionResult::Succeeded);
		CHECK((A.Get() == Again.Get() && A.Get() != B.Get())); CHECK(Calls.load() == 2);
		CHECK(A->GetIdentityContext()->GetIdentityRegistryOwner() == First->GetIdentityRegistryOwner());
		CHECK(B->GetIdentityContext()->GetIdentityRegistryOwner() == Second->GetIdentityRegistryOwner());
		CHECK(A->ValidateFrozenDefinitions()); CHECK(B->ValidateFrozenDefinitions());
	}

	TEST_CASE("AngelscriptCore.Definitions.NativeTemplateMaterialization.ChildOnlySpecializationIdentityDoesNotLeakToHost", "[Definitions][NativeTemplateMaterialization]")
	{
		std::atomic<int32> Calls{0}; TGuardValue<std::atomic<int32>*> Guard(GFactoryCalls, &Calls);
		FFixture Fixture; CHECK(Fixture.Initialize());
		auto Child = MakeShared<asCTypeContext, ESPMode::ThreadSafe>(Fixture.Context->GetOptions(), MakeShared<asCStableIdentityRegistry, ESPMode::ThreadSafe>(Fixture.Context->GetIdentityRegistryOwner()));
		asSStableKey Byte; CHECK(Child->InternPrimitiveTypeUse(asEPrimitiveType::UInt8, Byte) == asETypeIdentityStatus::Succeeded);
		asSStableTypeUseDescriptor Use; Use.Kind = asETypeUseKind::Nominal; Use.Declaration = Fixture.Template->GetStableKey(); Use.Arguments = {Byte};
		asSStableKey Key; CHECK(Child->GetIdentityRegistry().InternTypeUse(Use, Key) == asETypeIdentityStatus::Succeeded);
		asSStableTypeUseDescriptor Absent; CHECK(Fixture.Context->GetIdentityRegistry().ResolveTypeUse(Key, Absent) == asETypeIdentityStatus::InvalidRecord);
		auto Argument = Fixture.Root->Primitive(ttUInt8); asCDefinitionGraphLease Graph;
		CHECK(Fixture.Root->MaterializeNativeTemplate(*Fixture.Template, Key, MakeArrayView(&Argument, 1), Graph, Child) == asEDefinitionResult::Succeeded);
		REQUIRE(Graph->FindType(Key) != nullptr); CHECK(Graph->ValidateFrozenDefinitions());
		CHECK(Fixture.Context->GetIdentityRegistry().ResolveTypeUse(Key, Absent) == asETypeIdentityStatus::InvalidRecord);
	}

	TEST_CASE("AngelscriptCore.Definitions.NativeTemplateMaterialization.UnrelatedCompilationContextCannotMaterializeHostTemplate", "[Definitions][NativeTemplateMaterialization]")
	{
		std::atomic<int32> Calls{0}; TGuardValue<std::atomic<int32>*> Guard(GFactoryCalls, &Calls);
		FFixture Fixture; CHECK(Fixture.Initialize());
		auto Foreign = MakeShared<asCTypeContext, ESPMode::ThreadSafe>(); asCDefinitionGraphLease Graph;
		CHECK(Fixture.Root->MaterializeNativeTemplate(*Fixture.Template, Fixture.InstanceKey, MakeArrayView(&Fixture.Argument, 1), Graph, Foreign) == asEDefinitionResult::ForeignOwner);
		CHECK_FALSE(bool(Graph)); CHECK(Calls.load() == 0);
	}

	TEST_CASE("AngelscriptCore.Definitions.NativeTemplateMaterialization.ConcurrentRequestsPublishOneSharedFrozenInstance", "[Definitions][NativeTemplateMaterialization]")
	{
		std::atomic<int32> Calls{0}; TGuardValue<std::atomic<int32>*> Guard(GFactoryCalls, &Calls);
		FFixture Fixture; CHECK(Fixture.Initialize());
		asCDefinitionGraphLease Graphs[2];
		asEDefinitionResult Results[2] = {asEDefinitionResult::InvalidState, asEDefinitionResult::InvalidState};
		std::thread First([&] { Results[0] = Fixture.Root->MaterializeNativeTemplate(*Fixture.Template, Fixture.InstanceKey, MakeArrayView(&Fixture.Argument, 1), Graphs[0]); });
		std::thread Second([&] { Results[1] = Fixture.Root->MaterializeNativeTemplate(*Fixture.Template, Fixture.InstanceKey, MakeArrayView(&Fixture.Argument, 1), Graphs[1]); });
		First.join(); Second.join();
		CHECK(Results[0] == asEDefinitionResult::Succeeded);
		CHECK(Results[1] == asEDefinitionResult::Succeeded);
		CHECK(Graphs[0].Get() == Graphs[1].Get());
		CHECK(Graphs[0]->IsFrozen());
		CHECK(Calls.load() == 1);
		CHECK(Graphs[0]->GetTypes().Num() == 1);
	}

	TEST_CASE("AngelscriptCore.Definitions.NativeTemplateMaterialization.NestedFactoriesReuseFrozenDependenciesWithinOneCompilationContext", "[Definitions][NativeTemplateMaterialization]")
	{
		std::atomic<int32> Calls{0}; TGuardValue<std::atomic<int32>*> Guard(GFactoryCalls, &Calls);
		FFixture Fixture; CHECK(Fixture.Initialize(&NestedFactory));
		auto Child = MakeShared<asCTypeContext, ESPMode::ThreadSafe>(Fixture.Context->GetOptions(), MakeShared<asCStableIdentityRegistry, ESPMode::ThreadSafe>(Fixture.Context->GetIdentityRegistryOwner()));
		asCDefinitionGraphLease Outer;
		CHECK(Fixture.Root->MaterializeNativeTemplate(*Fixture.Template, Fixture.InstanceKey, MakeArrayView(&Fixture.Argument, 1), Outer, Child) == asEDefinitionResult::Succeeded);
		CHECK(Outer->ValidateFrozenDefinitions()); CHECK(Calls.load() == 2);
		asSStableKey Byte, Key; CHECK(Child->InternPrimitiveTypeUse(asEPrimitiveType::UInt8, Byte) == asETypeIdentityStatus::Succeeded);
		asSStableTypeUseDescriptor Use; Use.Kind = asETypeUseKind::Nominal; Use.Declaration = Fixture.Template->GetStableKey(); Use.Arguments = {Byte};
		CHECK(Child->GetIdentityRegistry().InternTypeUse(Use, Key) == asETypeIdentityStatus::Succeeded);
		auto Argument = Fixture.Root->Primitive(ttUInt8); asCDefinitionGraphLease Nested;
		CHECK(Fixture.Root->MaterializeNativeTemplate(*Fixture.Template, Key, MakeArrayView(&Argument, 1), Nested, Child) == asEDefinitionResult::Succeeded);
		CHECK(Outer->GetDependencies().Contains(Nested.Get())); CHECK(Calls.load() == 2);
		FNativeEngineOwner First, Second; CHECK(First.Ptr->InjectDefinitions(*Outer) == asERegistrationResult::Succeeded);
		CHECK(Second.Ptr->InjectDefinitions(*Outer) == asERegistrationResult::Succeeded);
		CHECK(First.Ptr->FindType(Key) == Nested->FindType(Key)); CHECK(Second.Ptr->FindType(Key) == Nested->FindType(Key));
	}

	TEST_CASE("AngelscriptCore.Definitions.NativeTemplateMaterialization.CyclicFactoryRequestsFailWithoutPublishingPartialDefinitions", "[Definitions][NativeTemplateMaterialization]")
	{
		std::atomic<int32> Calls{0}; TGuardValue<std::atomic<int32>*> Guard(GFactoryCalls, &Calls);
		FFixture Fixture; CHECK(Fixture.Initialize(&CyclicFactory));
		asCDefinitionGraphLease Graph;
		CHECK(Fixture.Root->MaterializeNativeTemplate(*Fixture.Template, Fixture.InstanceKey, MakeArrayView(&Fixture.Argument, 1), Graph) == asEDefinitionResult::Succeeded);
		CHECK(Calls.load() == 1); CHECK(Graph->GetTypes().Num() == 1); CHECK(Graph->ValidateFrozenDefinitions());
		asCDefinitionGraphLease Again;
		CHECK(Fixture.Root->MaterializeNativeTemplate(*Fixture.Template, Fixture.InstanceKey, MakeArrayView(&Fixture.Argument, 1), Again) == asEDefinitionResult::Succeeded);
		CHECK(Graph.Get() == Again.Get()); CHECK(Calls.load() == 1);
	}

	TEST_CASE("AngelscriptCore.Definitions.NativeTemplateMaterialization.RegisteredNativeLayoutIsReadableBeforeFinalization", "[Definitions][NativeTemplateMaterialization]")
	{
		FDetachedDefinitionFixture Fixture; Fixture.Scope = TEXT("native-layout-facts");
		auto* Type = Fixture.DefineType(TEXT("NativeLayoutValue"), TEXT(""), asOBJ_VALUE | asOBJ_POD | asOBJ_APP_CLASS);
		REQUIRE(Type != nullptr);
		asUINT Size = 99, Alignment = 99;
		CHECK_FALSE(Fixture.Set->TryGetNativeLayout(*Type, Size, Alignment));
		CHECK(Size == asUINT(0)); CHECK(Alignment == asUINT(0));
		CHECK(Fixture.Set->SetNativeLayout(*Type, 16, 8) == asEDefinitionResult::Succeeded);
		CHECK(Fixture.Set->TryGetNativeLayout(*Type, Size, Alignment));
		CHECK(Size == asUINT(16)); CHECK(Alignment == asUINT(8));
		CHECK(Fixture.FinalizeAndFreeze());
		CHECK(Fixture.Set->TryGetNativeLayout(*Type, Size, Alignment));
		CHECK(Size == asUINT(16)); CHECK(Alignment == asUINT(8));
	}

}
