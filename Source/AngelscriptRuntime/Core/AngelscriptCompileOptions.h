#pragma once

#include "CoreMinimal.h"

#include "AngelscriptCompileOptions.generated.h"

/** Selects how Angelscript binds C++ module APIs */
UENUM(BlueprintType)
enum class EAngelscriptBindingMode : uint8
{
	/** Bind UE reflection types and functions only via runtime reflection */
	Reflection UMETA(DisplayName = "Reflection"),

	/** Bind UHT-generated in-module C++ tables alongside UE reflection (default) */
	UHTGenerated UMETA(DisplayName = "UHT Generated"),
};

/** Selects whether a module collects safe members by default or requires explicit allowlist entries */
UENUM(BlueprintType)
enum class EAngelscriptModuleBindingPolicy : uint8
{
	/** Collect safe UCLASS/USTRUCT methods by default and exclude matched patterns */
	Blacklist UMETA(DisplayName = "Blacklist"),

	/** Deny all symbols by default and emit only explicitly included items */
	Whitelist UMETA(DisplayName = "Whitelist"),
};

/** Selects which build targets include a module's generated bindings */
UENUM(BlueprintType)
enum class EAngelscriptModuleTargetScope : uint8
{
	/** Included in Editor, Game, Client, Server, and Shipping targets */
	Runtime UMETA(DisplayName = "Runtime"),

	/** Included in Editor targets only */
	EditorOnly UMETA(DisplayName = "Editor Only"),
};

/** Selects the maximum C++ member access level eligible for automatic binding */
UENUM(BlueprintType)
enum class EAngelscriptMemberAccess : uint8
{
	/** Bind public members only (default) */
	Public UMETA(DisplayName = "Public"),

	/** Bind public and protected members via derived accessor helpers */
	Protected UMETA(DisplayName = "Public and Protected"),
};

/** Concise build-time switches for Angelscript compilation and binding mode */
UCLASS(Config = AngelscriptCompileOptions, DefaultConfig, meta = (DisplayName = "Angelscript Compile Options"))
class ANGELSCRIPTRUNTIME_API UAngelscriptCompileOptions : public UObject
{
	GENERATED_BODY()

public:
	/** Binding mode controlling whether UHT generates in-module C++ binding tables */
	UPROPERTY(Config, EditAnywhere, Category = "Bindings", Meta = (ConfigRestartRequired = true))
	EAngelscriptBindingMode BindingMode = EAngelscriptBindingMode::UHTGenerated;

	/** Automatically refresh stale module binding caches during UHT runs */
	UPROPERTY(Config, EditAnywhere, Category = "Bindings", Meta = (ConfigRestartRequired = true))
	bool bAutoRefreshBindings = true;

	/** Compile Angelscript automation tests in Editor and Program targets */
	UPROPERTY(Config, EditAnywhere, Category = "Tests", Meta = (ConfigRestartRequired = true))
	bool bCompileAngelscriptTests = false;
};

/** Global binding module list and cross-module 4-layer filter defaults (per-module rules live in [AngelscriptBindings.Module.<Mod>]) */
UCLASS(Config = AngelscriptBindings, DefaultConfig, meta = (DisplayName = "Angelscript Binding Rules"))
class ANGELSCRIPTRUNTIME_API UAngelscriptBindingRules : public UObject
{
	GENERATED_BODY()

public:
	/** Canonical list of modules enabled for UHT-generated in-module bindings */
	UPROPERTY(Config, EditAnywhere, Category = "Modules", Meta = (ConfigRestartRequired = true))
	TArray<FName> BindingModules;

	/** Global header patterns excluded before AST parsing */
	UPROPERTY(Config, EditAnywhere, Category = "Global Filters", Meta = (ConfigRestartRequired = true))
	TArray<FString> ExcludeHeaders;

	/** Global type or namespace patterns pruned at AST record entry */
	UPROPERTY(Config, EditAnywhere, Category = "Global Filters", Meta = (ConfigRestartRequired = true))
	TArray<FString> ExcludeTypes;

	/** Global function patterns (Class::Method or Namespace::Func) excluded across all modules */
	UPROPERTY(Config, EditAnywhere, Category = "Global Filters", Meta = (ConfigRestartRequired = true))
	TArray<FString> ExcludeFunctions;

	/** Global non-UPROPERTY field patterns excluded across all modules */
	UPROPERTY(Config, EditAnywhere, Category = "Global Filters", Meta = (ConfigRestartRequired = true))
	TArray<FString> ExcludeFields;

	/** Global variable/constant patterns excluded across all modules */
	UPROPERTY(Config, EditAnywhere, Category = "Global Filters", Meta = (ConfigRestartRequired = true))
	TArray<FString> ExcludeGlobals;
};
