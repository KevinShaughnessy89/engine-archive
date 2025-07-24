#include "Game.hpp"
#include "core/Core.hpp"
#include "core/InputHandler.hpp"

int main( int argc, char** argv ) {

  std::cout << ">>> ENTERED MAIN\n" << std::flush;

  Game game;
  Input.addKeyObserver(&game);
  game.init(argc, argv);
  game.run();

  return 0;
}