"""Resolve Alf's model slots before scene loading. Keep lighting inputs and pass state separate."""
import json
from AlfLighting import SDF_DIRECTION_LOCATOR, apply_material_lighting
from PortAlfIris import iris_material


FACIAL = {"C_Skin01_A": "Skin", "U_Face01_A": "Face", "U_Special01_A": "FaceDetails",
          "C_Face01_A": "Face", "C_Special01_A": "FaceDetails"}

# The nearest surface in the prepass and the ordering inside CartoonBasePass
# are independent. Keep the same state pairs used by the captured portrait.
LAYERS = {
    "C_Body01_A": "Dress", "C_Body01_B01": "SkirtShoes", "C_Body01_B02": "Stockings",
    "C_Body01_B03": "SkirtShoes", "C_Hat01_A": "Headdress", "U_Pupil01_A": "Iris",
    "C_Hair01_A01": "Hair", "C_Hair01_A02": "Bangs",
}


def portrait_layer(content, kind, surface, head):
    if kind == "Iris":
        return iris_material(content, surface, head)
    captured = json.loads((content / f"Characters/Feisi/Materials/{kind}.mat").read_bytes())
    instance = dict(surface, renderState=captured["renderState"])
    if kind == "Stockings":
        params = {k: v for k, v in captured["parameters"].items()
                  if k.startswith(("Spot", "Local", "Reflection")) or k in ("EnvironmentBRDF", "FogHeight", "CastBias")}
        apply_material_lighting(params, kind)
        params.update(surface["parameters"], ProbeCenter=head["ModelCenter"])
        instance["parameters"] = params
    if kind in ("Hair", "Bangs", "BangsTransmission"):
        instance["alphaMode"] = captured.get("alphaMode", "OPAQUE")
        instance.pop("alphaCutoff", None)
    return instance


def portrait_skin(content, part, source, head, binding):
    material = json.loads((content / f"Characters/Feisi/Materials/{part}.mat").read_bytes())
    if material["shader"] != "Shaders/Surfaces/Portrait/" + binding["entry"]:
        raise ValueError(f"Mismatched portrait shader for {part}")
    # Only the lighting profile, probe, dither and pass settings belong to the set.
    # In particular, face shadow anchors are points in a specific character's mesh.
    params = {k: v for k, v in material["parameters"].items()
              if k.startswith(("Spot", "Local", "Reflection")) or k in
              ("EnvironmentBRDF", "FogHeight", "DitherNoise", "SkyTint", "RimTint", "RimEnergy",
               "CastBias", "IrradianceTint", "BloomResponse")}
    apply_material_lighting(params, part)
    params["BaseColorMap"] = source["BaseColorMap"]
    if part == "Skin":
        params.update(HeadCenter=head["HeadOrigin"], HeadAxis=head["HeadForwardLocal"],
                      ProbeCenter=head["ModelCenter"], NormalMap=source["NormalMap"],
                      SurfaceMasks=source["MaterialMap"], ScatteringMasks=source["LightingMask"])
    else:
        params.update(**head, FaceShadowAnchors="Characters/Alf/Textures/Face_ShadowAnchors.dds",
                      SDFDirectionLocator=SDF_DIRECTION_LOCATOR,
                      DirectionControl=[1, 0] if part == "Face" else [0, 1],
                      MouthMasks=source["LightingMask"],
                      DirectionMask=source["FaceShadow"], SideMask=source["FaceOcclusion"],
                      DetailMask=source["FaceSpecular"])
        params.update(binding["parameters"])
        if part == "Face":
            params["TransparentMask"] = source["ExpressionMask"]
    material["parameters"] = params
    return material
