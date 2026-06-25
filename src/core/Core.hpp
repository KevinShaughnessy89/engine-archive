#pragma once
#include "core/PrecompiledHeader.hpp"
#include "entt-main/src/entt/entt.hpp"
class AudioManager;
class CollisionManager;
class EnvironmentManager;
class ChunkManager;
class PhysicsManager;
class ProjectileManager;
class LightManager;
class ResourceManager;
class ContactResolver;
class InputHandler;
class MouseHandling;
class KeyHandling;
class DisplayManager;
class Camera;
class EventManager;
class TextureManager;
class ModuleManager;
class EnemyManager;
class WorldObjects;

class Core {
   public:
    Core() {}
    Core& operator=(const Core&) = delete;
    Core(Core&&) = delete;
    Core& operator=(Core&&) = delete;

    // void init();
    static TextureManager& Textures();
    static AudioManager& Audio();
    static CollisionManager& Collision();
    static EnvironmentManager& Environment();
    static ChunkManager& Chunk();
    static PhysicsManager& Physics();
    static ProjectileManager& Projectile();
    static LightManager& Light();
    static ResourceManager& Resource();
    static Camera& Camera();
    static ContactResolver& Contact();
    static InputHandler& Input();
    static MouseHandling& Mouse();
    static KeyHandling& Keyboard();
    static DisplayManager& Display();
    static EventManager& SystemEvent();
    static ModuleManager& Modules();
    static EnemyManager& Enemies();
    static entt::registry& Registry();

};

extern Camera& Camera;
extern CollisionManager& Collision;
extern EnvironmentManager& Environment;
extern ChunkManager& Chunks;
extern PhysicsManager& Physics;
extern ProjectileManager& Projectiles;
extern LightManager& Light;
extern ResourceManager& Resource;
extern ContactResolver& Contact;
extern KeyHandling& Keyboard;
extern MouseHandling& Mouse;
extern InputHandler& Input;
extern DisplayManager& Display;
extern AudioManager& Audio;
extern TextureManager& Textures;
extern EventManager& SystemEvent;
extern ModuleManager& Modules;
extern EnemyManager& Enemies;
extern entt::registry& Registry;