# Recursos y persistencia

## Builders, cachés y propiedad

- Traza el acceso por ID desde el punto de entrada, por ejemplo `Game::entity (...)`, hasta el lookup, la factory virtual y los hooks posteriores. En `src/entitybuilder.cpp`, la instancia puede venir de la caché, una definición individual, un conjunto de definiciones o una entidad compuesta. La ruta de creación conecta el motor externo y registra la entidad. Verifica la forma de construcción que usa el consumidor y contrasta `preLoad ()` con la creación bajo demanda.
- Identifica quién posee cada recurso y cuánto duran las referencias prestadas. Usa constructores, destructores y rutas de reemplazo como evidencia. `EntityBuilder` destruye su caché y `Game` destruye los builders que conserva. Antes de tocar clonación, revisa qué miembros de una entidad son propios, qué formas se comparten y cómo se clonan movimientos, animaciones y estados en la clase concreta. Si cambia una colección, comprueba el acceso repetido al mismo ID, la independencia de dos instancias cuando se prometen clones y el cierre en presencia de dependencias.
- Sigue las claves desde `conf.xml` y `include/Common/definitions.hpp` hasta el parser que lee los recursos. Comprueba el significado de IDs, nombres, tipos y valores predeterminados. Si toca resolución de rutas, sigue `__RL` y `ResourceReader` donde se usan. Incluye un recurso suelto y el lector ZIP cuando ambos compartan la ruta afectada. Si se cambia un parser, trata la definición ausente o incompleta según su contrato y comprueba qué ocurre en Release cuando se eliminan las aserciones.

## Estado guardado

- Lee juntos `runtimeValues ()` e `initializeRuntimeValuesFrom (...)`. `SetOfOpenValues` tiene espacios separados para valores escalares y conjuntos anidados. Varias clases derivadas calculan sus campos con `lastOpenValueId ()` y `lastNestedOpenValueId ()`, consumen su tramo y pasan el resto a la base. Si añades un campo a una base, traza al menos una cadena derivada completa de escritura y lectura. Revisa tipos, nombres de los conjuntos, valores ausentes y centinelas.
- En `src/entity.cpp`, al restaurar se seleccionan estado, animación y movimiento antes de sus valores particulares. Cambiar ese orden puede sobrescribir los valores recuperados si un setter inicializa otras partes. `Element` también admite contadores e interruptores sin crear. Comprueba el resultado visible y mutable tras restaurar, además de la estructura de los datos.
- Si cambia el formato, traza `Game::StdConfiguration` desde la captura por ID hasta los flujos de persistencia y la restauración. Comprueba una ida y vuelta con el formato nuevo y la carga de datos anteriores cuando deban seguir siendo compatibles. Si el cambio modifica el comportamiento ante datos incompletos o desconocidos, comprueba el resultado y el estado que queda tras un fallo.

| Ruta | Comprobación representativa |
| --- | --- |
| Recursos XML, builders y entidades | `samples/HelloWorld2/` o las definiciones de un juego consumidor |
| Configuración y restauración de una derivación real | `src/game.cpp`, `src/openvalue.cpp`, la clase Common afectada y la derivación pertinente de `samples/` o `games/` |
| Carga empaquetada | `src/resourcesreader.cpp` y, para aislar la biblioteca ZIP, `testing/zipTest/` |
