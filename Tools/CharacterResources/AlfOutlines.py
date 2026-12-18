"""Resolve the bCastOutline sections of Alf's showcase against the PC outline pass."""

import json

from AlfLighting import SDF_DIRECTION_LOCATOR


# The first field identifies the portrait pass state. The second is the actual
# SM6 outline pixel program from this slot's material shader map.
PROFILES = {
    "C_Body01_A":   ("Headdress", "69ECF044ACCD1483730AFC9617C916B70863CB13"),
    "C_Body01_B01": ("Headdress", "ACDC5E89CF05FEDC6804D45B846A8C73B03D9E24"),
    "C_Body01_B02": ("Stockings", "1B1208E3D4D9DA65C1BC12654764F775528EAC43"),
    "C_Body01_B03": ("Headdress", "ACDC5E89CF05FEDC6804D45B846A8C73B03D9E24"),
    "C_Hat01_A":    ("Headdress", "69ECF044ACCD1483730AFC9617C916B70863CB13"),
    "C_Skin01_A":   ("Skin", "E4E2ECF1480A5AB7927DC43674EAED1A5E3CD48A"),
    "U_Face01_A":   ("Face", "8962F520C1A9129DCA78FA13F9C1EF7DA89AFF6F"),
    "U_Special01_A": ("FaceDetails", "8962F520C1A9129DCA78FA13F9C1EF7DA89AFF6F"),
    "C_Hair01_A01": ("Hair", "D8307C1695961840502B4F3EBA8CFB32B69E0DEB"),
    "C_Hair01_A02": ("Bangs", "84F89CB66CBDE072C6DDFDF0CF9CB14CCC6E9881"),
    "C_Rifle01_A": ("HandProps", "1ACF52C5C2437CDEABBBF3499BF40A8C9569CA86"),
    "C_Rifle01_B": ("HandProps", "DA7D16C56BD84927AD7BC6F5AFEAD959D8C78F42"),
    "C_Rifle01_C": ("Lens", "123DD996D0F04D908F0544A66ED25999E7417816"),
}


# PortAlfOutlines.py verifies the two shared layouts over the full decompiled
# programs. Their only changes are scalar locations in the material buffer.
GENERATED = {
    PROFILES["C_Body01_A"][1]: "Generated/ClothOutline.hlsl",
    PROFILES["C_Body01_B01"][1]: "Generated/ClothOutline.hlsl",
    PROFILES["C_Body01_B02"][1]: "Generated/StockingsOutline.hlsl",
    PROFILES["C_Rifle01_A"][1]: "Generated/RifleOutline.hlsl",
    PROFILES["C_Rifle01_B"][1]: "Generated/RifleOutline.hlsl",
    PROFILES["C_Hair01_A01"][1]: "Generated/RearHairOutline.hlsl",
    PROFILES["C_Rifle01_C"][1]: "LensOutline.hlsl",
}


def outline_material(content, archive, slot, source, head):
    kind, program = PROFILES[slot.removeprefix("MI_AlfDefault_")]
    if program not in archive.pass_programs(slot, "PCD3D_SM6", "BAE54E68272F896E"):
        raise ValueError(f"Missing outline permutation for {slot}: {program}")
    family = "Cinderella" if kind in ("HandProps", "Lens") else "Feisi"
    template = "HandProps" if kind == "Lens" else kind
    path = content / f"Characters/{family}/Materials/{template}Outline.mat"
    profile = json.loads(path.read_bytes())
    shader = f"Characters/Alf/Shaders/{GENERATED[program]}" if program in GENERATED else profile["shader"]
    settings = profile["parameters"]
    params = {k: settings[k] for k in ("OutlineSettings", "DitherNoise", "StreakMasks") if k in settings}
    # All surface textures come from the slot being outlined. The two
    # shared screenspace noise and streak textures belong to the stage.
    params["BaseColorMap"] = source["BaseColorMap"]
    if kind in ("Face", "FaceDetails"):
        params.update({k: head[k] for k in ("HeadUpLocal", "HeadForwardLocal", "HeadSideLocal")})
        params.update(SDFDirectionLocator=SDF_DIRECTION_LOCATOR, DirectionControl=settings["DirectionControl"],
                      ShadingMasks=source["FaceShadow"], SideMask=source["FaceOcclusion"],
                      DetailMask=source["FaceSpecular"], MouthMasks=source["LightingMask"])
    elif kind in ("Hair", "Bangs"):
        params.update(HeadOrigin=head["HeadOrigin"], HeadUp=head["HeadUpLocal"], HeadForward=head["HeadForwardLocal"],
                      HeadRight=head["HeadSideLocal"], NormalMap=source["NormalMap"],
                      ShadingMask=source["LightingMask"], LayerMasks=source["HairMask"])
    elif kind == "Stockings":
        params.update({k: source[k] for k in ("SurfaceMasks", "NormalMap", "RegionMasks", "DetailMask")})
    elif kind == "Lens":
        # The original lens outline has no texture samples and writes zero RGB.
        return dict(version=1, shader=shader,
                    parameters=dict(OutlineSettings=settings["OutlineSettings"]), renderState=profile["renderState"])
    else:
        params.update(SurfaceMasks=source["MaterialMap"], NormalMap=source["NormalMap"])
        if kind == "Skin":
            params.update(RegionMasks=source["LightingMask"], DetailMasks=source["WetMask"])
        elif kind != "HandProps":
            params.update(RegionMasks=source["WetMask"], DetailMask=source["LightingMask"])
    return dict(version=1, shader=shader, parameters=params, renderState=profile["renderState"])
