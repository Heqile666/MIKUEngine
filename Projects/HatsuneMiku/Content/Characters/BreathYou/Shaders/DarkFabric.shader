{
  "version": 3,
  "source": "../../../Shaders/Toon.hlsl",
  "parameters": [
    {
      "name": "ToonRamp",
      "type": "Texture2D"
    },
    {
      "name": "UseRamp",
      "type": "float",
      "default": 1,
      "range": [
        0,
        1
      ]
    },
    {
      "name": "SphereMap",
      "type": "Texture2D"
    },
    {
      "name": "SphereMode",
      "type": "float",
      "default": 0,
      "range": [
        0,
        2
      ]
    },
    {
      "name": "ToonShade",
      "type": "float3",
      "default": [
        0.5,
        0.54,
        0.64
      ],
      "color": true
    },
    {
      "name": "ToonThreshold",
      "type": "float",
      "default": 0.08,
      "range": [
        -1,
        1
      ]
    },
    {
      "name": "ToonFeather",
      "type": "float",
      "default": 0.012,
      "range": [
        0.001,
        0.5
      ]
    }
  ]
}
