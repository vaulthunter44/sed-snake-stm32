# Normas del grupo

| Persona | Plan | Ficheros que le tocan |
|---|---|---|
| Erick Mollinedo Lara | `docs/plan_erick.md` | proyecto base (`Snake/` generado por CubeIDE, `main.c`), `antirrebote`, `entradas`, `fsm`, `juego` |
| Iker Muñoz Arriero | `docs/plan_iker.md` | `pantalla`, librería `ili9488`/`fonts`, `inclinacion`, `acel`, `sim/stub/`, `sim/hal/`, `sim/fake_ili9488.c` |
| Paula Verdejo Rodríguez | `docs/plan_paula.md` | `serpiente`, `comida` y `snake` |

## El contrato

- `docs/diseno.md` fija las cabeceras (`.h`), las constantes y el comportamiento de cada módulo.
  **Nadie cambia una función, un tipo ni una constante del contrato** sin hablarlo antes con el
  grupo y cambiarlo primero en el diseño.
- Cada uno toca **solo sus ficheros**: `Snake/Core/Src/<modulo>.c`, `Snake/Core/Inc/<modulo>.h`
  y `sim/test_<modulo>.c`. Si un fallo está en el módulo de otro, se le avisa y lo arregla esa persona.
- Los ficheros que genera CubeIDE (`main.c`, `gpio.c`, `tim.c`, `spi.c`, `.ioc`...) son de
  Erick. Si necesitas cambiar algo ahí para probar en la placa, hazlo en tu copia y **no lo subas**.

## Git

- Se hace un commit por tarea del plan, con un mensaje corto en castellano.
- Todos trabajamos en `main`. Antes de subir: `git pull --rebase` y después `git push`.
- Cada uno sube sus commits con su propia identidad (`git config user.name` / `user.email`).
- No se suben las carpetas `Debug/` y `Release/` (ya están en `.gitignore`).

## C

- Se sigue el estilo de las prácticas: HAL de ST, una pareja `.c/.h` por módulo y máquinas de
  estados con `switch` en el bucle principal, como en la P4.
- Los comentarios van en castellano y **sin tildes** dentro de los `.c` y los `.h`.
- Los módulos sin HAL (`serpiente`, `comida`, `snake`, `pantalla`, `inclinacion`, `antirrebote` y `fsm`) no pueden incluir
  `main.h` ni nada de la HAL. Si no, no se pueden probar en el ordenador.
- Cada módulo sin HAL tiene su prueba en `sim/test_<modulo>.c`, con la macro `CHECK` y un
  `printf("<MODULO>: todas las pruebas OK\n")` al final (plantilla en `docs/diseno.md`, sección 5).
- Las variables que comparte una interrupción con el bucle principal son `volatile`, y se leen y
  borran con las interrupciones desactivadas.

## Probar

- En el ordenador: `bash sim/run.sh <modulo>`. La prueba es buena si termina con
  `<MODULO>: todas las pruebas OK` y sin ningún aviso del compilador.
- En la placa: cada plan dice qué hay que comprobar. Se apunta lo que se ha visto.
- Una tarea no está terminada hasta que su prueba pasa.
- Cada problema que se resuelva (qué pasaba, cómo se vio, cómo se arregló) se apunta en
  `docs/problemas.md`. Es el apartado «Problemas resueltos» de la memoria y de la presentación.
