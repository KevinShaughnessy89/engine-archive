#include "Core.h"
#include "Config.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/DisplayManager.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/CameraManager.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/ResourceManager.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/LightManager.hpp"
#include "/home/kevinshaughnessy89/engine/src/physics/ProjectileManager.hpp"
#include "/home/kevinshaughnessy89/engine/src/physics/PhysicsManager.h"
#include "/home/kevinshaughnessy89/engine/src/collision/CollisionManager.hpp"
#include "/home/kevinshaughnessy89/engine/src/environment/EnvironmentManager.h"
#include "/home/kevinshaughnessy89/engine/src/environment/ChunkManager.h"
#include "/home/kevinshaughnessy89/engine/src/KeyHandling.h"
#include "/home/kevinshaughnessy89/engine/src/MouseHandling.h"
#include "/home/kevinshaughnessy89/engine/src/InputHandler.h"
#include "/home/kevinshaughnessy89/engine/src/EventManager.h"
#include "/home/kevinshaughnessy89/engine/src/collision/ContactResolver.h"
#include "/home/kevinshaughnessy89/engine/src/audio/AudioManager.h"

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
TextureManager& Texture = Core::Texture();

TextureManager& Core::Texture() {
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

EventManager& Core::Event() {
    static EventManager instance;
    return instance;
}

AudioManager* Core::m_AudioManager = nullptr;
CollisionManager* Core::m_CollisionManager = nullptr;
EnvironmentManager* Core::m_EnvironmentManager = nullptr;
ChunkManager* Core::m_ChunkManager = nullptr;
PhysicsManager* Core::m_PhysicsManager = nullptr;
ProjectileManager* Core::m_ProjectileManager = nullptr;
LightManager* Core::m_LightManager = nullptr;
ResourceManager* Core::m_ResourceManager = nullptr;
CameraManager* Core::m_CameraManager = nullptr;
ContactResolver* Core::m_ContactResolver = nullptr;
KeyHandling* Core::m_KeyHandler = nullptr;
MouseHandling* Core::m_MouseHandler = nullptr;
InputHandler* Core::m_InputHandler = nullptr;
DisplayManager* Core::m_DisplayManager = nullptr;
EventManager* Core::m_EventManager = nullptr;

void Core::init() {
    m_AudioManager = new AudioManager();
    m_CollisionManager = new CollisionManager();
    m_EnvironmentManager = new EnvironmentManager();
    m_ChunkManager = new ChunkManager();
    m_PhysicsManager = new PhysicsManager();
    m_ProjectileManager = new ProjectileManager();
    m_LightManager = new LightManager();
    m_ResourceManager = new ResourceManager();
    m_CameraManager = new CameraManager();
    m_ContactResolver = new ContactResolver();
    m_InputHandler = new InputHandler();
    m_KeyHandler = new KeyHandling();
    m_MouseHandler = new MouseHandling();
    m_DisplayManager = new DisplayManager();
    m_EventManager = new EventManager();
}