#include "Game.h"

int main( int argc, char** argv ) {

  Game game;
  game.initGL(argc, argv);
  game.run();

  return 0;
}