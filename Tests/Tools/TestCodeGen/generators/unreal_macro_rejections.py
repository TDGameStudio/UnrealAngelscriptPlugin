"""Offline generator for UnrealMacroRejections (G2, GeneratedUE).

Covers macro/specifier/metadata rejection matrix across UCLASS, USTRUCT, UENUM, UPROPERTY,
UFUNCTION, UMETA, retired `asset` syntax, and invalid annotation placements.
"""

from __future__ import annotations

from .common import NegativeCase, ThemeOutput


def _build_rejections() -> list[NegativeCase]:
    raw: list[tuple[str, str, str]] = [
        ("rej-ustruct-on-class", "USTRUCT on UObject class.", "USTRUCT()\nclass UBadStructCls : UObject {}"),
        ("rej-uenum-on-struct", "UENUM on struct.", "UENUM()\nstruct FBadEnumStruct { int32 X; }"),
        ("rej-uclass-on-enum", "UCLASS on enum.", "UCLASS()\nenum EBadClassEnum { A }"),
        ("rej-uclass-no-uobject-base", "UCLASS class not inheriting UObject.", "UCLASS()\nclass UNoBase {}"),
        ("rej-uprop-on-plain-class", "UPROPERTY inside non-UCLASS/USTRUCT.", "class Plain { UPROPERTY() int32 X; }"),
        ("rej-ufunc-on-plain-class", "UFUNCTION inside non-UCLASS.", "class Plain { UFUNCTION() void F() {} }"),
        ("rej-ufunc-on-ustruct", "UFUNCTION inside USTRUCT.", "USTRUCT()\nstruct FBadFnStruct { UFUNCTION() void F() {} }"),
        ("rej-retired-asset-syntax", "Retired asset declaration syntax.", "asset MyAsset of UDataAsset {}"),
        ("rej-duplicate-uclass", "Duplicate UCLASS macro on single class.", "UCLASS()\nUCLASS()\nclass UDupCls : UObject {}"),
        ("rej-duplicate-uprop", "Duplicate UPROPERTY macro on single field.", "UCLASS()\nclass UDupProp : UObject { UPROPERTY() UPROPERTY() int32 X; }"),
        ("rej-duplicate-ufunc", "Duplicate UFUNCTION macro on single method.", "UCLASS()\nclass UDupFunc : UObject { UFUNCTION() UFUNCTION() void F() {} }"),
        ("rej-malformed-meta-empty", "Malformed Meta=() without closing paren.", "UCLASS(Meta = (DisplayName = \"A\"\nclass UBadMeta : UObject {}"),
        ("rej-uprop-rep-conflict", "Conflicting Replicated and NotReplicated.", "UCLASS()\nclass URepConf : UObject { UPROPERTY(Replicated, NotReplicated) int32 X; }"),
        ("rej-uprop-bp-rw-ro-conflict", "Conflicting BlueprintReadWrite and BlueprintReadOnly.", "UCLASS()\nclass UBpConf : UObject { UPROPERTY(BlueprintReadWrite, BlueprintReadOnly) int32 X; }"),
        ("rej-uprop-hidden-rw-conflict", "Conflicting BlueprintHidden and BlueprintReadWrite.", "UCLASS()\nclass UHidConf : UObject { UPROPERTY(BlueprintHidden, BlueprintReadWrite) int32 X; }"),
        ("rej-uprop-rep-using-missing", "ReplicatedUsing naming missing callback.", "UCLASS()\nclass URepMiss : UObject { UPROPERTY(ReplicatedUsing = OnRep_Missing) int32 X; }"),
        ("rej-ufunc-client-server-conflict", "Conflicting Client and Server RPC specifiers.", "UCLASS()\nclass URpcConf : AActor { UFUNCTION(Client, Server) void BadRpc() {} }"),
        ("rej-ufunc-pure-rpc-conflict", "BlueprintPure combined with NetMulticast RPC.", "UCLASS()\nclass URpcPure : AActor { UFUNCTION(BlueprintPure, NetMulticast) void BadRpc() {} }"),
        ("rej-uclass-access-ann", "Annotation placed on access policy.", "UCLASS()\nclass UAccAnn : UObject { UPROPERTY() access P = class; }"),
        ("rej-dangling-uprop", "Dangling UPROPERTY before semicolon.", "UCLASS()\nclass UDang : UObject { UPROPERTY() ; }"),
    ]
    return [NegativeCase(tag, summary, src, extra_topics=("MacroRejection",)) for tag, summary, src in raw]


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="UnrealMacroRejections",
        summary="UE reflection macro, specifier conflict, placement, and retired syntax rejection matrix.",
        compile_fail_cases=_build_rejections(),
        domain_topic="GeneratedUE",
    )
