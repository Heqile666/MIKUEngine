{
  "version": 3,
  "source": "../../../Shaders/Lit.hlsl",
  "parameters": [
    {
      "name": "SphereMap",
      "type": "Texture2D"
    },
    {
      "name": "SphereMode",
      "type": "float",
      "default": 2,
      "range": [
        0,
        2
      ]
    },
    {
      "name": "AmbientWeight",
      "type": "float",
      "default": 0.65,
      "range": [
        0,
        2
      ]
    },
    {
      "name": "DiffuseWeight",
      "type": "float",
      "default": 0.35,
      "range": [
        0,
        2
      ]
    }
  ]
}
