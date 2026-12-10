<a id="es"></a>
**ES** | [EN](#en)

# level2

Segundo nivel de un proyecto de ingeniería inversa de 42. Es un binario que pide una clave y la valida, pero a diferencia del primer nivel no la compara de forma directa: construye una cadena en tiempo de ejecución a partir de tu entrada y la compara al final. Este README documenta el método que seguí, no la solución: al ser un proyecto evaluado, no incluyo la clave ni la cadena secreta.

## Herramientas

- `objdump` y el `disas` de `gdb` para leer el desensamblado completo de `main`.
- `gdb` para parar en puntos concretos, inspeccionar la pila y leer memoria.
- `file` y `readelf` para identificar el tipo de binario (32 o 64 bits, PIE o no PIE).
- El binario es C compilado a x86 de 32 bits, así que los argumentos de las funciones viajan por la pila y la base de carga es un PIE.

## Explicación

El análisis parte de leer `main` entero con `disas main` (usando `set pagination off` para que no se corte la salida). El flujo tiene dos fases.

La primera fase son comprobaciones directas sobre tu entrada. Tras leerla con `scanf`, el programa verifica que la lectura fue correcta y luego compara los primeros caracteres, uno a uno, contra un valor constante. Cada comprobación es un `movsbl` que carga un byte de tu entrada, un `cmp` contra una constante y un salto condicional: si coincide sigue, y si no llama a la función de fallo. Estas comprobaciones están encadenadas, así que una entrada tiene que pasarlas en orden para avanzar.

La segunda fase es la interesante: el programa no compara el resto de tu entrada letra a letra. Construye una segunda cadena en un buffer propio. Fija el primer byte a un valor concreto y luego, en un bucle, recorre tu entrada en grupos de tres dígitos, convierte cada grupo a número con `atoi` y usa ese número como código de carácter que añade a la cadena. El bucle continúa hasta que la cadena construida alcanza cierta longitud.

Al final, el programa compara esa cadena construida con una cadena secreta incrustada en el binario mediante `strcmp`. Si son iguales llama a la rutina de éxito; si no, a la de fallo. Como la cadena objetivo se arma en tiempo de ejecución, leer las constantes del desensamblado no basta: la forma fiable de obtener el objetivo es parar en el `strcmp` final y leer sus argumentos, igual que en el primer nivel.

### Conceptos nuevos

**Comprobaciones encadenadas.** Las validaciones funcionan como puertas en serie: para llegar a la comprobación N, la entrada tiene que haber pasado las anteriores. Esto tiene una consecuencia práctica en `gdb`: un breakpoint colocado en una comprobación tardía no salta si la entrada falla en una anterior, porque el programa llama a la rutina de fallo y termina antes. Si un breakpoint no se dispara, suele ser porque una puerta previa cortó el camino, no porque esté mal puesto.

**Distinguir tu entrada de otros datos.** No todo acceso a memoria que veas es tu entrada. La pista está en el registro base. Un `movsbl -0xNN(%ebp)` con `-0xNN` en el rango del buffer de entrada es un carácter que escribiste. Un acceso relativo a `%ebx` apunta a datos globales o de librería, porque en un PIE `%ebx` guarda la base de carga. Y un buffer local aparte es una cadena que el propio programa construye. Mirar el registro base evita confundir tu entrada con datos internos.

**El orden de los bloques no es el orden de los caracteres.** Las comprobaciones de caracteres pueden aparecer desordenadas respecto a la posición que leen. Hay que fijarse en el operando `-0xNN(%ebp)` de cada `movsbl` para saber qué posición de tu entrada toca, y no en el orden en que los bloques aparecen en el desensamblado. Si te fías del orden de los bloques, montas la clave con los caracteres cambiados de sitio.

**La clave construida en tiempo de ejecución.** La cadena contra la que se compara no está escrita tal cual en el binario: se genera mientras el programa corre, a partir de tu entrada transformada. En ese caso el análisis estático no te da la respuesta servida, y gana el dinámico: se para en la comparación final y se leen los operandos reales.

**Leer los argumentos del `strcmp` final.** La técnica del primer nivel sigue valiendo como último paso. Con un breakpoint en `strcmp` y una entrada que llegue hasta él, se inspeccionan sus dos argumentos en la pila (`$esp+4` y `$esp+8`): uno es la cadena que el programa ha construido con tu entrada y el otro es la cadena objetivo.

## Uso

Identificar el tipo de binario:

```
file ./level2
readelf -h ./level2
```

Leer la función completa en el depurador:

```
gdb ./level2
(gdb) set pagination off
(gdb) disas main
```

Leer el objetivo de la comparación final:

```
(gdb) break strcmp
(gdb) run
(gdb) x/s *(char **)($esp+8)
```

<a id="en"></a>
[ES](#es) | **EN**

# level2

The second level of a 42 reverse engineering project. It is a binary that asks for a key and validates it, but unlike the first level it does not compare it directly: it builds a string at runtime from your input and compares that at the end. This README documents the method I followed, not the solution: since it is a graded project, I do not include the key or the secret string.

## Tools

- `objdump` and the `gdb` `disas` command to read the full disassembly of `main`.
- `gdb` to stop at specific points, inspect the stack, and read memory.
- `file` and `readelf` to identify the binary type (32 or 64 bit, PIE or non PIE).
- The binary is C compiled to 32 bit x86, so function arguments travel on the stack and the load base is a PIE.

## Explanation

The analysis starts from reading all of `main` with `disas main` (using `set pagination off` so the output is not cut). The flow has two phases.

The first phase is direct checks on your input. After reading it with `scanf`, the program verifies that the read succeeded and then compares the first characters, one by one, against a constant value. Each check is a `movsbl` that loads a byte of your input, a `cmp` against a constant, and a conditional jump: if it matches it continues, and if not it calls the failure function. These checks are chained, so an input has to pass them in order to move on.

The second phase is the interesting one: the program does not compare the rest of your input character by character. It builds a second string in its own buffer. It sets the first byte to a specific value and then, in a loop, walks your input in groups of three digits, converts each group to a number with `atoi`, and uses that number as a character code appended to the string. The loop continues until the built string reaches a certain length.

At the end, the program compares that built string with a secret string embedded in the binary using `strcmp`. If they are equal it calls the success routine; if not, the failure one. Because the target string is assembled at runtime, reading the constants from the disassembly is not enough: the reliable way to get the target is to stop at the final `strcmp` and read its arguments, just like in the first level.

### New concepts

**Chained checks.** The validations work like gates in series: to reach check N, the input has to have passed the earlier ones. This has a practical consequence in `gdb`: a breakpoint placed on a later check will not fire if the input fails an earlier one, because the program calls the failure routine and ends first. If a breakpoint does not trigger, it is usually because an earlier gate cut the path, not because it is set wrong.

**Telling your input apart from other data.** Not every memory access you see is your input. The clue is the base register. A `movsbl -0xNN(%ebp)` with `-0xNN` in the input buffer range is a character you typed. An access relative to `%ebx` points to global or library data, because in a PIE `%ebx` holds the load base. And a separate local buffer is a string the program itself builds. Looking at the base register avoids confusing your input with internal data.

**Block order is not character order.** The character checks can appear out of order with respect to the position they read. You have to look at the `-0xNN(%ebp)` operand of each `movsbl` to know which position of your input it touches, not the order in which the blocks appear in the disassembly. If you trust the block order, you assemble the key with the characters in the wrong places.

**The key built at runtime.** The string that is compared against is not written as is in the binary: it is generated while the program runs, from your transformed input. In that case static analysis does not hand you the answer, and dynamic analysis wins: you stop at the final comparison and read the real operands.

**Reading the final `strcmp` arguments.** The technique from the first level still works as a last step. With a breakpoint on `strcmp` and an input that reaches it, you inspect its two arguments on the stack (`$esp+4` and `$esp+8`): one is the string the program built from your input and the other is the target string.

## Usage

Identify the binary type:

```
file ./level2
readelf -h ./level2
```

Read the full function in the debugger:

```
gdb ./level2
(gdb) set pagination off
(gdb) disas main
```

Read the target of the final comparison:

```
(gdb) break strcmp
(gdb) run
(gdb) x/s *(char **)($esp+8)
```