#pragma once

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
class CameraManager;
class EventManager;
class TextureManager;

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
    static CameraManager& Camera();
    static ContactResolver& Contact();
    static InputHandler& Input();
    static MouseHandling& Mouse();
    static KeyHandling& Keyboard();
    static DisplayManager& Display();
    static EventManager& Event();

    private:
        // static AudioManager* m_AudioManager;
        // static CollisionManager* m_CollisionManager; 
        // static EnvironmentManager* m_EnvironmentManager; 
        // static ChunkManager* m_ChunkManager; 
        // static PhysicsManager* m_PhysicsManager;
        // static ProjectileManager* m_ProjectileManager;
        // static LightManager* m_LightManager;
        // static ResourceManager* m_ResourceManager;
        // static CameraManager* m_CameraManager;
        // static ContactResolver* m_ContactResolver;
        // static KeyHandling* m_KeyHandler;
        // static MouseHandling* m_MouseHandler;
        // static InputHandler* m_InputHandler;
        // static DisplayManager* m_DisplayManager;
        // static EventManager* m_EventManager;
};

extern CameraManager& Camera;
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
extern EventManager& Event;