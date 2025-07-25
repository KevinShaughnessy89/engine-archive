#include "Game.hpp"
#include "core/Core.hpp"
#include "core/InputHandler.hpp"
#include <ios>

int main( int argc, char** argv ) {

  std::cout << ">>> ENTERED MAIN\n" << std::flush;
  std::ios::sync_with_stdio(false);
  Game game;
  Input.addKeyObserver(&game);
  game.init(argc, argv);
  game.run();

  return 0;
}