# Ejecución y presentación

## Game, estados y temporización

- Traza `Game::exec ()`, `initialize ()` y `finalize ()` en `src/game.cpp`, incluida la base de los juegos afectados. El bucle procesa eventos y ejecuta `inEveryLoop ()` antes de decidir si toca actualizar y dibujar. La pausa salta actualizaciones y conteos específicos. Lee las condiciones de FPS, `mustIUpdate ()`, pausa, GUI y `additionalTasks ()` en la fase exacta. Si cambia el orden, comprueba qué se ejecuta por iteración, por fotograma y durante la pausa. Si se introduce trabajo por entidad o por fotograma, comprueba si el coste se multiplica por pantallas, observadores o recursos.
- Revisa cuándo se enlaza `GameImplementation` al juego, cuándo están listos pantalla, builders y entrada, y cuándo se inicializan los añadidos de juego. Sigue el retorno por fallo y el orden de liberación. Si se altera el arranque o el cierre, comprueba inicialización satisfactoria, fallo tras adquirir recursos y cierre. Ten en cuenta la instancia global de `Game` al diseñar una comprobación de construcción o destrucción.
- Para transiciones, sigue `setState (...)` hasta `onExit ()`, asignación del nuevo estado, actualización del anterior y `onEnter ()`. Comprueba quién registra y posee los estados, qué pasa con transiciones iniciadas en un callback y qué ocurre cuando el nuevo estado reutiliza recursos del anterior. Revisa los estados anidados si el consumidor los usa.

## Observación, entidades y entrada

- En `src/notifierobserver.cpp`, `observe (...)` y `unObserve (...)` mantienen el enlace en ambos sentidos. Los destructores retiran la relación del otro objeto. `notify (...)` y `notifyFrom (...)` llaman a los observadores mientras recorren su lista. Si un callback altera suscripciones o destruye objetos, comprueba validez de iteradores, vigencia de referencias y qué entregas se producen. Comprueba ambos modos de notificación si el consumidor depende del emisor.
- `Event` puede llevar un `void*` y un `SetOfOpenValues`. Sigue quién crea, consume y libera los datos de cada código. Por ejemplo, `GameImplementation::treatEvent (...)` libera varios datos de eventos de entrada tras el despacho. Contrasta SDL y OGRE si tocas ese contrato. Si se difiere una acción con `Buoy`, verifica qué datos sobreviven hasta `Element::inEveryLoop ()`, cuándo se desactiva y cuándo se notifica al motor externo.
- Para `Entity`, sigue `setCurrentState (...)`, `setCurrentAnimation (...)`, `setCurrentMovement (...)` y `updatePositions ()`. Comprueba qué inicializa o reemplaza cada setter y qué ocurre con ausencia de estado, movimiento o animación en los consumidores que la admitan. Verifica por separado plantillas de recursos y el estado mutable de cada entidad.

## Presentación y motores

- Sigue `drawOn (...)` desde el juego hasta `Screen` y `Camera`. En cambios de dibujo, revisa el centinela `Position::_noPoint`, los espacios de coordenadas y escalas, el orden de escena, estado y GUI que configure el juego y la restauración de cámara o buffer tras el dibujo. Comprueba la simetría de apertura y cierre cuando haya transacciones anidadas o retornos tempranos.
- Si cambian los hooks de `Element`, localiza el punto donde se conecta `_ExEngine` y comprueba cuándo se ejecuta cada notificación de creación, actualización, dibujo o destrucción. Contrasta el camino SDL y el camino OGRE que mantiene datos adicionales de entidades. Si cambia `GUISystem`, comprueba además el foco y el reparto de eventos entre la GUI y el juego.

| Ruta | Comprobación representativa |
| --- | --- |
| Bucle, entidad y pantalla básicos | `samples/HelloWorld/main.cpp` y `samples/HelloWorld2/main.cpp` |
| Entrada y renderizado de plataforma | `samples/TestSDL/` y `samples/TestCommonOGRE/` según las implementaciones afectadas |
| Cámaras y formas de proyección | `samples/TestProjections/`, `samples/TestIsometricTile/` o `samples/TestRectangle/` según la operación |
| Hooks sobrescritos de la lógica de juego | `samples/TestArcade/`, `samples/TestBoard/` o el juego afectado |
