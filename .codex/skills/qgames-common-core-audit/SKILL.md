---
name: qgames-common-core-audit
description: Audita cambios y extensiones del núcleo Common de QGAMES. Úsala al evaluar o modificar contratos de Game, Element, Entity, estados, eventos, ciclo de vida, builders, persistencia, geometría, pantalla, GUI o interfaces de plataforma compartidas por los juegos y adaptadores.
---

# Auditoría del núcleo común de QGAMES

Identifica qué contrato cambia en `include/Common/` y en su implementación bajo `src/`. Sigue el contrato hasta sus consumidores antes de recomendar o aplicar una extensión. Una auditoría por sí sola produce hallazgos y comprobaciones. Si el usuario también pide implementar el cambio, usa la [skill de estilo C++](../qgames-framework-cpp-style/SKILL.md) para la edición.

## Delimita el cambio

- Localiza la declaración, la definición y el primer punto de entrada que ejerce el contrato. Busca referencias por firma, llamadas a la base, sobrescrituras aun sin `override`, factories, IDs y macros cuando correspondan.
- Sigue a los consumidores afectados en `Arcade`, `Board`, capas avanzadas, juegos y demos. Para contratos de plataforma, comprueba las implementaciones de SDL y OGRE que consumen la misma interfaz. Añade FMOD o RAKNET si el cambio llega a sonido o comunicaciones.
- Identifica qué parte del comportamiento forma parte de la extensión solicitada. Compara el resto con la implementación de referencia y conserva las garantías de orden, propiedad, compatibilidad de datos y sustitución entre adaptadores que los consumidores usan.

## Audita los contratos afectados

- Lee [ejecución y presentación](references/runtime.md) si el cambio toca orden de hooks, estados, observación, entrada, entidades, temporización, geometría, GUI, pantallas o adaptación al motor externo.
- Lee [recursos y persistencia](references/resources-and-state.md) si afecta a builders, cachés, propiedad, configuración, XML, recursos empaquetados, clonación o estado guardado.

Sigue una ruta normal y las variantes cuyo comportamiento pueda cambiar. Por ejemplo, carga diferida y precarga, objetos ausentes o en caché, pausa y reanudación, inicialización parcial, cambios de estado desde un callback y datos de versiones anteriores. Usa el caso mínimo que contradiga una garantía cuando exista un hallazgo.

## Verifica y entrega

- Si la auditoría requiere comprobar compilación, toma la configuración del `.vcxproj` real. [Commonlib](../../../projects/Commonlib/Common.vcxproj) usa Visual Studio v143 y configura `Debug|Win32` y `Release|Win32`. Ante cambios de cabecera pública, comprueba además consumidores que incluyan o sobrescriban la API. Si cambia una firma virtual, revisa también las clases concretas que dependían de esa firma y compila las bibliotecas y ejecutables afectados con una configuración compatible entre sí. Si se añade un archivo, comprueba su inclusión en el proyecto y, si procede, en `.vcxproj.filters` y en la cabecera agregadora.
- Elige una demo o juego que ejecute la ruta y sus casos relevantes. Si ejecutas comprobaciones, indica el proyecto, la configuración y el resultado. Distingue el análisis estático, la compilación y la ejecución. Si algo queda sin verificar, indica qué garantía sigue pendiente.
- Presenta primero los hallazgos por impacto. Para cada uno, cita archivo y línea, el caso que lo activa, el efecto observable y la corrección mínima. Distingue una regresión del cambio de un problema previo y una hipótesis de un fallo demostrado. Para una extensión propuesta, resume consumidores afectados y las comprobaciones que pueden impedir una regresión.
