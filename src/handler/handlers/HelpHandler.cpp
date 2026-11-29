#include "handler/handlers/HelpHandler.h"
#include "facade/GameFacade.h"
#include <iostream>

bool HelpHandler::handle(const std::string& cmd) {
    if (cmd != "help") return next_ ? next_->handle(cmd) : false;

    std::cout << "\nHELP: AVAILABLE COMMANDS\n\n";
    std::cout << "  create unit <type> at <x>,<y>   (infantry, scout, tank, worker, medic, archer, mage)\n";
    std::cout << "  move unit <id> to <x>,<y>\n";
    std::cout << "  attack unit <id> target <id>\n";
    std::cout << "  build <type> at <x>,<y>         (barracks, powerplant, laboratory, warehouse, hospital)\n";
    std::cout << "  produce <type> in <buildingId>\n";
    std::cout << "  collect unit <id> at <x>,<y>\n";
    std::cout << "  distribute <resource> to <target> <amount>\n";
    std::cout << "  research <techId>\n";
    std::cout << "  spawn_object <type> at <x>,<y>  (chest, trap, altar, source)\n";
    std::cout << "  end_turn                        (change time of day and advance turn)\n";
    std::cout << "  stats                           (show game statistics)\n";
    std::cout << "  map                             (redraw map)\n";
    std::cout << "  set_logger <console|file|null>  (change logging mode)\n";
    std::cout << "  set_format <text|json|csv>      (change log format)\n";
    std::cout << "  exit                            (quit game)\n\n";
    return true;
}