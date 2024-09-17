#include "core/PrecompiledHeader.hpp"
#include "Core.hpp"
#include "Config.hpp"
#include "rendering/DisplayManager.hpp"
#include "rendering/CameraManager.hpp"
#include "rendering/ResourceManager.hpp"
#include "rendering/LightManager.hpp"
#include "physics/ProjectileManager.hpp"
#include "physics/PhysicsManager.hpp"
#include "collision/CollisionManager.hpp"
#include "environment/EnvironmentManager.hpp"
#include "environment/ChunkManager.hpp"
#include "core/KeyHandling.hpp"
#include "core/MouseHandling.hpp"
#include "core/InputHandler.hpp"
#include "core/EventManager.hpp"
#include "collision/ContactResolver.hpp"
#include "audio/AudioManager.hpp"
#include "rendering/TextureManager.hpp"
#include "rendering/UniformManager.hpp"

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
EventManager& Events = Core::Events();
UniformManager& Uniform = Core::Uniform();

TextureManager& Core::Textures() {
    static TextureManager instance;
    return instance;
} 

AudioManager& Core::Audio() {
    static AudioManager instance;
    return instance;
}

CollisionManager& Core::Collision() {
    static CollisionManager instance;
    return instance;
}

EnvironmentManager& Core::Environment() {
    static EnvironmentManager instance;
    return instance;
}

ChunkManager& Core::Chunk() {
    static ChunkManager instance;
    return instance;
}

PhysicsManager& Core::Physics() {
    static PhysicsManager instance;
    return instance;
}

ProjectileManager& Core::Projectile() {
    static ProjectileManager instance;
    return instance;
}

LightManager& Core::Light() {
    static LightManager instance;
    return instance;
}

ResourceManager& Core::Resource() {
    static ResourceManager instance;
    return instance;
}

CameraManager& Core::Camera() {
    static CameraManager instance;
    return instance;
}

ContactResolver& Core::Contact() {
    static ContactResolver instance;
    return instance;
}

InputHandler& Core::Input() {
    static InputHandler instance;
    return instance;
}

MouseHandling& Core::Mouse() {
    static MouseHandling instance;
    return instance;
}

KeyHandling& Core::Keyboard() {
    static KeyHandling instance;
    return instance;
}

DisplayManager& Core::Display() {
    static DisplayManager instance;
    return instance;
}

EventManager& Core::Events() {
    static EventManager instance;
    return instance;
}

UniformManager& Core::Uniform() {
    static UniformManager instance;
    return instance;
}