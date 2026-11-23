# Bloques funcionales de QGAMES

QGAMES organiza la ejecución de los juegos alrededor de `Game`. Sobre el núcleo se construyen dos ramas, tablero y arcade. La rama arcade añade capas para juegos más especializados. La integración con SDL2, OGRE, FMOD y RakNet se realiza mediante interfaces y adaptadores. Esta división agrupa el código por responsabilidad, por lo que varios bloques comparten `include/Common/`.

## Núcleo compartido

| Bloque | Responsabilidad | Puntos de entrada |
| --- | --- | --- |
| Ejecución y estados | Arranque y parada del juego, bucle principal, gestión de eventos, temporización, actualización y dibujo. Los estados organizan el comportamiento activo del juego. | [Game](../../include/Common/game.hpp), [bucle principal](../../src/game.cpp), [GameState](../../include/Common/gamestate.hpp), [Timer](../../include/Common/timer.hpp) |
| Modelo de elementos y comportamiento | `Element` define el ciclo de vida. `Entity` añade posición, formas, animación y movimiento. La observación, los eventos, los contadores, los interruptores y los `Buoy` coordinan el comportamiento inmediato o diferido. | [Element](../../include/Common/element.hpp), [Entity](../../include/Common/entity.hpp), [Movement](../../include/Common/movement.hpp), [Notifier y Observer](../../include/Common/notifierobserver.hpp) |
| Presentación, geometría y control | Pantallas y cámaras proyectan la geometría y coordinan el dibujo. Las formas representan sprites o recursos 3D. Entrada, GUI y audio tienen interfaces reutilizables. | [Screen y Camera](../../include/Common/screen.hpp), [Sprite2D](../../include/Common/sprite2d.hpp), [Form3D](../../include/Common/form3d.hpp), [InputHandler](../../include/Common/inputhandler.hpp), [GUISystem](../../include/Common/widgetsystem.hpp), [Sound](../../include/Common/sound.hpp) |
| Recursos y configuración | Los builders interpretan definiciones, construyen objetos por ID y, según el caso, mantienen cachés. La configuración del juego apunta a archivos de recursos. `SetOfOpenValues` representa datos de estado que las clases pueden restaurar. | [EntityBuilder](../../src/entitybuilder.cpp), [ResourceReader](../../include/Common/resourcesreader.hpp), [ResourceGroupLoader](../../include/Common/resourcesgrouploader.hpp), [OpenValue](../../include/Common/openvalue.hpp), [configuración de ejemplo](../../games/AticAtac/conf.xml) |

## Modelos de juego reutilizables

| Bloque | Responsabilidad | Implementaciones de referencia |
| --- | --- | --- |
| Tablero | Tableros, casillas, jugadores, turnos, reglas y recursos. `BoardGameApplication` conecta el juego de tablero con el bucle común. | [Board](../../include/Board/), [3inarow](../../games/3inarow/), [TestBoard](../../samples/TestBoard/) |
| Arcade | `ArcadeGame` organiza los mundos. Los mundos agrupan escenas y las escenas usan mapas, artistas y bloques de acción. Los mapas pueden ser de tiles o de objetos. `MapBuilder` admite TMX mediante un añadido. | [Arcade](../../include/Arcade/), [MapBuilder](../../include/Arcade/mapbuilder.hpp), [AticAtac](../../games/AticAtac/), [Sabrewulf](../../games/Sabrewulf/) |
| Arcade avanzado | Extiende `ArcadeGame` con estados de juego reutilizables, configuración de jugadores y componentes de presentación y comportamiento, como capas, textos y marcadores. | [AdvancedArcade](../../include/AdvancedArcade/), [TestAdArcade](../../samples/TestAdArcade/) |
| Plataformas | Extiende `AdvancedArcadeGame` con artistas, tiles, capas, mapas y escenas de plataformas. Incluye el modelo de bolsillo y utilidades de recorrido por laberintos. | [Platform](../../include/Platform/), [DoomCastle](../../games/DoomCastle/), [TestPlatformGame](../../samples/TestPlatformGame/) |
| Habitaciones | Describe habitaciones, paredes y elementos, y los integra con mundos y escenas. Incluye una variante de escena básica y otra de plataformas. | [Room](../../include/Room/), [TestRoomGame](../../samples/TestRoomGame/) |
| Familias especializadas | `BattleshipLike` concentra el juego de naves, oleadas y objetos recogibles. `DragonwindLike` amplía plataformas con personajes, enemigos, disparos y objetos. `PacManLike` amplía arcade avanzado con laberintos, personajes, fantasmas y lógica de escenas. | [BattleshipLike](../../include/BattleshipLike/) y [BattleshipII](../../games/BattleshipII/), [DragonwindLike](../../include/DragonwindLike/) y [DragonWindII](../../games/DragonWindII/), [PacManLike](../../include/PacManLike/) y [PacManII](../../games/PacManII/) |

