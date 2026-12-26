```cpp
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
    for(auto& system : engine.systems) {
        if(system.scope == SystemScope::Engine) {
            system.invoke(engine);
        }
        if(system.world == SystemScope::World) {
            for(auto& world : engineworlds) {
                system.invoke(world);
            }
        }
    }


}



class SystemSet {
public:
    template<class TSystem>
    auto add(StringView name,TSystem);

    void update(Engine& engine,const Vector<SystemPahse>& phases) {
        for(auto phase : phases) {
            for(auto& system : m_systems[phase]) {
                if(system.scope == SystemScope::Engine) {
                    system.invoke(engine);
                }
                if(system.scope == SystemScope::World) {
                    for(auto& world : worlds) {
                        system.invoke(world);
                    }
                }
            }
        }
    }
private:
    using ScopeMap = Map<SystemPhase,System>;
    ScopeMap m_systems;
};


struct Engine {
    using is_system_scope = void;

    void run() {
        while(true) {
            systems.update(*this);
        }
    }


    // リソース
    template<class TResource>
    auto get() -> TResource&;
    template<class TResource,class... TArgs>
    void set(TArgs... args);

    PluginSet   plugins;
    SystemSet   systems;
    WorldSet    worlds;
};
struct World {
    using is_system_scope = void;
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


// Pluginはシステム登録を請け負う
// システムは異なるスコープで登録される
// ※純粋関数であれば
class Plugin {
public:
    virtual void setup(Engine& engine) {}
    virtual void setup(World& world) {
        LOG_INFO(LogPlugin,"Worldが追加されました");
    }
};


// 第一引数がSystemスコープ(Engine)
void UpdateSampleEngine(Engine& engine,EngineTimeManagr& etm) {
    auto now = Time::Now();
    etm.deltaTime = now - etm.time;
    etm.time = now;
}
void UpdateSampleWorld(World& world,EngineTimeManger& etm) {
    auto wtm = world.get<WorldTimeManager>();
    wtm.time += etm.deltaTime * wtm.timeScale;
}
void UpdateSampleEntity(Entity&,const WorldTimeManager& wtm,Transform& transform,const Velocity& velocity) {
    transform.position += wtm.deltaTime * velocity;
}
class SamplePlugin : public Plugin {
public:
    void setup(Engine& engine) {
        engine.systems.add("Sample Engine",UpdateSampleEngine).when(TP_PreUpdate);
        engine.systems.add("Sample World" ,UpdateSampleWorld ).when(TP_Update);
        engine.systems.add("Sample Entity",UpdateSampleEntity).when(TP_PostUpdate).parallel();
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
