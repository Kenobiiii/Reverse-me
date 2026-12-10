<a id="es"></a>
**ES** | [EN](#en)

# level1

Primer nivel de un proyecto de ingeniería inversa de 42. Es un binario que pide una clave por entrada estándar y la valida; el objetivo es analizarlo con herramientas de desensamblado y depuración para entender cómo hace esa comprobación. Este README documenta el método que seguí, no la solución: al ser un proyecto evaluado, no incluyo la clave.

## Herramientas

- `objdump` para desensamblar el binario y leer el código máquina en ensamblador.
- `gdb` para ejecutar el binario de forma controlada, parar en puntos concretos e inspeccionar memoria y registros.
- `file` y `readelf` para identificar el tipo de binario (32 o 64 bits, PIE o no PIE).
- El binario es C compilado a x86 de 32 bits, así que el ensamblador usa registros `e__` (`eax`, `esp`...) y la pila trabaja en huecos de 4 bytes.

## Explicación

El análisis tiene dos fases: una estática, leyendo el binario sin ejecutarlo, y otra dinámica, ejecutándolo bajo el depurador.

En la fase estática desensamblo el binario con `objdump -d` y busco la función `main`. Ahí localizo la comprobación de la clave: una llamada a `strcmp`, seguida de un `cmp` sobre el valor de retorno y un salto condicional (`jne`). El salto es lo que decide entre el camino de acierto y el de fallo, así que identificar a dónde va me dice cuál es cuál.

La fase estática me dice dónde se comprueba la clave, pero no la clave en sí, porque se carga como un puntero a una cadena. Para verla paso a la fase dinámica: pongo un breakpoint en `strcmp` con `gdb`, introduzco una clave cualquiera y, cuando el programa se detiene justo antes de comparar, inspecciono los dos argumentos que se le han pasado en la pila (`esp+4` y `esp+8`). Uno es lo que yo he escrito y el otro es con lo que me compara.

La idea central del truco dinámico es esta: paro el programa en el instante exacto de la comparación y leo los dos textos que iba a comparar, en lugar de intentar reconstruir la clave a mano desde el ensamblador.

### Conceptos nuevos

**La pila y el registro esp.** La pila es la zona de memoria donde el programa guarda argumentos de funciones, variables locales y direcciones de retorno. El registro `esp` guarda en todo momento la dirección de la cima de la pila. La pila crece hacia abajo: al meter algo nuevo, `esp` baja a una dirección más pequeña, y lo metido antes queda en direcciones más altas (`esp+4`, `esp+8`).

**Convención de llamada en 32 bits.** En 32 bits los argumentos de una función no van en registros, van en la pila. Antes de la llamada, el programa los empuja con `push`; después, la instrucción `call` empuja la dirección de retorno. Por eso, nada más entrar en una función, `esp` apunta a la dirección de retorno y los argumentos empiezan en el hueco siguiente:

```
esp        ->  direccion de retorno
esp + 4    ->  primer argumento
esp + 8    ->  segundo argumento
```

El salto es de 4 porque en 32 bits un puntero ocupa 4 bytes. En 64 bits el salto sería de 8, y además los primeros argumentos irían en registros (`rdi`, `rsi`) en lugar de la pila.

**El comando x de gdb.** Sirve para examinar memoria. Su sintaxis es `x/NFU direccion`, donde N es el número de elementos, F el formato y U el tamaño de cada unidad. Por ejemplo `x/2xw $esp` muestra 2 valores (`2`), en hexadecimal (`x`), de 4 bytes cada uno (`w`), empezando en la cima de la pila. El formato `s` interpreta la memoria como una cadena de texto y la lee hasta encontrar el byte cero que marca el final en C:

```
(gdb) x/s 0xDIRECCION
0xDIRECCION:  "texto"
```

**Punteros frente a contenido.** En la pila, en el hueco de un argumento de tipo cadena no está la cadena, está la dirección donde empieza. Es un puntero. Para leer el texto hay que seguir ese puntero: primero obtener la dirección guardada en el hueco y luego leer la cadena que hay en esa dirección. En `gdb` se puede hacer en un paso con `x/s *(char **)($esp + 4)`, o en dos pasos: primero leo las direcciones de los dos argumentos con `x/2xw` y luego aplico `x/s` a cada una.

```
(gdb) x/2xw $esp+4
0xffffcee0:  0xptr_arg1   0xptr_arg2
(gdb) x/s 0xptr_arg1
0xptr_arg1:  "mi_entrada"
(gdb) x/s 0xptr_arg2
0xptr_arg2:  "clave_esperada"
```

**El valor de retorno de strcmp.** `strcmp` devuelve 0 si las dos cadenas son iguales y distinto de 0 si difieren. El código comprueba ese resultado con un `cmp` o un `test` sobre el registro de retorno (`eax`) seguido de un salto condicional. Que la comparación de cadenas ocurra dentro de `strcmp` explica por qué en el código no aparece un `cmp` por cada carácter.

**Breakpoints por dirección y PIE.** En `gdb` se pone un breakpoint en una dirección con `break *direccion`, y en una instrucción concreta de una función con `break *funcion+offset`, donde el offset es la distancia en bytes desde el inicio de la función. En un binario no PIE las direcciones que muestra `objdump` son las reales en memoria. En un binario PIE son offsets, porque el binario se carga en una base distinta en cada ejecución, así que ahí es más fiable usar `funcion+offset`, que `gdb` resuelve solo.

## Uso

Identificar el tipo de binario:

```
file ./level1
readelf -h ./level1
```

Desensamblar y leer el código con un paginador:

```
objdump -d ./level1 | less
```

Analizar en el depurador:

```
gdb ./level1
(gdb) break strcmp
(gdb) run
```

<a id="en"></a>
[ES](#es) | **EN**

# level1

The first level of a 42 reverse engineering project. It is a binary that asks for a key on standard input and validates it; the goal is to analyze it with disassembly and debugging tools to understand how it performs that check. This README documents the method I followed, not the solution: since it is a graded project, I do not include the key.

## Tools

- `objdump` to disassemble the binary and read the machine code as assembly.
- `gdb` to run the binary under control, stop at specific points, and inspect memory and registers.
- `file` and `readelf` to identify the binary type (32 or 64 bit, PIE or non PIE).
- The binary is C compiled to 32 bit x86, so the assembly uses `e__` registers (`eax`, `esp`...) and the stack works in 4 byte slots.

## Explanation

The analysis has two phases: a static one, reading the binary without running it, and a dynamic one, running it under the debugger.

In the static phase I disassemble the binary with `objdump -d` and look for the `main` function. There I locate the key check: a call to `strcmp`, followed by a `cmp` on the return value and a conditional jump (`jne`). The jump decides between the success path and the failure path, so working out where it goes tells me which is which.

The static phase tells me where the key is checked, but not the key itself, because it is loaded as a pointer to a string. To see it I move to the dynamic phase: I set a breakpoint on `strcmp` with `gdb`, enter any key, and when the program stops right before comparing, I inspect the two arguments passed to it on the stack (`esp+4` and `esp+8`). One is what I typed and the other is what I am compared against.

The core idea of the dynamic trick is this: I stop the program at the exact moment of the comparison and read the two strings it was about to compare, instead of trying to rebuild the key by hand from the assembly.

### New concepts

**The stack and the esp register.** The stack is the memory region where the program stores function arguments, local variables, and return addresses. The `esp` register always holds the address of the top of the stack. The stack grows downward: when something new is pushed, `esp` moves to a lower address, and what was pushed earlier stays at higher addresses (`esp+4`, `esp+8`).

**The 32 bit calling convention.** In 32 bit, function arguments are not passed in registers, they go on the stack. Before the call, the program pushes them with `push`; then the `call` instruction pushes the return address. So right after entering a function, `esp` points to the return address and the arguments start in the next slot:

```
esp        ->  return address
esp + 4    ->  first argument
esp + 8    ->  second argument
```

The step is 4 because in 32 bit a pointer takes 4 bytes. In 64 bit the step would be 8, and the first arguments would travel in registers (`rdi`, `rsi`) instead of the stack.

**The gdb x command.** It examines memory. Its syntax is `x/NFU address`, where N is the number of elements, F the format, and U the size of each unit. For example `x/2xw $esp` shows 2 values (`2`), in hexadecimal (`x`), of 4 bytes each (`w`), starting at the top of the stack. The `s` format reads memory as a text string until it finds the zero byte that marks the end in C:

```
(gdb) x/s 0xADDRESS
0xADDRESS:  "text"
```

**Pointers versus content.** On the stack, the slot of a string argument does not hold the string, it holds the address where the string begins. It is a pointer. To read the text you follow that pointer: first get the address stored in the slot, then read the string at that address. In `gdb` you can do it in one step with `x/s *(char **)($esp + 4)`, or in two steps: first I read the addresses of the two arguments with `x/2xw` and then apply `x/s` to each.

```
(gdb) x/2xw $esp+4
0xffffcee0:  0xptr_arg1   0xptr_arg2
(gdb) x/s 0xptr_arg1
0xptr_arg1:  "my_input"
(gdb) x/s 0xptr_arg2
0xptr_arg2:  "expected_key"
```

**The return value of strcmp.** `strcmp` returns 0 if the two strings are equal and non zero if they differ. The code checks that result with a `cmp` or a `test` on the return register (`eax`) followed by a conditional jump. The fact that the string comparison happens inside `strcmp` explains why there is no per character `cmp` in the code.

**Breakpoints by address and PIE.** In `gdb` you set a breakpoint at an address with `break *address`, and at a specific instruction of a function with `break *function+offset`, where the offset is the distance in bytes from the start of the function. In a non PIE binary the addresses shown by `objdump` are the real ones in memory. In a PIE binary they are offsets, because the binary loads at a different base on each run, so there it is safer to use `function+offset`, which `gdb` resolves on its own.

## Usage

Identify the binary type:

```
file ./level1
readelf -h ./level1
```

Disassemble and read the code with a pager:

```
objdump -d ./level1 | less
```

Analyze in the debugger:

```
gdb ./level1
(gdb) break strcmp
(gdb) run
```