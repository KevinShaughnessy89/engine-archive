renderPath := /home/kevinshaughnessy89/engine/src/rendering/
guiPath := /home/kevinshaughnessy89/engine/src/gui/
physicsPath := /home/kevinshaughnessy89/engine/src/physics/
collisionPath := /home/kevinshaughnessy89/engine/src/collision/
srcPath := /home/kevinshaughnessy89/engine/src/
envPath := /home/kevinshaughnessy89/engine/src/environment/
chPath := /home/kevinshaughnessy89/engine/src/collision/QuickHull/
# PCH settings
PCH_HEADER = $(renderPath)IOpenGL.h
PCH_OBJECT = $(PCH_HEADER).gch

# SOURCES specifies which files to compile as part of the project
SOURCES = $(srcPath)main.cpp $(renderPath)ResourceManager.cpp $(renderPath)Camera.cpp $(renderPath)Display.cpp \
$(renderPath)ShaderProgram.cpp $(renderPath)Model.cpp \
$(renderPath)Mesh.cpp $(physicsPath)GravityForceGenerator.cpp \
$(renderPath)stbi_define.cpp $(physicsPath)PhysicsObject.cpp $(collisionPath)OBB.cpp \
$(srcPath)KeyHandling.cpp \
$(physicsPath)PhysicsManager.cpp $(physicsPath)ObjectForceRegistry.cpp $(collisionPath)Ray.cpp \
$(physicsPath)ProjectileManager.cpp $(physicsPath)Projectile.cpp $(collisionPath)CollisionManager.cpp \
$(renderPath)LightManager.cpp $(renderPath)LightSource.cpp $(srcPath)MouseHandling.cpp \
$(srcPath)Game.cpp $(srcPath)Config.cpp $(srcPath)InputHandler.cpp $(envPath)Terrain.cpp \
$(envPath)EnvironmentManager.cpp $(physicsPath)StaticObject.cpp $(physicsPath)DynamicObject.cpp $(collisionPath)Shape.cpp \
$(collisionPath)Plane.cpp $(physicsPath)PhysicsPropertiesCalculator.cpp $(collisionPath)ContactResolver.cpp \
$(physicsPath)ObjectForceGenerator.cpp \ $(physicsPath)ProjectileForceGenerator.cpp \
$(collisionPath)ConvexHull.cpp $(chPath)QuickHull.cpp $(collisionPath)Triangle.cpp $(envPath)ParticleSystem.cpp \
$(envPath)ChunkManager.cpp

# Generate object file list
OBJS = $(patsubst %.cpp,%.o,$(filter %.cpp,$(SOURCES)))

# Generate dependency file list
DEPS = $(OBJS:.o=.d)

MAKEFLAGS +=
CXX = g++
COMPILER_FLAGS = -w -g -std=c++17 -include $(PCH_HEADER) -MMD -MP # Added -MMD and -MP for dependency generation
LINKER_FLAGS = -lGLEW -lglfw -lGL -lGLU -lassimp
OBJ_NAME = engine

all: $(OBJ_NAME)

$(OBJ_NAME): $(PCH_OBJECT) $(OBJS)
	$(CXX) $(OBJS) $(LINKER_FLAGS) -o $@

$(PCH_OBJECT): $(PCH_HEADER)
	$(CXX) $(COMPILER_FLAGS) -x c++-header $< -o $@

%.o: %.cpp $(PCH_OBJECT)
	$(CXX) $(COMPILER_FLAGS) -c $< -o $@

done: all
	play ~/Downloads/arrow_x.wav

clean:
	rm -f $(OBJS) $(DEPS) $(PCH_OBJECT) $(OBJ_NAME)

.PHONY: all done clean

# Include the dependency files
-include $(DEPS)