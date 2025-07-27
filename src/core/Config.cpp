#include "Config.hpp"


const std::string Config::modelVertexPath = "src/rendering/shaders/modelShader.vx";
const std::string Config::modelFragmentPath = "src/rendering/shaders/modelShader.fg";
const std::string Config::lightVertexPath = "src/rendering/shaders/lightShader.vx";
const std::string Config::lightFragmentPath = "src/rendering/shaders/lightShader.fg";
const std::string Config::terrainVertexPath = "src/rendering/shaders/terrainShader.vx";
const std::string Config::terrainFragmentPath = "src/rendering/shaders/terrainShader.fg";
const std::string Config::skyVertexPath = "src/rendering/shaders/skyShader.vx";
const std::string Config::skyFragmentPath = "src/rendering/shaders/skyShader.fg";
const std::string Config::particleVertexPath = "src/rendering/shaders/particleShader.vx";
const std::string Config::particleFragmentPath = "src/rendering/shaders/particleShader.fg";
const std::string Config::blurVertexPath = "src/rendering/shaders/passThrough.vx";
const std::string Config::blurFragmentPath = "src/rendering/shaders/blur.fg";
const std::string Config::combineVertexPath = "src/rendering/shaders/passThrough.vx";
const std::string Config::combineFragmentPath = "src/rendering/shaders/combine.fg";
const std::string Config::extractBrightFragmentPath = "src/rendering/shaders/extractBright.fg";
const std::string Config::extractBrightVertexPath = "src/rendering/shaders/passThrough.vx";
const std::string Config::passThroughFragmentPath = "src/rendering/shaders/passThrough.fg";
const std::string Config::passThroughVertexPath = "src/rendering/shaders/passThrough.vx";
const std::string Config::ObjectPath = "assets/objects.json";
const std::string Config::ProjectilePath = "assets/projectiles.json";
const std::string Config::LightPath = "assets/lights.json";
const std::string Config::CameraPath = "assets/camera.json";
const std::string Config::EnvironmentPath = "assets/environment.json";
const std::string Config::ProjectRootDir = "/home/kevin-shaughnessy/Projects/engine";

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