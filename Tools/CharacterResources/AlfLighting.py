"""Convert Alf's attribute-page loop from UE centimetres to the Miku portrait stage."""
import json
from math import cos, radians, sin
from pathlib import Path


DATA = json.loads(Path(__file__).with_suffix(".json").read_text(encoding="utf-8"))
# UE socket XYZ corresponds to the portrait head axes up, forward, side.
SDF_DIRECTION_LOCATOR = DATA["SDFDirectionLocator"]


def _axes(rotation, parent_yaw=0):
    """UE FRotator local +X (ray) and +Z (line emitter), expressed in Y-up world space."""
    pitch, yaw, roll = map(radians, (rotation["Pitch"], rotation["Yaw"] + parent_yaw, rotation["Roll"]))
    cp, sp, cy, sy, cr, sr = cos(pitch), sin(pitch), cos(yaw), sin(yaw), cos(roll), sin(roll)
    return [cp * cy, sp, cp * sy], [-cr * sp * cy - sr * sy, cr * cp, cy * sr - cr * sp * sy]


def _rgb(source):
    # FLinearColor::MakeFromColorTemperature, evaluated by CUE4Parse. The
    # sequence's LightColor channels are white. Preserve energy on normalization.
    return DATA["temperatureLinearRGB"][str(source["Temperature"])]


def _energy(source):
    rgb = _rgb(source)
    peak = max(rgb)
    return dict(color=[c / peak for c in rgb], intensity=source["Intensity"] * peak)


def _position(spot):
    # ImportAnimations.import_alf_showcase applies this same translation to
    # the character pelvis and rifle. Both parent transforms have zero rotation.
    x, y, z = (light + local - role + shift for light, local, role, shift in zip(
        DATA["Charlight"], spot["RelativeLocation"], DATA["Actor_Role"], DATA["animationTranslationCm"]))
    return [x / 100, z / 100, y / 100]


def apply_lighting(entities):
    """Update the character lights in place and retain the stage moon, shadow atlas and filtering."""
    key, = [e["components"]["directionalLight"] for e in entities if e["name"] == "Character key"]
    actor = DATA["SequenceLightActor_1"]
    ray, _ = _axes(actor["MainLightDirectionVisComponent"], actor["SceneRootYaw"])
    key.update(direction=[-v for v in ray], **_energy(actor["OverrideMainLightParam"]))
    # The two portrait stages use a 1.22 diffuse/specular contribution to
    # ordinary surfaces. The character shader reads the full key energy.
    key["diffuseScale"] = key["specularScale"] = 1.22 / key["intensity"]

    # Attrs_Loop starts after the last keys in Attrs_Enter_Lighting, so both
    # transforms hold their final values. Preserve the engine's two response models.
    main, = [e for e in entities if e["name"] == "Portrait spotlight"]
    rim, = [e for e in entities if e["name"] in ("Warm side spot", "Cool side spot")]
    rim["name"] = "Cool side spot"
    for name, entity in (("Main", main), ("Rim", rim)):
        source = DATA[name]
        entity["components"]["transform"].update(position=_position(source), rotationDegrees=[0, 0, 0])
        direction, tangent = _axes(source["RelativeRotation"])
        light = entity["components"]["spotLight"]
        light.update(direction=direction, sourceTangent=tangent, range=source["AttenuationRadius"] / 100,
                     angleDegrees=source["OuterConeAngle"], innerAngleDegrees=source["InnerConeAngle"],
                     sourceRadius=source["SourceRadius"] / 100, softSourceRadius=source["SoftSourceRadius"] / 100,
                     sourceLength=source["SourceLength"] / 100, specularScale=source["AffectSpecularScale"],
                     inverseSquaredFalloff=source["bUseInverseSquaredFalloff"], castsShadow=source["CastShadows"],
                     **_energy(source))
        light.pop("falloffExponent", None)
        params = light.setdefault("parameters", {})
        params["excludeWater"] = 1
        params.pop("portraitDistanceCompression", None)
        if name == "Main":
            params["model"] = 1
        else:
            params.pop("model", None)
    return entities


def apply_material_lighting(params, part):
    """Set the two spotlight profiles for Skin, Face and FaceDetails."""
    face = part in ("Face", "FaceDetails")
    for prefix, source in (("Spot", DATA["Main"]), ("Local", DATA["Rim"])):
        rgb = _rgb(source)
        # All three authored rim channels are above the linear sRGB segment.
        tint = [((v / 255 + 0.055) / 1.055) ** 2.4 * c for v, c in zip(source["RimLightColor"], rgb)]
        # The shader multiplies rim by the normalized light intensity, but
        # tint already carries the temperature. Cancel the extra peak factor.
        peak = max(rgb)
        lit = source["RimLightIntensityScaleInLightFace" if face else "RimLightIntensityScaleInLight"]
        params[prefix + "RadianceScale"] = [1, 1, 1]
        params[prefix + "RimTint"] = tint
        params[prefix + "RimBaseMix"] = source["RimLightColorBlend"]
        params[prefix + "RimWidth"] = source["RimLightWidthFace"] if face else 1
        params[prefix + "RimFalloff"] = source["RimLightCutOffFactor"]
        params[prefix + "RimLit"] = lit / peak
        params[prefix + "RimShade"] = source["RimLightIntensityScaleInShadow"] / peak
    return params
