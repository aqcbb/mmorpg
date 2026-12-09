# MMORPG

[![Version](https://img.shields.io/badge/version-5.2.0-green.svg)](https://github.com/aqcbb/mmorpg/releases)
[![C++](https://img.shields.io/badge/C%2B%2B-17-blue.svg)]()

Лабораторная работа по ООП

**Язык:** C++17. **Сборка:** Visual Studio 2022

## Архитектура и UML

Проект представляет собой консольную тактическую стратегию с 24-bit TrueColor RGB графикой, построенную на базе паттернов проектирования:
1. **Фасад (Facade)** — `GameFacade` предоставляет единый интерфейс для управления игрой, рендерингом и сохранениями.
2. **Посредник (Mediator)** — `GameMediator` координирует `Base`, `UnitManager`, `BuildingManager`, `ResearchManager`, `CombatSystem` и `TimeManager`.
3. **Команда (Command)** — Действия оформлены как классы (`CreateUnitCommand`, `MoveUnitCommand`, `SaveCommand` и др.) с поддержкой отмены (`undo`) через `CommandHistory`.
4. **Цепочка обязанностей (Chain of Responsibility)** — Обработка и строгая валидация пользовательского ввода идут по цепочке хендлеров (`*Handler`).
5. **Адаптер и Прокси (Adapter & Proxy)** — `ILogFormatter` (`JSON`, `CSV`, `Text`) и `LoggingProxy` для гибкого логирования, а также `TerrainProxy` для контроля доступа к карте.
6. **Наблюдатель, Стратегия, Фабрика и Прототип** — подписка на события юнитов (`IObserver`), поведение нейтральных объектов (`IInteractionStrategy`), создание юнитов (`UnitFactory` + Flyweight `UnitTypeInfo` + `clone()`).
7. **Снимок (Memento)** — Сохранение и восстановление полного состояния игры с проверкой целостности.
### UML-диаграмма (Сериализация)

```mermaid
classDiagram
    class GameFacade {
        +createMemento() GameMemento
        +restore(GameMemento)
        +saveGame(string)
        +loadGame(string)
    }
    class GameMemento {
        +UnitData unitsData
        +BaseData baseData
        +MapData mapData
        +NeutralObjectData objectsData
        +GameProgressData progressData
        +int version
        +string checksum
    }
    class GameSaver {
        +save(GameFacade, string)
    }
    class GameLoader {
        +load(string) GameMemento
    }
    class FileValidator {
        +calculateChecksum(string) uint32_t
        +validateChecksum(string, uint32_t) bool
        +validateJsonStructure(string) bool
        +validateAndExtractBody(string, string, string) bool
        +validate(string) bool
    }

    GameFacade ..> GameMemento : creates
    GameSaver --> GameFacade : uses
    GameLoader ..> GameMemento : returns
    GameLoader --> FileValidator : uses
```

## Предметная область

* **Base** — управляет юнитами, ресурсами (`Wood`, `Metal`, `Energy`), зданиями и лимитом армии.
* **Unit** — 8 классов юнитов (`Infantry`, `Archer`, `Mage`, `FlyingUnit`, `Scout`, `Tank`, `Worker`, `Medic`) со статусами (яд, оглушение), очками движения/действий и поддержкой `undo`.
* **Building** — 5 типов зданий (`Barracks`, `Laboratory`, `PowerPlant`, `Warehouse`, `Hospital`) со строительством по ходам, специализацией найма и пассивными эффектами (генерация ресурсов, лечение ближайших юнитов).
* **Research** — система технологий (`armor`, `attack`, `health`, `capacity`), требующая наличия построенной `Laboratory`.
* **Terrain & Time** — ландшафт (`Plains`, `Forest`, `Swamp`, `Mountains`) с бонусами укрытия в бою и смена времени суток (`Morning`, `Afternoon`, `Evening`, `Night`) с динамическим RGB-освещением и ночными модификаторами.
* **NeutralObject** — интерактивные объекты окружения (`TreasureChest`, `Trap`, `Altar`, `EnergySource`) с зарядами и стратегиями эффектов.

## Демонстрационные сценарии

### Сценарий 1: Сохранение текущего состояния
Создание юнита и его перемещение, затем сохранение полного состояния игры в файл `game1.sav`.
![Сценарий 1](docs/save.gif)

### Сценарий 2: Загрузка сохранённого состояния
Загрузка из файла `game1.sav` и проверка
![Сценарий 2](docs/load.gif)

### Сценарий 3: Загрузка повреждённого файла
Изменение байтов в сохранении приводит к ошибке и отмене загрузки
![Сценарий 3](docs/corrupted.gif)

### Сценарий 4: Сохранение во время игры (откат)
Сохранение в середине игры, изменение состояния и откат к сохраненному моменту.
![Сценарий 4](docs/rollback.gif)

## Безопасность и RAII

**RAII (Resource Acquisition Is Initialization):**
* `FileLogger` и `GameSaver`/`GameLoader` используют `std::ofstream`/`std::ifstream`. Файлы автоматически закрываются при выходе из области видимости.

**Валидация и строгий парсинг:**
* Сигнатура: `GAME_SAVE_V1`, версия: `1`.
* Контрольная сумма: сквозной расчёт и сверка **CRC32** от JSON-тела файла за один проход чтения (хеш также хранится внутри `GameMemento`).
* Проверка синтаксической структуры JSON и разбор через рекурсивный парсер (`parseJsonStrict`).

**Независимость состояния:**
* `GameMemento` хранит глубокие копии данных (`UnitData`, `BaseData`, `MapData`, `NeutralObjectData`, `GameProgressData`), а при загрузке точно восстанавливает исходные ID юнитов, зданий и подписки наблюдателей.
