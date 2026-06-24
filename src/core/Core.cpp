#include "core/PrecompiledHeader.hpp"
#include "Core.hpp"

#include "Config.hpp"
#include "ai/EnemyManager.hpp"
#include "audio/AudioManager.hpp"
#include "collision/CollisionManager.hpp"
#include "collision/ContactResolver.hpp"
#include "core/EventManager.hpp"
#include "core/InputHandler.hpp"
#include "core/KeyHandling.hpp"
#include "core/ModuleManager.hpp"
#include "core/MouseHandling.hpp"
#include "environment/ChunkManager.hpp"
#include "environment/EnvironmentManager.hpp"
#include "physics/PhysicsManager.hpp"
#include "physics/ProjectileManager.hpp"
#include "rendering/CameraManager.hpp"
#include "rendering/DisplayManager.hpp"
#include "rendering/LightManager.hpp"`
#include "rendering/ResourceManager.hpp"
#include "rendering/TextureManager.hpp"
#include "core/WorldObjects.hpp"

CameraManager& Camera = Core::Camera();
CollisionManager& Collision = Core::Collision();
EnvironmentManager& Environment = Core::Environment();
ChunkManager& Chunks = Core::Chunk();
PhysicsManager& Physics = Core::Physics();
ProjectileManager& Projectiles = Core::Projectile();
LightManager& Light = Core::Light();
ResourceManager& Resource = Core::Resource();
ContactResolver& Contact = Core::Contact();
KeyHandling& Keyboard = Core::Keyboard();
MouseHandling& Mouse = Core::Mouse();
InputHandler& Input = Core::Input();
DisplayManager& Display = Core::Display();
AudioManager& Audio = Core::Audio();
TextureManager& Textures = Core::Textures();
EventManager& CollisionEventManager = Core::CollisionEventManager();
ModuleManager& Modules = Core::Modules();
EnemyManager& Enemies = Core::Enemies();
World& WorldObjects = Core::WorldObjects();

TextureManager& Core::Textures() {
    static TextureManager instance;
    std::cout << "[Core] TextureManager constructed\n";
    return instance;
}

AudioManager& Core::Audio() {
    static AudioManager instance;
    std::cout << "[Core] AudioManager constructed\n";
    return instance;
}

CollisionManager& Core::Collision() {
    static CollisionManager instance;
    std::cout << "[Core] CollisionManager constructed\n";
    return instance;
}

EnvironmentManager& Core::Environment() {
    static EnvironmentManager instance;
    std::cout << "[Core] EnvironmentManager constructed\n";
    return instance;
}

ChunkManager& Core::Chunk() {
    static ChunkManager instance;
    std::cout << "[Core] ChunkManager constructed\n";
    return instance;
}

PhysicsManager& Core::Physics() {
    static PhysicsManager instance;
    std::cout << "[Core] PhysicsManager constructed\n";
    return instance;
}

ProjectileManager& Core::Projectile() {
    static ProjectileManager instance;
    std::cout << "[Core] ProjectileManager constructed\n";
    return instance;
}

LightManager& Core::Light() {
    static LightManager instance;
    std::cout << "[Core] LightManager constructed\n";
    return instance;
}

ResourceManager& Core::Resource() {
    static ResourceManager instance;
    std::cout << "[Core] ResourceManager constructed\n";
    return instance;
}

CameraManager& Core::Camera() {
    static CameraManager instance;
    std::cout << "[Core] CameraManager constructed\n";
    return instance;
}

ContactResolver& Core::Contact() {
    static ContactResolver instance;
    std::cout << "[Core] ContactResolver constructed\n";
    return instance;
}

InputHandler& Core::Input() {
    static InputHandler instance;
    std::cout << "[Core] InputHandler constructed\n";
    return instance;
}

MouseHandling& Core::Mouse() {
    static MouseHandling instance;
    std::cout << "[Core] MouseHandling constructed\n";
    return instance;
}

KeyHandling& Core::Keyboard() {
    static KeyHandling instance;
    std::cout << "[Core] KeyHandling constructed\n";
    return instance;
}

DisplayManager& Core::Display() {
    static DisplayManager instance;
    std::cout << "[Core] DisplayManager constructed\n";
    return instance;
}

EventManager& Core::CollisionEventManager() {
    static EventManager instance;
    std::cout << "[Core] CollisionEventManager constructed\n";
    return instance;
}

ModuleManager& Core::Modules() {
    static ModuleManager instance;
    std::cout << "[Core] ModuleManager constructed\n";
    return instance;
}

EnemyManager& Core::Enemies() {
    static EnemyManager instance;
    std::cout << "[Core] EnemyManager constructed\n";
    return instance;
}

World& Core::WorldObjects() {
    static WorldObjects instance;
    std::cout << "[Core] WorldObjects constructed\n";
    return instance;
}
