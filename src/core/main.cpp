#include "Game.hpp"

int main( int argc, char** argv ) {

  Game game;
  game.init(argc, argv);
  game.run();

  return 0;
}