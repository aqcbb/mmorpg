#include "command/commands/HelpCommand.h"
#include <iostream>

void HelpCommand::execute() {
    std::cout << "\n\tHELP: AVAILABLE COMMANDS\n";
    std::cout << "  create unit <type> at <x>,<y>   (infantry, scout, tank, worker, medic, archer, mage)\n";
    std::cout << "  move unit <id> to <x>,<y>\n";
    std::cout << "  attack unit <id> target <id>\n";
    std::cout << "  build <type> at <x>,<y>         (barracks, powerplant, laboratory, warehouse, hospital)\n";
    std::cout << "  produce <type> in <buildingId>\n";
    std::cout << "  collect unit <id> at <x>,<y>\n";
    std::cout << "  distribute <resource> to <target> <amount>\n";
    std::cout << "  research <techId>\n";
    std::cout << "  spawn object <type> at <x>,<y>  (chest, trap_damage, trap_poison, trap_stun, altar, source)\n";
    std::cout << "  end_turn\n";
    std::cout << "  stats\n";
    std::cout << "  map\n";
    std::cout << "  set_logger <console|file|null>\n";
    std::cout << "  set_format <text|json|csv>\n";
    std::cout << "  exit\n\n";
}