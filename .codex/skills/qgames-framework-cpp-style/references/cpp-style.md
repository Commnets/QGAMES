# Convenciones de C++

## Archivos y espacios de nombres

Las rutas típicas del framework son `include/Common/element.hpp` y `src/element.cpp`. Las implementaciones suelen vivir directamente en `src/`, también para Arcade, Board, Platform, Room y las familias de juegos. SDL, OGRE, FMOD y parte de RAKNET tienen subdirectorios en `src/`. Las cabeceras de OGRE se encuentran en `include/CommonOGRE/`. Respeta las mayúsculas del árbol en los includes nuevos.

En el framework se usan includes como `<Common/element.hpp>` y `<Platform/ptgame.hpp>`. Dentro de los juegos se usa, por ejemplo, `"Game.hpp"`. Las cabeceras suelen abrir con grupos Doxygen y un bloque `@file` del CGL. Conserva la guarda que corresponde al módulo, por ejemplo `__QGAMES_ELEMENT__` o `__PACMAN_GAME__`, y los cierres `// End of the file` y `/*@}*/` cuando formen parte de esa plantilla. Usa el idioma y la forma Doxygen de las cabeceras vecinas, habitualmente en inglés. Escribe `\n` cuando el texto necesite un salto en la documentación generada. Describe contratos, propiedad, unidades y precondiciones donde aporten información.

El núcleo y las extensiones genéricas usan `QGAMES`. Las familias especializadas usan `BATTLESHIP`, `DRAGONWIND` y `PACMAN`. Adaptadores como `SDLGame`, `OGREGame`, `FMODSound` y `RAKNETCommunicationChannelImplementation` tienen clases en el espacio global. AticAtac y Sabrewulf contienen clases globales con nombres propios. Otros juegos tienen namespace propio. En definiciones externas usa, por ejemplo, `QGAMES::Element::inEveryLoop`, `PACMAN::Game::...` o `SDLGame::initialize` según la declaración real. Algunos `main.cpp` usan `using namespace` de forma local a la unidad de traducción.

## Clases y expresiones

Agrupa constructores, accesores, hooks y auxiliares siguiendo la clase vecina. Habitualmente los datos se declaran al final y los grupos se separan con una línea en blanco. Usa `// Implementation` donde la clase ya lo emplee y conserva su significado local. Inicializa las bases y los miembros en la lista de inicialización y ordénalos según su construcción. Los accesores, delegaciones sencillas y hooks vacíos pueden quedar en la clase. Los cuerpos con lógica relevante van normalmente al `.cpp`. Conserva la alineación de cuerpos cortos y listas de inicialización sin fijar una cantidad global de tabuladores.

Un ejemplo de declaración y llamada con el espaciado habitual:

```cpp
		int id () const
							{ return (_id); }
		virtual void inEveryLoop ();
```

```cpp
// ---
void Example::inEveryLoop ()
{
	if (_entity)
		_entity -> inEveryLoop ();
}
```

Los parámetros pueden ser breves cuando el dominio es inmediato, como `id`, `fps` o `pos`. Pasa por referencia constante los objetos de entrada que solo se consultan cuando la API lo permita. Usa los tipos del dominio, como `QGAMES::bdata`, `Position`, `Vector` e IDs `int`, según la firma, las unidades y el uso existentes. Conserva la forma compacta de los casts numéricos locales, como `(int) (value)`, cuando encaje, y usa un cast explícito adecuado para conversiones de jerarquía o cualificación.

Hay módulos históricos con `NULL` y `virtual`, y otros con `nullptr`, `override` y `final`, especialmente PacManLike. Sigue la generación y las opciones de compilación del archivo. Conserva los `typedef` y macros de IDs, eventos y etiquetas del módulo en `definitions.hpp`, `*definitions.hpp`, `pcdefs.hpp` o `Defs.hpp`. Reutiliza las macros existentes para literales que forman parte de un contrato declarativo.

Prioriza un método en la clase propietaria para lógica ligada a su estado. QGAMES también tiene funciones generales en `Common/genalgorithms.hpp` y `src/genalgorithms.cpp`, operadores no miembro y puntos de entrada de aplicación. Mantén la organización que corresponde a cada operación. Para errores e invariantes, sigue el contrato local. Los builders usan `assert` para precondiciones internas, y los adaptadores también devuelven estados de error. Comprueba en ejecución los datos recuperables cuando la ruta pueda recibir entradas inválidas en compilaciones sin aserciones.

Referencias del repositorio: `include/Common/element.hpp`, `include/Common/position.hpp`, `include/Common/genalgorithms.hpp`, `src/element.cpp`, `include/Arcade/arcadegame.hpp`, `include/PacManLike/pcgame.hpp` y `games/AticAtac/Game.cpp`.
