renderPath := /home/kevinshaughnessy89/engine/src/rendering/
guiPath := /home/kevinshaughnessy89/engine/src/gui/
physicsPath := /home/kevinshaughnessy89/engine/src/physics/
collisionPath := /home/kevinshaughnessy89/engine/src/collision/
srcPath := /home/kevinshaughnessy89/engine/src/

	#OBJS specifies which files to compile as part of the project
OBJS = $(srcPath)main.cpp $(renderPath)ResourceManager.cpp $(renderPath)Camera.cpp $(renderPath)Display.cpp \
		$(renderPath)IOpenGL.h $(renderPath)ShaderProgram.cpp $(renderPath)Util.cpp \
		$(renderPath)Model.cpp $(renderPath)Mesh.cpp $(renderPath)stb_image.h \
		$(renderPath)stbi_define.cpp $(physicsPath)Object.cpp $(collisionPath)BoundingBox.cpp \
		$(srcPath)KeyHandling.cpp \
		$(physicsPath)PhysicsManager.cpp $(physicsPath)ObjectForceRegistry.cpp $(physicsPath)GravityForceGenerator.h \
		$(physicsPath)ObjectForceGenerator.h $(collisionPath)ObjectContact.cpp $(collisionPath)Ray.cpp $(physicsPath)ProjectileManager.cpp \
		$(physicsPath)Projectile.cpp $(collisionPath)CollisionManager.cpp $(renderPath)LightManager.cpp \
		$(renderPath)LightSource.cpp $(physicsPath)ProjectileForceGenerator.hpp $(srcPath)MouseHandling.cpp \
		$(srcPath)Observer.h


MAKEFLAGS +=

#CC specifies which compiler we're using
CXX = g++

#COMPILER_FLAGS specifies the additional compilation options we're using
# -w suppresses all warnings
COMPILER_FLAGS = -w -std=c++17 # -ggdb3 -Og -fsanitize=null

#LINKER_FLAGS specifies the libraries we're linking against
LINKER_FLAGS = -lGLEW -lglfw -lGL -lGLU -lassimp -g

#OBJ_NAME specifies the name of our exectuable
OBJ_NAME = engine

#This is the target that compiles our executable
all : $(OBJS)
	$(CXX) $(OBJS) $(COMPILER_FLAGS) $(LINKER_FLAGS) -o $(OBJ_NAME)

done : all
	play ~/Downloads/arrow_x.wav
.PHONY: done