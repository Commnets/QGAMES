---
name: qgames-framework-cpp-style
description: Aplica el estilo C++ de QGAMES al crear, modificar o revisar código del framework, sus adaptadores SDL y OGRE, sus juegos y sus demos. Úsala para clases, hooks, builders y cambios de código que interactúen con recursos declarativos de QGAMES.
---

# Estilo C++ de QGAMES

Lee una cabecera y una implementación cercanas de la misma capa antes de proponer o editar código. En una clase nueva, toma como modelo otra clase que cumpla la misma función. Aplica estas convenciones también a los ejemplos de código. Conserva las variantes preexistentes fuera del cambio.

- Usa tabuladores, llaves en su propia línea para tipos y bloques de varias instrucciones, y cuerpos breves de acceso en la línea siguiente, alineados con los del archivo. En el framework y los juegos los archivos C++ nuevos siguen el CRLF predominante. Conserva los finales de línea y la codificación de los existentes.
- Sigue el espaciado de QGAMES, por ejemplo `method ()`, `std::vector <T>`, `ptr -> method ()`, `items [i]` y `return (result);`. Conserva el estilo de control y la alineación del bloque cercano.
- Usa tipos en PascalCase, métodos y variables en lower camel case, y miembros con prefijo `_`. En el framework, conserva los nombres de archivo en minúsculas y el prefijo del módulo cuando corresponda. En los juegos, sigue la convención de sus `Game.hpp`, `Builders.hpp` o equivalentes.
- Conserva los grupos y el encabezado Doxygen, la guarda y el cierre de la cabecera. Separa definiciones de métodos fuera de la clase con `// ---` en los módulos que lo usan. Califica las definiciones con el namespace de la clase y mantén las cabeceras libres de `using namespace`.
- Usa las interfaces, hooks y factories de la capa afectada. Conserva el orden significativo del ciclo de vida, la propiedad de los recursos y los contratos de IDs y configuración. Comprueba el origen de cada puntero que cruza una frontera entre juego, builder y adaptador.

Consulta [convenciones de C++](references/cpp-style.md) para declarar clases, constantes y funciones o para editar cabeceras y fuentes. Consulta [integración en QGAMES](references/integration.md) si el cambio afecta al ciclo del juego, eventos, builders, datos de recursos, adaptadores o archivos de proyecto.
