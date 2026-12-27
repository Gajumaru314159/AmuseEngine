```cpp
using World  = flecs::world;
using Entity = flecs::entity;

void main() {
    Engine engine;
    engine.plugins.add<SamplePlugin>();
    return engine.run();
}

void sample(Engine& engine) {

    // World作成とアクセス
    WorldId wid = engine.worlds.create();
    World& world = engine.worlds[wid];
    if(World* world = engine.worlds.find(wid)) {}

    // Worldイテレート
    for(auto& world: engine.worlds) {
        world.get<WorldInfo>().name;
    }

    // Entity
    auto entity = world.spawn(
        Component0{ .value = 1 },
        Component1{ .value = 2 }
    );
    entity.get<Component0>();
    entity.remove<Component0>();
    entity.find<Component0>();


    // ECS
    for(auto [entity,transform] : world.view<Entity,Transform>()) {
        // Entityは64bit整数で上位16bitはWorldId、中位8bitはバージョン、下位40bitはEntityId、つまりWorldを参照できる
        entity.world();

        // Worldを参照できるのでComponentの参照もできる
        auto& mesh = entity.get<Mesh3D>();
        mesh.asset;
    }

    // System
    for(auto& world : engine.worlds) {
        world.progress();
    }

}



struct Engine {

    void run() {
        while(true) {
            for(auto& world : worlds) {
                world.progress();
                // extract?
            }
        }
    }


    // リソース
    template<class TResource>
    auto get() -> TResource&;
    template<class TResource,class... TArgs>
    void set(TArgs... args);

    PluginSet   plugins;
    WorldSet    worlds;
};
struct World {
    const Entity self;

    // リソース(selfに登録される)
    template<class TResource>
    auto get() -> TResource&;
    template<class TResource,class... TArgs>
    void set(TArgs... args);
    // エンティティ
    template<class... TComponents>
    auto spawn(TCompoennts...) -> Entity;
    bool destroy(Entity);
    // コンポーネント
    template<class TComponent> auto get(Entity) -> TComponent&;
    template<class TComponent> void add(Entity) -> TComponent&;
    template<class TComponent> void remove(Entity);
};
class WorldSet {
public:
    WorldId create() {
        auto& world = m_worlds.emplace_back();
        
        // 共通セットアップ
        auto Update = world.entity().add(flecs::Phase);

        // システム登録
        for(auto& plugin:m_engine.plugins) {
            plugin->setup(world);
        }
    }
private:
    Engine& m_engine;
    Map<WorldId,World> m_worlds;
};

// Pluginはシステム登録を請け負う
// システムは異なるスコープで登録される
// ※純粋関数であれば
class Plugin {
public:
    virtual void setup(Engine& engine) {}
    virtual void setup(World& world) {
        LOG_INFO(LogPlugin,"Worldが追加されました");
        world.system("Sample Engine",UpdateSampleEngine).when(TP_PreUpdate);
    }
};
class PluginSet {
public:
    template<class T>
    void add() {
        m_plugins[Type::Get<T>()] = std::make_unique<T>();
        // 起動中の更新であればWorldに対する再setupが必要
    }
private:
    Engine& m_engine;
    Map<Type,UPtr<Plugin>> m_plugins:
};


// 第一引数がSystemスコープ(Engine)
void UpdateEngineTime(EngineTime& engineTime) {
    auto now = Time::Now();
    engineTime.deltaTime = now - engineTime.time;
    engineTime.time = now;
}
void UpdateWorldTime(WorldTime& worldTime,const EngineTime& engineTime) {
    worldTime.time += engineTime.deltaTime * worldTime.timeScale;
}
void UpdateVelocity(const WorldTimeManager& wtm,Transform& transform,const Velocity& velocity) {
    transform.position += wtm.deltaTime * velocity;
}
class SamplePlugin : public Plugin {
public:
    void setup(Engine& engine) {
        // 内部的にreadとwriteを解決
        engine.systems.add("Sample Engine",UpdateSampleEngine).when(TP_PreUpdate);
        engine.systems.add("Sample World" ,UpdateSampleWorld ).when(TP_Update);
        engine.systems.add("Sample Entity",UpdateSampleEntity).when(TP_PostUpdate).parallel();
    }
    void setup(World& world) {

        // EngineScopeが指定されたComponentはMainWorldのみで追加可能
        // MainWorld以外のTaskでは実行されない
        // リソース異存がなくてもEngine
        world.component<EngineTime>().add(EngineScope);
        // WorldScopeが指定されたComponentはflecs::Singleton相当
        // Worldごとに固有なリソースとなる
        world.component<WorldTime>().add(WorldScope);

        world.system("Engine Time System",UpdateWorldTime).kind(TP_BeginUpdate);
        world.system("World Time System",UpdateWorldTime).kind(TP_BeginUpdate).read<EngineTime>();
        world.system("Velocity System",UpdateVelocity).kind(TP_Update);


        // メイン
        if(world.has<MainWorldTag>()) {
            world.system("Sample Engine",UpdateSampleEngine).when(TP_PreUpdate);
        } 
        
        // Viewport SubEditor
        if(world.has<EditorWorldTag>()) {
        }
        
        // Runtime PIE 
        if(world.has<RuntimeWorldTag>()) {
            world.system("Sample World" ,UpdateSampleWorld ).when(TP_Update);
            world.system("Sample Entity",UpdateSampleEntity).when(TP_PostUpdate).parallel();
        }
    }
};


// Worldを追加する例
void UpdateWorldManager(Engine& engine,const Input& input) {
    if(input.getPressed(Key::W)) {
        engine.worlds.create();
    }
}

```

| Scope  | Respirce       |
| ------ | -------------- |
| Engine | EngineResource |
| World  | WorldResource  |
| Entity | Component      |
