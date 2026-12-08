# MMORPG

[![Version](https://img.shields.io/badge/version-5.1.0-green.svg)](https://github.com/aqcbb/mmorpg/releases)
[![C++](https://img.shields.io/badge/C%2B%2B-17-blue.svg)]()

Лабораторная работа по ООП

**Язык:** C++14. **Сборка:** Visual Studio 2022

## Архитектура и UML

Проект эволюционировал от простой игры к полноценной системе с паттернами:
1. **Фасад (Facade)** — `GameFacade` предоставляет единый интерфейс.
2. **Посредник (Mediator)** — `GameMediator` координирует `Base`, `UnitManager`, `BuildingManager` и `CombatSystem`.
3. **Команда (Command)** — Действия оформлены как классы (`CreateUnitCommand`, `SaveCommand` и т.д.).
4. **Цепочка обязанностей** — Обработка ввода идет по цепочке хендлеров.
5. **Адаптер и Прокси** — `ILogFormatter` (JSON, CSV, Text) и `LoggingProxy` для гибкого логирования.
6. **Снимок (Memento)** — Сохранение и восстановление полного состояния игры.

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
        +validate(string) bool
        +validateSignature()
        +validateVersion()
        +validateChecksum()
    }

    GameFacade ..> GameMemento : creates
    GameSaver --> GameFacade : uses
    GameLoader ..> GameMemento : returns
    GameLoader --> FileValidator : uses
```

## Предметная область

* **Base** — управляет юнитами, ресурсами и зданиями.
* **Unit** — юниты (`Infantry`, `Scout`, `Tank`, `Worker`, `Medic`, `Archer`, `Mage`), имеют статусы (яд, оглушение) и очки действий.
* **Building** — здания (`Barracks`, `PowerPlant`, `Laboratory`, `Warehouse`, `Hospital`), строятся по ходам.
* **Terrain** — ландшафт (`Plains`, `Forest`, `Swamp`, `Mountains`), влияет на проходимость.
* **NeutralObject** — объекты (`TreasureChest`, `Trap`, `Altar`, `EnergySource`), имеют заряды (charges) и эффекты.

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

**Валидация:**
* Сигнатура: `GAME_SAVE_V1`.
* Версия: `1`.
* Контрольная сумма: **CRC32** (вычисляется от JSON-тела файла).

**Независимость состояния:**
* `GameMemento` хранит копии данных (`UnitData`, `BaseData`), а не ссылки на живые объекты. Это гарантирует, что изменение состояния игры после сохранения не повлияет на снимок
