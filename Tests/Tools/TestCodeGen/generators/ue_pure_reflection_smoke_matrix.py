"""Offline generator for UePureReflectionSmokeMatrix (G9, GeneratedUE).

Covers stateless pure reflection smoke subsets:
- UKismetSystemLibrary (`IsValid`, `IsValidClass`, `GetEngineVersion`,
  `GetBuildConfiguration`, `GetGameName`, `NormalizeFilename`, `ConvertToRelativePath`,
  `GetSoftObjectPath`, `GetSoftClassPath`).
- UAIBlueprintHelperLibrary (`IsValidAILocation`, `IsValidAIDirection`, `IsValidAIRotation`).
"""

from __future__ import annotations

from .common import PositiveCase, PositiveGroup, ThemeOutput


def _build_kismet_system_pure_group() -> PositiveGroup:
    cases = (
        PositiveCase(
            "KismetSystemValidityAndMetadata",
            """\
int KismetSystemValidityAndMetadata()
{
\tUObject NullObj = nullptr;
\tif (UKismetSystemLibrary::IsValid(NullObj)) return 1;
\tif (!UKismetSystemLibrary::IsValid(GetTransientPackage())) return 2;

\tUClass NullCls = nullptr;
\tif (UKismetSystemLibrary::IsValidClass(NullCls)) return 3;
\tif (!UKismetSystemLibrary::IsValidClass(UObject::StaticClass())) return 4;

\tif (UKismetSystemLibrary::GetEngineVersion().IsEmpty()) return 5;
\tif (UKismetSystemLibrary::GetBuildConfiguration().IsEmpty()) return 6;
\tif (UKismetSystemLibrary::GetGameName().IsEmpty()) return 7;
\treturn 0;
}""",
            "0",
        ),
        PositiveCase(
            "KismetSystemPathAndSoftPathHelpers",
            """\
int KismetSystemPathAndSoftPathHelpers()
{
\tFString Norm = UKismetSystemLibrary::NormalizeFilename("Dir\\\\Sub\\\\Asset.uasset");
\tif (Norm != "Dir/Sub/Asset.uasset") return 1;

\tFString Rel = UKismetSystemLibrary::ConvertToRelativePath("Dir/Sub/Asset.uasset");
\tif (Rel.IsEmpty()) return 2;

\tFSoftObjectPath ObjPath = UKismetSystemLibrary::GetSoftObjectPath(GetTransientPackage());
\tif (ObjPath.ToString().IsEmpty()) return 3;

\tFSoftClassPath ClsPath = UKismetSystemLibrary::GetSoftClassPath(UObject::StaticClass());
\tif (ClsPath.ToString().IsEmpty()) return 4;
\treturn 0;
}""",
            "0",
        ),
    )
    return PositiveGroup(
        version_tag="kismet-system-library-pure-subset",
        summary="UKismetSystemLibrary object/class validity, engine/build/game metadata, path normalization, and soft-path queries.",
        cases=cases,
        extra_topics=("KismetSystem", "ReflectionSmoke"),
    )


def _build_ai_helper_validation_group() -> PositiveGroup:
    cases = (
        PositiveCase(
            "AIBlueprintHelperValidationPredicates",
            """\
int AIBlueprintHelperValidationPredicates()
{
\tif (!UAIBlueprintHelperLibrary::IsValidAILocation(FVector(100.0, 200.0, 50.0))) return 1;
\tif (!UAIBlueprintHelperLibrary::IsValidAIDirection(FVector(1.0, 0.0, 0.0))) return 2;
\tif (!UAIBlueprintHelperLibrary::IsValidAIRotation(FRotator(0.0, 45.0, 0.0))) return 3;
\treturn 0;
}""",
            "0",
        ),
    )
    return PositiveGroup(
        version_tag="ai-blueprint-helper-validation",
        summary="UAIBlueprintHelperLibrary IsValidAILocation, IsValidAIDirection, and IsValidAIRotation pure reflection checks.",
        cases=cases,
        extra_topics=("AIHelper", "ReflectionSmoke"),
    )


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="UePureReflectionSmokeMatrix",
        summary="Stateless pure UKismetSystemLibrary and UAIBlueprintHelperLibrary reflection smoke coverage matrix.",
        positive_groups=[
            _build_kismet_system_pure_group(),
            _build_ai_helper_validation_group(),
        ],
        domain_topic="GeneratedUE",
    )
