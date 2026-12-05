# Material {#Material}

```mermaid
flowchart LR
    Mesh-->Material-->Pass
    CustomGeomertry-->Material
```

- Graphics
- Compute

## MaterialPass

EarlyZやOpaqueなどのまとまりをPassと呼びます。


```cpp
MeshDrawCommand {
    .mesh = mesh,
    .materials = materials,
};

MaterialDrawCommand {
    .material = material,
    .vertices = vertices,
    .indices = indices,
};

DrawCommand {
    .pipeline = pipeline,
    .constants = constants,
    .vertices = vertices,
    .indices = indices,
};
```