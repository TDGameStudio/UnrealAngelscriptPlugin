#include "TestHarness.h"
#include "Misc/ScopeExit.h"
#include "NativeEngineTestSupport.h"
#include "SourceExecution/NativeSourceExecutionTestSupport.h"
#include "as_builder.h"
#include "as_objecttype.h"
#include "as_scriptengine.h"
#include "frontend/AST/as_type_context.h"
#include "frontend/Compile/as_compilation_session.h"


namespace GenericDefinitionsTestHelpers
{
struct FFixture
{
	TSharedRef<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe> Context = MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe>();
	TUniquePtr<asCDefinitions> Host = MakeUnique<asCDefinitions>();
	asCObjectType* Template = nullptr;
	AS_NAMESPACE_QUALIFIER asSStableKey Declaration;
	bool Initialize(bool Fixed = true)
	{
if (Host->SetIdentityContext(Context) != asEDefinitionResult::Succeeded) return false;
		asSNominalTypeDescriptor Descriptor;
		Descriptor.StableScope = TEXT("generic-host"); Descriptor.Kind = asETypeDeclKind::Struct;
		Descriptor.Name = TEXT("array"); Descriptor.GenericArity = 1;
		if (Context->GetIdentityRegistry().InternNominalType(Descriptor, Declaration) != asETypeIdentityStatus::Succeeded) return false;
		if (Host->CreateObjectType(Declaration, "array", "", asOBJ_VALUE | asOBJ_TEMPLATE, Template) != asEDefinitionResult::Succeeded) return false;
		if (Host->SetTypeDeclarationFacts(*Template, asETypeDeclKind::Struct, 1) != asEDefinitionResult::Succeeded) return false;
		const auto Layout = Fixed ? Host->SetFixedTemplateLayout(*Template, 16, 8) : Host->SetNativeLayout(*Template, 16, 8);
		return Layout == asEDefinitionResult::Succeeded && Host->FinalizeLayouts() == asEDefinitionResult::Succeeded && Host->Freeze() == asEDefinitionResult::Succeeded;
	}
	AS_NAMESPACE_QUALIFIER asSStableKey Use(AS_NAMESPACE_QUALIFIER asEPrimitiveType Primitive)
	{
asSStableKey Argument, Result;
		Context->InternPrimitiveTypeUse(Primitive, Argument);
		asSStableTypeUseDescriptor Descriptor;
		Descriptor.Kind = asETypeUseKind::Nominal; Descriptor.Declaration = Declaration; Descriptor.Arguments.Add(Argument);
		Context->GetIdentityRegistry().InternTypeUse(Descriptor, Result);
		return Result;
	}
	TUniquePtr<asCDefinitions> Draft()
	{
		auto Set = MakeUnique<asCDefinitions>();
		Set->SetIdentityContext(Context);
		Set->AddDependency(Host.Get());
		return Set;
	}
};


TEST_CASE("AngelscriptCore.Definitions.GenericDefinitions.ConcreteArgumentsProduceDistinctActualObjectTypes", "[Definitions][GenericDefinitions]")
{
	FFixture Fixture; CHECK(Fixture.Initialize());
	auto Set = Fixture.Draft();
	asCObjectType* Integers = nullptr; asCObjectType* Floats = nullptr;
	CHECK(Set->CreateTemplateInstance(*Fixture.Template, Fixture.Use(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32), {Set->Primitive(ttInt)}, Integers) == asEDefinitionResult::Succeeded);
	CHECK(Set->CreateTemplateInstance(*Fixture.Template, Fixture.Use(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Float32), {Set->Primitive(ttFloat32)}, Floats) == asEDefinitionResult::Succeeded);
	CHECK((Integers != Floats && Integers->GetStableKey() != Floats->GetStableKey()));
	CHECK(Integers->GetTemplateDefinition() == Fixture.Template);
	CHECK(Integers->templateSubTypes[0].GetTokenType() == ttInt);
	CHECK(Floats->templateSubTypes[0].GetTokenType() == ttFloat32);
	CHECK(Set->FinalizeLayouts() == asEDefinitionResult::Succeeded);
	CHECK(Set->Freeze() == asEDefinitionResult::Succeeded);
	CHECK(Integers->GetSize() == asUINT(16));
	CHECK(Set->ValidateFrozenDefinitions());
}

TEST_CASE("AngelscriptCore.Definitions.GenericDefinitions.TemplateLayoutMustBeExplicitNotGuessedFromOneInstantiation", "[Definitions][GenericDefinitions]")
{
	FFixture Fixture; CHECK(Fixture.Initialize(false));
	auto Set = Fixture.Draft(); asCObjectType* Rejected = nullptr;
	CHECK(Set->CreateTemplateInstance(*Fixture.Template, Fixture.Use(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32), {Set->Primitive(ttInt)}, Rejected) == asEDefinitionResult::IncompleteDefinition);
	CHECK(Rejected == nullptr); CHECK(Set->GetTypes().Num() == 0);
}

TEST_CASE("AngelscriptCore.Definitions.GenericDefinitions.ArgumentKeyMismatchDoesNotPublishASpecialization", "[Definitions][GenericDefinitions]")
{
	FFixture Fixture; CHECK(Fixture.Initialize());
	auto Set = Fixture.Draft(); asCObjectType* Rejected = nullptr;
	CHECK(Set->CreateTemplateInstance(*Fixture.Template, Fixture.Use(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32), {Set->Primitive(ttFloat32)}, Rejected) == asEDefinitionResult::InvalidSignature);
	CHECK(Rejected == nullptr); CHECK(Set->GetTypes().Num() == 0);
}

TEST_CASE("AngelscriptCore.Definitions.GenericDefinitions.RepeatedSpecializationPreservesPointerAndRejectsArgumentMutation", "[Definitions][GenericDefinitions]")
{
	FFixture Fixture; CHECK(Fixture.Initialize());
	auto Set = Fixture.Draft(); asCObjectType* First = nullptr; asCObjectType* Second = nullptr;
	const auto Key = Fixture.Use(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32);
	CHECK(Set->CreateTemplateInstance(*Fixture.Template, Key, {Set->Primitive(ttInt)}, First) == asEDefinitionResult::Succeeded);
	CHECK(Set->CreateTemplateInstance(*Fixture.Template, Key, {Set->Primitive(ttInt)}, Second) == asEDefinitionResult::Succeeded);
	CHECK(First == Second);
	CHECK(Set->AddTemplateArgument(*First, Set->Primitive(ttInt)) == asEDefinitionResult::InvalidState);
	CHECK(Set->GetTypes().Num() == 1);
}

TEST_CASE("AngelscriptCore.Definitions.GenericDefinitions.CorruptFrozenEnvironmentIsRejectedBeforeSourceResolution", "[Definitions][GenericDefinitions]")
{
	FFixture Fixture; CHECK(Fixture.Initialize());
	AS_NAMESPACE_QUALIFIER asCSourceManager Sources;
	AS_NAMESPACE_QUALIFIER asCDiagnosticsEngine Diagnostics(Sources);
	AS_NAMESPACE_QUALIFIER asCCompilationSession Session(Sources, Diagnostics, TEXT("host-validation"), Fixture.Context);
	Fixture.Template->name = "tampered";
	CHECK_FALSE(Session.AddExternalDefinitions(Fixture.Host.Get()));
}

TEST_CASE("AngelscriptCore.Definitions.GenericDefinitions.DetachedBuilderResolvesExplicitAndArrayShorthandToOneConcreteType", "[Definitions][GenericDefinitions]")
{
	FFixture Fixture; CHECK(Fixture.Initialize());
	TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> Sources =
		AngelscriptNativeEngineTest::MakeSourceList(TEXT("Generic.as"), TEXT("class Values { array<int> Explicit; int[] Shorthand; };"));
	asSBuilderOptions Options; Options.StableScope = TEXT("generic-tests"); Options.TypeContext = Fixture.Context; Options.Dependencies.Add(Fixture.Host.Get());
	asCBuilder Builder(Sources, Options);
	CHECK(Builder.RunThrough());
	const asCObjectType* Record = nullptr;
	for (const auto* Type : Builder.GetDefinitions()->GetTypes()) if (Type->name == "Values") Record = static_cast<const asCObjectType*>(Type);
	REQUIRE(Record != nullptr); CHECK(Record->GetPropertyCount() == asUINT(2));
	CHECK(Record->properties[0]->type.GetTypeInfo() == Record->properties[1]->type.GetTypeInfo());
	CHECK(Record->properties[0]->type.GetTypeInfo()->GetDefinitions() == Builder.GetDefinitions());
	CHECK(Builder.GetDefinitions()->GetBoundEngine() == nullptr);
	asCScriptEngine* Engine = static_cast<asCScriptEngine*>(asCreateScriptEngine());
	ON_SCOPE_EXIT { Engine->ShutDownAndRelease(); };
	CHECK(RegisterCompiledDefinitions(*Engine, MoveTemp(Fixture.Host)) == asERegistrationResult::Succeeded);
	CHECK(RegisterCompiledDefinitions(*Engine, Builder) == asERegistrationResult::Succeeded);
	const auto* Concrete = Record->properties[0]->type.GetTypeInfo();
	CHECK(Engine->FindType(Concrete->GetStableKey()) == Concrete);
	CHECK(Engine->FindType("", "array") == Fixture.Template);
}

TEST_CASE("AngelscriptCore.Definitions.GenericDefinitions.TransitiveHostEnvironmentAndNestedTemplateClosersAreRetained", "[Definitions][GenericDefinitions]")
{
	FFixture Fixture; CHECK(Fixture.Initialize());
	auto Intermediate = Fixture.Draft();
	CHECK(Intermediate->FinalizeLayouts() == asEDefinitionResult::Succeeded);
	CHECK(Intermediate->Freeze() == asEDefinitionResult::Succeeded);
	TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> Sources =
		AngelscriptNativeEngineTest::MakeSourceList(TEXT("Nested.as"), TEXT("struct Grid { array<array<int>> Explicit; int[][] Shorthand; };"));
	asSBuilderOptions Options; Options.StableScope = TEXT("nested-tests"); Options.TypeContext = Fixture.Context; Options.Dependencies.Add(Intermediate.Get());
	asCBuilder Builder(Sources, Options);
	CHECK(Builder.RunThrough());
	const asCObjectType* Grid = nullptr;
	for (const auto* Type : Builder.GetDefinitions()->GetTypes()) if (Type->name == "Grid") Grid = static_cast<const asCObjectType*>(Type);
	REQUIRE(Grid != nullptr); CHECK(Grid->GetPropertyCount() == asUINT(2));
	CHECK(Grid->properties[0]->type.GetTypeInfo() == Grid->properties[1]->type.GetTypeInfo());
	const auto* Outer = static_cast<const asCObjectType*>(Grid->properties[0]->type.GetTypeInfo());
	CHECK(Outer->templateSubTypes[0].GetTypeInfo() != nullptr);
	CHECK(Builder.GetDefinitions()->ValidateFrozenDefinitions());
}
}

