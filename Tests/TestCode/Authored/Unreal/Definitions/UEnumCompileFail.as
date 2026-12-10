/**
 * @summary Migrated Definitions UEnumCompileFail scenarios (2 cases).
 * @topic Unreal, Definitions, GameTest, CompileFail
 */

/**
 * @begin u-enum-bitflags-specifier-rejected
 * @summary UENUM(Bitflags) is not a supported specifier, so this program is rejected. This file is the illegal program itself; do not rewrite Bitflags as meta, since the unknown specifier is the point.
 */
// Attempt to declare an enum with the unsupported Bitflags specifier.
UENUM(Bitflags)
enum EUnsupportedBitflagsSpecifier
{
	FlagA = 1,
	FlagB = 2
}
/** @end */

/**
 * @begin u-enum-invalid-diagnostics
 * @summary A UPROPERTY default that names a missing enumerator is rejected. This file is the illegal program itself; do not replace MissingOption with a real enumerator, since the missing name is the point.
 */
UENUM()
enum EInvalidAssignmentEnum
{
	OptionA,
	OptionB
}

// An actor whose property default names an enumerator that does not exist.
UCLASS()
class ACoverageUEnumInvalidDiagnosticsActor : AActor
{
	UPROPERTY()
	EInvalidAssignmentEnum Value = EInvalidAssignmentEnum::MissingOption;
}
/** @end */
