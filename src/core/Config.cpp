#include "Config.hpp"


const std::string Config::modelVertexPath = "rendering/shaders/modelShader.vx";
const std::string Config::modelFragmentPath = "rendering/shaders/modelShader.fg";
const std::string Config::lightVertexPath = "rendering/shaders/lightShader.vx";
const std::string Config::lightFragmentPath = "rendering/shaders/lightShader.fg";
const std::string Config::terrainVertexPath = "rendering/shaders/terrainShader.vx";
const std::string Config::terrainFragmentPath = "rendering/shaders/terrainShader.fg";
const std::string Config::skyVertexPath = "rendering/shaders/skyShader.vx";
const std::string Config::skyFragmentPath = "rendering/shaders/skyShader.fg";
const std::string Config::particleVertexPath = "rendering/shaders/particleShader.vx";
const std::string Config::particleFragmentPath = "rendering/shaders/particleShader.fg";
const std::string Config::ObjectPath = "/home/kevinshaughnessy89/engine/assets/objects.json";
const std::string Config::ProjectilePath = "/home/kevinshaughnessy89/engine/assets/projectiles.json";
const std::string Config::LightPath = "/home/kevinshaughnessy89/engine/assets/lights.json";
const std::string Config::CameraPath = "/home/kevinshaughnessy89/engine/assets/camera.json";
const std::string Config::EnvironmentPath = "/home/kevinshaughnessy89/engine/assets/environment.json";
const int Config::SCREEN_WIDTH = 640;
const int Config::SCREEN_HEIGHT = 480;
const int Config::SCREEN_FPS = 60;
const float Config::GRAVITY = -9.81f;
const float Config::EPSILON = 1 / 1e4;
const float Config::SLEEP_THRESHOLD = 0.1f;
const float Config::FORCE_EPSILON = 1.1f;
const float Config::TORQUE_EPSILON = 1.0f;
const float Config::VELOCITY_EPSILON = 1.5f;
const float Config::ANGULAR_VELOCITY_EPSILON = 0.1f;
const float Config::VELOCITY_CHANGE_EPSILON = 0.2f;
const float Config::VELOCITY_CHANGE_EPSILON_SQUARED = 0.08f;
const float Config::ANGULAR_VELOCITY_CHANGE_EPSILON = 0.1f;