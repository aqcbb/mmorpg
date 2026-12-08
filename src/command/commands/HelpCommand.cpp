#include "command/commands/HelpCommand.h"
#include "manager/ResearchManager.h"
#include "core/Colors.h"
#include <iostream>
#include <iomanip>

void HelpCommand::execute() {
    std::cout << "\n" << Color::YELLOW << "====================================================================\n"
        << "                       GAME COMMANDS & MANUAL                       \n"
        << "====================================================================" << Color::RESET << "\n";
    std::cout << "\n" << Color::YELLOW << "[1] UNIT ACTIONS" << Color::RESET << "\n";
    std::cout << "  " << Color::LIGHT_YELLOW << std::left << std::setw(38) << "create unit <type> at <x>,<y>" << Color::RESET << "- Spawn a new unit on free cell\n";
    std::cout << "  " << Color::LIGHT_YELLOW << std::left << std::setw(38) << "move unit <id> to <x>,<y>" << Color::RESET << "- Move unit to target cell (1/turn)\n";
    std::cout << "  " << Color::LIGHT_YELLOW << std::left << std::setw(38) << "attack unit <id> target <id>" << Color::RESET << "- Attack enemy unit (melee:1, ranged:3)\n";
    std::cout << "  " << Color::LIGHT_YELLOW << std::left << std::setw(38) << "heal unit <id> target <id>" << Color::RESET << "- Heal ally unit (+30 HP, Medic only)\n";
    std::cout << "  " << Color::LIGHT_YELLOW << std::left << std::setw(38) << "collect unit <id> at <x>,<y>" << Color::RESET << "- Gather resources/object nearby\n";

    std::cout << "\n" << Color::YELLOW << "[2] BASE, BUILDINGS & RESEARCH" << Color::RESET << "\n";
    std::cout << "  " << Color::LIGHT_YELLOW << std::left << std::setw(38) << "build <type> at <x>,<y>" << Color::RESET << "- Construct a building\n";
    std::cout << "  " << Color::LIGHT_YELLOW << std::left << std::setw(38) << "produce <type> in <buildingId>" << Color::RESET << "- Train unit in completed building\n";
    std::cout << "  " << Color::LIGHT_YELLOW << std::left << std::setw(38) << "distribute <res> to <target> <n>" << Color::RESET << "- Spend wood/metal/energy\n";
    std::cout << "  " << Color::LIGHT_YELLOW << std::left << std::setw(38) << "research <techName>" << Color::RESET << "- Start tech research (needs Lab)\n";

    std::cout << "\n" << Color::YELLOW << "[3] TURN & WORLD" << Color::RESET << "\n";
    std::cout << "  " << Color::LIGHT_YELLOW << std::left << std::setw(38) << "spawn object <type> at <x>,<y>" << Color::RESET << "- Place neutral object on map\n";
    std::cout << "  " << Color::LIGHT_YELLOW << std::left << std::setw(38) << "end_turn" << Color::RESET << "- Finish turn, advance time & builds\n";
    std::cout << "  " << Color::LIGHT_YELLOW << std::left << std::setw(38) << "undo" << Color::RESET << "- Undo last move or resource action\n";

    std::cout << "\n" << Color::YELLOW << "[4] SYSTEM, LOGS & SAVES" << Color::RESET << "\n";
    std::cout << "  " << Color::LIGHT_YELLOW << std::left << std::setw(38) << "map" << Color::RESET << "- Redraw tactical map\n";
    std::cout << "  " << Color::LIGHT_YELLOW << std::left << std::setw(38) << "stats" << Color::RESET << "- Show units, buildings & techs\n";
    std::cout << "  " << Color::LIGHT_YELLOW << std::left << std::setw(38) << "save <filename>" << Color::RESET << "- Save game state with CRC32\n";
    std::cout << "  " << Color::LIGHT_YELLOW << std::left << std::setw(38) << "load <filename>" << Color::RESET << "- Validate and load saved game\n";
    std::cout << "  " << Color::LIGHT_YELLOW << std::left << std::setw(38) << "set_logger <console|file|null> [file]" << Color::RESET << "- Switch log output destination\n";
    std::cout << "  " << Color::LIGHT_YELLOW << std::left << std::setw(38) << "set_format <text|json|csv>" << Color::RESET << "- Switch log formatting style\n";
    std::cout << "  " << Color::LIGHT_YELLOW << std::left << std::setw(38) << "help" << Color::RESET << "- Show this help screen\n";
    std::cout << "  " << Color::LIGHT_YELLOW << std::left << std::setw(38) << "exit" << Color::RESET << "- Quit game\n";

    std::cout << "\n" << Color::YELLOW << "--- AVAILABLE TYPES ---" << Color::RESET << "\n";
    std::cout << "  " << Color::WHITE << "Units:     " << Color::RESET
        << "infantry [I], archer [A], mage [M], flying [F], scout [s], tank [T], worker [w], medic [m]\n";
    std::cout << "  " << Color::WHITE << "Buildings: " << Color::RESET
        << "barracks [K], laboratory [L], powerplant [P], warehouse [W], hospital [+]\n";
    std::cout << "  " << Color::WHITE << "Objects:   " << Color::RESET
        << "chest [C], trap_damage [T], trap_poison [T], trap_stun [T], altar [A], source [E]\n";

    std::cout << "\n" << Color::YELLOW << "--- TECHNOLOGIES (requires completed Laboratory) ---" << Color::RESET << "\n";
    for (const auto& [name, desc] : ResearchManager::getAvailableTechs()) {
        std::cout << "  " << Color::LIGHT_YELLOW << std::left << std::setw(12) << name << Color::RESET << " : " << desc << "\n";
    }

    std::cout << Color::YELLOW << "====================================================================" << Color::RESET << "\n\n";
}