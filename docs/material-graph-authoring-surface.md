# Material Graph Authoring Surface

Status: introduced for live-editor material authoring. Use `author-material --runtime editor --graph-file <json>` or `--graph-json <json>`.

The graph format is intentionally composable instead of style/template based:

```json
{
  "material": {
    "blend_mode": "opaque",
    "shading_model": "default-lit",
    "use_material_attributes": false
  },
  "nodes": [
    {
      "id": "color",
      "type": "VectorParameter",
      "x": -520,
      "y": -120,
      "properties": {
        "parameter_name": "BaseColor",
        "default_value": [0.8, 0.1, 1.0, 1.0]
      }
    }
  ],
  "connections": [
    {
      "from": "color",
      "output": "",
      "to": "root",
      "input": "BaseColor"
    }
  ]
}
```

`type` may be any Unreal Python-exposed material expression class, either as the full class name (`MaterialExpressionCustom`) or the short suffix (`Custom`). Common aliases include `TextureCoordinate`, `WorldPosition`, `Constant`, `ScalarParameter`, `VectorParameter`, `Add`, `Multiply`, `Lerp`, `Dot`, `Floor`, `Frac`, `Abs`, `OneMinus`, `Panner`, `TextureSample`, `MaterialFunctionCall`, and `Custom`.

Connections wire `from` node output pins to either another node input or `to: "root"` for material root inputs such as `BaseColor`, `Roughness`, `Metallic`, `Normal`, `EmissiveColor`, `Opacity`, `OpacityMask`, `WorldPositionOffset`, `AmbientOcclusion`, and `MaterialAttributes`.

Material layer stacks are represented as a graph node, but are constructed through the native live-editor C++ bridge instead of Python property assignment:

```json
{
  "nodes": [
    {
      "id": "stack",
      "type": "MaterialAttributeLayers",
      "properties": {
        "layers": ["/Game/Path/MF_BaseLayer", "/Game/Path/MF_TopLayer"],
        "blends": ["/Game/Path/MF_LayerBlend"]
      }
    }
  ],
  "connections": [
    { "from": "stack", "to": "root", "input": "MaterialAttributes" }
  ]
}
```

The layer-stack node requires at least two material-layer functions and exactly `layers - 1` material-layer-blend functions. The bridge loads every function, verifies its usage kind, builds `FMaterialLayersFunctions` through engine layer-stack helpers, validates root `MaterialAttributes` wiring, and fails before saving on count, kind, load, or stack invariant mismatch.

The CLI preflights malformed JSON, duplicate node IDs, missing node types, and references to unknown node IDs. The live-editor runtime then fails closed on unknown expression classes, property assignment failures, missing texture/function assets, or invalid pin/root wiring. It does not silently ignore graph intent.