La jerarquía de clases de juego y la integración de habitaciones quedan así.

```mermaid
flowchart TD
    Game --> BoardGameApplication
    Game --> ArcadeGame
    ArcadeGame --> AdvancedArcadeGame
    AdvancedArcadeGame --> PlatformGame
    AdvancedArcadeGame --> BattleshipLike
    AdvancedArcadeGame --> PacManLike
    PlatformGame --> DragonwindLike
    Room -. aporta escenas a .-> ArcadeGame
    Room -. aporta escenas a .-> PlatformGame
```

## Adaptadores y servicios

| Bloque | Responsabilidad | Puntos de entrada |
| --- | --- | --- |
| SDL2 | Implementación de ventana y dibujo 2D, lectura de eventos, carga de sprites y sonido SDL. `AdvancedArcadeGame` selecciona `SDLGame` por defecto y admite otra implementación. | [SDL](../../include/SDL/), [selección del adaptador](../../src/adgame.cpp), [TestSDL](../../samples/TestSDL/) |
| OGRE | Implementación gráfica 3D. El motor externo conecta eventos del ciclo de vida de QGAMES con nodos de escena, entidades y animaciones de OGRE. | [CommonOGRE](../../include/CommonOGRE/), [motor externo](../../src/OGRE/ogreengine.cpp), [TestCommonOGRE](../../samples/TestCommonOGRE/) |
| FMOD | Implementación de reproducción y carga de audio disponible como alternativa al sonido SDL. | [FMOD](../../include/FMOD/), [selección del sonido en SDL](../../src/SDL/sdlgame.cpp) |
| Comunicaciones | Canales abstractos, implementaciones de registro en consola y archivo, y extensión de juego para comunicaciones. RakNet proporciona un adaptador de canal IP. | [canales](../../include/Common/comms.hpp), [extensión de juego](../../include/Common/gamecommsaddon.hpp), [RAKNET](../../include/RAKNET/) |

`GameImplementation` es el punto de unión entre el bucle y los servicios concretos. Aporta las factories de pantalla, entrada, formas y sonido, y puede crear un motor externo. Para 2,5D, QGAMES también puede proyectar coordenadas de mundo sobre una pantalla 2D mediante sus cámaras. [GameImplementation](../../include/Common/gameimplementation.hpp), [TestProjections](../../samples/TestProjections/), [TestIsometricTile](../../samples/TestIsometricTile/).

## Aplicaciones y herramientas

- [QGAMES.sln](../../QGAMES.sln) reúne bibliotecas, adaptadores, demos y utilidades. [QGAMESExamples.sln](../../QGAMESExamples.sln) reúne los siete juegos con proyecto en la solución. [Tests.sln](../../Tests.sln) selecciona varios programas de ejemplo para comprobaciones.
- [samples](../../samples/) contiene demos del framework, desde [HelloWorld](../../samples/HelloWorld/) y [HelloWorld2](../../samples/HelloWorld2/) hasta ejemplos por capa. [testing](../../testing/) contiene pruebas pequeñas de integración, como SDL, OGRE y ZIP. [QGAMESEmptyTemplate](../../projects/QGAMESEmptyTemplate/) sirve de plantilla de aplicación.
- Los proyectos auxiliares incluyen [TinyXML](../../projects/tinyxml/), [tmxparser](../../projects/tmxparser/) y [zpp](../../projects/zpplib/). [commonlibs](../../commonlibs/) contiene bibliotecas distribuidas. [setups](../../setups/) y [cds](../../cds/) contienen material de empaquetado y distribución.
- [KnightLore](../../games/KnightLore/) y [Underwurlde](../../games/Underwurlde/) conservan material bajo `Original/`. [EntombedLikeLib](../../projects/EntombedLikeLib/EntombedLikeLib.vcxproj) conserva referencias a fuentes que no aparecen en el árbol actual y no está incluido en `QGAMES.sln`.
