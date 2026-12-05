```cpp
// インスタンス描画する1つの院スタンス
struct Instance {
    Matrix  matrix;
    Color   color;
};
// カリング単位
struct Cull {
    AABB    aabb;
};
// 1回のインスタンシング描画単位
struct Primitive {
    Bounds  bounds;
    Range   instances;
};


struct StaticMesh {
    s32 cull;
    s32 transform;
};
struct InstancedStaticMesh {
    s32 cull;
    Vector<Instance> transforms;
};
struct DynamicInstancedStaticMesh {
    Vector<s32> cull;
    Vector<s32> transforms;
};

```

- カリング
- インスタンス
