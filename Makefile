renderPath := /home/kevinshaughnessy89/engine/src/rendering/
guiPath := /home/kevinshaughnessy89/engine/src/gui/
physicsPath := /home/kevinshaughnessy89/engine/src/physics/
shapesPath := /home/kevinshaughnessy89/engine/src/collision/shapes/
collisionPath := /home/kevinshaughnessy89/engine/src/collision/
srcPath := /home/kevinshaughnessy89/engine/src/
envPath := /home/kevinshaughnessy89/engine/src/environment/
audioPath := /home/kevinshaughnessy89/engine/src/audio/
guiPath := /home/kevinshaughnessy89/engine/src/gui/
chPath := /home/kevinshaughnessy89/engine/src/collision/QuickHull/
geoPath := /home/kevinshaughnessy89/engine/src/collision/shapes/geometry/
contactPath := /home/kevinshaughnessy89/engine/src/collision/shapes/contact/

# PCH settings
PCH_HEADER = $(renderPath)IOpenGL.h
PCH_OBJECT = $(PCH_HEADER).gch

IMGUI_SRCS = /home/kevinshaughnessy89/engine/include/imgui/imgui.cpp \
 /home/kevinshaughnessy89/engine/include/imgui/imgui_demo.cpp \
 /home/kevinshaughnessy89/engine/include/imgui/imgui_draw.cpp \
 /home/kevinshaughnessy89/engine/include/imgui/imgui_tables.cpp \
 /home/kevinshaughnessy89/engine/include/imgui/imgui_widgets.cpp \
 /home/kevinshaughnessy89/engine/include/imgui/backends/imgui_impl_glfw.cpp \
 /home/kevinshaughnessy89/engine/include/imgui/backends/imgui_impl_opengl3.cpp
 
FMOD_DIR = /home/kevinshaughnessy89/engine/fmodstudioapi20223linux/api/core
FMOD_INC = $(FMOD_DIR)/inc
FMOD_LIB = $(FMOD_DIR)/lib/x86_64  # Adjust this for your architecture

# SOURCES specifies which files to compile as part of the project
SOURCES = $(srcPath)main.cpp $(renderPath)ResourceManager.cpp $(renderPath)CameraManager.cpp $(renderPath)DisplayManager.cpp \
$(renderPath)ShaderProgram.cpp $(renderPath)Model.cpp \
$(renderPath)Mesh.cpp $(physicsPath)GravityForceGenerator.cpp \
$(renderPath)stbi_define.cpp $(physicsPath)PhysicsObject.cpp $(shapesPath)OBB.cpp \
$(srcPath)KeyHandling.cpp \
$(physicsPath)PhysicsManager.cpp $(physicsPath)ObjectForceRegistry.cpp $(shapesPath)Ray.cpp \
$(physicsPath)ProjectileManager.cpp $(physicsPath)Projectile.cpp $(collisionPath)CollisionManager.cpp \
$(renderPath)LightManager.cpp $(renderPath)LightSource.cpp $(srcPath)MouseHandling.cpp \
$(srcPath)Game.cpp $(srcPath)Config.cpp $(srcPath)InputHandler.cpp $(envPath)Terrain.cpp \
$(envPath)EnvironmentManager.cpp $(physicsPath)StaticObject.cpp $(physicsPath)DynamicObject.cpp \
$(shapesPath)Plane.cpp $(physicsPath)PhysicsPropertiesCalculator.cpp $(collisionPath)ContactResolver.cpp \
$(physicsPath)ObjectForceGenerator.cpp \ $(physicsPath)ProjectileForceGenerator.cpp \
$(shapesPath)ConvexHull.cpp $(chPath)QuickHull.cpp $(shapesPath)Triangle.cpp $(envPath)ParticleSystem.cpp \
$(envPath)ChunkManager.cpp $(srcPath)Core.cpp $(audioPath)AudioManager.cpp $(IMGUI_SRCS) $(renderPath)Texture.cpp \
$(renderPath)TextureManager.cpp $(renderPath)AssetFilePath.cpp $(guiPath)GUIManager.cpp $(guiPath)MainMenu.cpp \
$(envPath)TerrainTriangleGenerator.cpp $(envPath)TriangleModelGenerator.cpp $(envPath)TerrainGrid.cpp \
$(collisionPath)OctTree.cpp $(shapesPath)AABB.cpp $(shapesPath)CollisionShape.cpp $(shapesPath)Sphere.cpp \
$(geoPath)BoxGeometry.cpp $(geoPath)ConvexGeometry.cpp $(geoPath)GeometryObject.cpp $(geoPath)PlaneGeometry.cpp \
$(geoPath)SphereGeometry.cpp $(geoPath)TriangleGeometry.cpp $(contactPath)ContactDetails.cpp $(contactPath)AABBContactDetails.cpp \
$(contactPath)OBBContactDetails.cpp $(contactPath)PlaneContactDetails.cpp $(contactPath)SphereContactDetails.cpp $(contactPath)TriangleContactDetails.cpp \
$(contactPath)ConvexHullContactDetails.cpp


# Generate object file list
OBJS = $(patsubst %.cpp,%.o,$(filter %.cpp,$(SOURCES)))

# Generate dependency file list
DEPS = $(OBJS:.o=.d)

MAKEFLAGS +=
CXX = g++
COMPILER_FLAGS = -w -g -std=c++17 -include $(PCH_HEADER) -MMD -MP -I$(FMOD_INC) -I./imgui -I./imgui/backends -DIMGUI_IMPL_OPENGL_LOADER_GLEW
LINKER_FLAGS = -lGLEW -lglfw -lGL -lGLU -lassimp -L$(FMOD_LIB) -lfmod -Wl,-rpath,$(FMOD_LIB)

OBJ_NAME = ENGINE_ALPHA_0.1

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