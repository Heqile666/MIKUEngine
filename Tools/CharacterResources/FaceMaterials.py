"""Map client material instance values to the shared face, eye and hair programs."""

def refine(material, shader_owners, result):
    params = result["parameters"]
    scalars = material["Scalars"]
    colors = material["Colors"]
    shader = result["shader"].rsplit("/", 1)[-1]

    if shader == "Face.hlsl":
        if "LipSpecularPivotV" in scalars:
            params["LipPivot"] = scalars["LipSpecularPivotV"]
            params["LipScale"] = [scalars.get("Lip Specular Width", 1), scalars.get("Lip Specular Height", 1)]
            params["LipRange"] = [scalars.get("Lip Specular Left Max Range", 0.5),
                                  scalars.get("Lip Specular Right Max Range", 0.5)]
            params["LipStrength"] = [scalars.get("Lip Specular Shade Strength", 0),
                                     scalars.get("Lip Specular Light Strength", 0)]
        params["ShadedSpecular"] = scalars.get("SDF Shadow HighLight Intensity Shade", 0.3)
        return

    if shader == "Iris.hlsl":
        # EyeLenses samples its own unshifted diffuse UV. Its parallax belongs to the matcap.
        is_lens = "MIT_EyeLenses" in shader_owners or "CorneaMap" in params
        params["Cornea"] = int(is_lens)
        if is_lens:
            params["ReflectionShade"] = scalars.get("Matcap Intensity Shade", 0)
        else:
            params["ParallaxRadius"] = scalars.get("Radius", 0.4)
            params["ParallaxHardness"] = scalars.get("Hardness", 0.4)
            params["CausticNormal"] = scalars.get("Caustic R NormalIntensity", 1)
        return

    if shader != "Hair.hlsl":
        return
    if shader_owners & {"MI_AlfDefault_C_Hair01_A01", "MI_AlfDefault_C_Hair01_A02"}:
        result["shader"] = "Characters/Alf/Shaders/Hair.hlsl"
        params["BaseNormalDetail"] = scalars["BaseKajiya_ Normal Detail"]
        params["BaseBlend"] = scalars["BaseKajiya Blend Mode"]
        if "Extra SpN Range" in scalars:
            params["ExtraCorrection"] = [scalars["Extra SpN Range"], scalars["Kajiya1 Extra SpNormal Correction Strength"]]
            params["ExtraOffset"] = [colors["Extra SpNormal Offset"][k] for k in "RGB"]
        if result.get("alphaMode") == "BLEND":
            params["ScatterOpacity"] = scalars["Scatter Opacity"]
            # This pass sees the face's screen-space occlusion, not the fringe's.
            # Its own shadowing comes from the light-space and strand masks.
            params.update(EdgeLight=0, CastContact=0, ContourInfluence=0)
            params["BrowTransmission"] = [scalars.get(f"OpacityBrow {side} Opacity Intensity", 0)
                                          for side in ("Light", "Shade")]
        params["StrandCorrection"] = [scalars[f"Kajiya{i} SpNormal Correction Strength"] for i in (1, 2)]
        params["StrandBrighten"] = [scalars["Center_Brighten Strength"],
                                     scalars["Center_Brighten Strength in Shade"]]
        params["StrandDetail"] = [scalars["Center_Brighten Normal Detail"],
                                   scalars["Edge_Brighten Normal Detail"]]
        params["BaseLobe"] = [scalars["BaseKajiya_SpecularShift"], scalars["BaseKajiya Roughness"],
                              scalars["BaseKajiya_Width"], scalars["BaseKajiya_Smooth"]]
        params["BaseHighlightTint"] = [colors["BaseKajiya_Color"][channel] for channel in "RGB"]
    for i, width, smoothness in ((1, "Kajiya1_Total Width", "Kajiya1_Total_Smooth"),
                                 (2, "Kajiya2_Width", "Kajiya2_Smooth")):
        params[f"Band{i}"] = [scalars.get(width, 0.3), scalars.get(smoothness, 1)]
        strengths = []
        for j, layer in enumerate(("Jitter", "Jitter2"), 1):
            prefix = f"Kajiya{i}_{layer}"
            transform = colors.get(prefix + " Tilling&Offset")
            if transform:
                params[f"JitterUV{i}{j}"] = [transform[channel] for channel in "RGBA"]
            bound = "StripeMasks" in params or ("StrandNoise" if j == 1 else "StrandNoise2") in params
            strengths.append(scalars.get(prefix + " Strength", 1) if bound else 0)
        params[f"JitterStrength{i}"] = strengths
    params["BandInner"] = [scalars.get("Kajiya1_Inner Width", 0.3),
                           scalars.get("Kajiya1_Inner Color Smooth", 1)]
    params["LineBand"] = [scalars.get("Lines_Shift", 0), scalars.get("Lines_Width", 0.15),
                          scalars.get("Lines_Smooth", 1)]
