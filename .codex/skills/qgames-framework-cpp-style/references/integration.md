# Integración en QGAMES

## Dónde buscar el patrón

| Cambio | Código de referencia |
| --- | --- |
| Juego mínimo con SDL2, con objetos directos o cargados por builders | `samples/HelloWorld/main.cpp`, `samples/HelloWorld2/main.cpp`, `samples/TestSDL/` |
| Núcleo, entidades, observación, entrada, estados y recursos | `include/Common/`, `src/game.cpp`, `src/element.cpp`, `src/entitybuilder.cpp` |
| Arcade con mundos, escenas y mapas | `include/Arcade/`, `games/AticAtac/`, `games/Sabrewulf/` |
| Estados avanzados, plataformas, habitaciones y proyecciones | `include/AdvancedArcade/`, `include/Platform/`, `include/Room/`, `games/DoomCastle/`, `samples/TestRoomGame/`, `samples/TestProjections/`, `samples/TestIsometricTile/` |
| Tablero y familias reutilizables | `include/Board/` y `games/3inarow/`. `include/BattleshipLike/`, `include/DragonwindLike/` e `include/PacManLike/` con sus juegos en `games/` y demos en `samples/` |
| Backend, audio y comunicaciones | `include/SDL/` y `src/SDL/`. `include/CommonOGRE/`, `src/OGRE/` y `samples/TestCommonOGRE/`. `include/FMOD/`, `include/RAKNET/` |
| Entrada y alta de código en Visual Studio | `projects/QGAMESEmptyTemplate/`, el `.vcxproj` del módulo y las soluciones `QGAMES.sln`, `QGAMESExamples.sln` y `Tests.sln` |

## Ciclo de vida, eventos y adaptadores

- Antes de sobrescribir `initialize ()`, `inEveryLoop ()`, `updatePositions ()`, `drawOn (...)` o `finalize ()`, sigue las llamadas en `src/game.cpp` y la implementación de la base directa. Conserva el momento de la llamada a la base cuando prepara o libera recursos, propaga trabajo a los hijos o invoca el motor externo. Comprueba también el contrato de `Screen*` y del centinela `Position::_noPoint` cuando cambie el dibujo.
- Usa `Event`, `Notifier`, `Observer` y el `processEvent (...)` de la clase para conservar el flujo de eventos. Comprueba la simetría entre alta y baja y quién consume los datos adjuntos. Si un cambio debe diferirse hasta el siguiente paso del elemento, comprueba el patrón de `Buoy` en `Element::inEveryLoop ()`. Aprovecha los `Counter` y `OnOffSwitch` existentes cuando formen parte de la lógica que estás extendiendo.
- La lógica común se apoya en `GameImplementation`, `Screen`, `InputHandler` y las interfaces de recursos. `SDLGame` implementa la vía SDL2. `OGREGame` integra OGRE y usa SDL donde corresponde. Coloca el código específico en el adaptador pertinente y conserva los hooks de `_ExEngine` y la propagación de `setExternalEngine (...)` cuando el tipo los usa. Comprueba si el backend usa sonido SDL o FMOD antes de cambiar su inicialización.
- Respeta el punto de entrada del ejecutable de referencia, incluido el tratamiento de `main` y SDL donde ya exista. Las demos pequeñas y los juegos con SDL y OGRE tienen distintos puntos de integración.

## Construcción y datos

- Usa el `create*Builder ()` de la capa adecuada y el hook del builder que ya interpreta su definición. Mantén la caché, las adiciones o extensiones registradas por la base y la inicialización posterior donde existan. Por ejemplo, `EntityBuilder::entity (...)` recupera por ID, construye mediante los hooks y conecta el motor externo. Su destructor elimina los objetos de su caché. Verifica cada contrato por separado antes de añadir una liberación o cambiar un tipo de puntero.
- Sigue los valores desde `conf.xml` hasta el descriptor XML, o hasta el TMX/TSX si el mapa usa Tiled. Usa el patrón de `ResourceReader` para los recursos que el builder resuelve por esa vía. Al añadir o cambiar un ID o etiqueta, revisa su definición C++, las referencias de XML y las relaciones entre mapas, mundos, escenas, entidades, movimientos y formas que consuma el cambio.
- Al tocar `runtimeValues ()` o `initializeRuntimeValuesFrom (...)`, revisa los dos métodos y sus llamadas a la base. Conserva las claves y el orden que interpretan las partidas existentes, y comprueba qué campos pueden faltar si se amplía el formato.
- Para archivos nuevos, comprueba las entradas `ClInclude` y `ClCompile` del `.vcxproj` y su `.vcxproj.filters` cuando existan. Añade el header a la cabecera agregadora del módulo si forma parte de su superficie pública. Busca `commoninclude.hpp`, `arcadeinclude.hpp`, `adinclude.hpp`, `ptinclude.hpp` y sus equivalentes. Verifica el proyecto y, cuando el cambio afecte al comportamiento, usa el juego o la demo que recorra el hook, el recurso o el backend modificado.
