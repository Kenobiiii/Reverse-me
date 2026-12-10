<a id="es"></a>
**ES** | [EN](#en)

# level3

Tercer nivel de un proyecto de ingeniería inversa de 42. Usa el mismo mecanismo que el segundo nivel (construye una cadena a partir de tu entrada y la compara al final), pero es un binario de 64 bits y añade un par de trucos para despistar. Este README documenta el método que seguí, no la solución: al ser un proyecto evaluado, no incluyo la clave ni la cadena objetivo.

## Herramientas

- `objdump` y el `disas` de `gdb` para leer el desensamblado completo de `main`.
- `gdb` para parar en puntos concretos, leer registros y memoria.
- `file` y `readelf` para identificar el tipo de binario. Aquí es un ELF de 64 bits y PIE.

## Explicación

La estructura es la misma que la del nivel anterior, leída con `disas main` (`set pagination off` para que no se corte). Tras pedir la clave con `scanf`, el programa comprueba que la lectura fue correcta y valida los dos primeros caracteres contra constantes. Luego construye una segunda cadena en un buffer propio: fija el primer byte a un valor concreto y, en un bucle, recorre el resto de tu entrada en grupos de tres dígitos, convierte cada grupo a número con `atoi` y lo usa como código de carácter, hasta que la cadena alcanza cierta longitud. Al final hace un `strcmp` entre esa cadena construida y una constante incrustada en el binario.

La diferencia práctica con el nivel anterior es que este es de 64 bits, así que los argumentos de las funciones viajan por registros y no por la pila, y eso cambia cómo se leen. Además, el resultado del `strcmp` no se bifurca con un simple salto, sino que pasa por una cadena larga de comparaciones (una especie de `switch`) que reparte el flujo entre una función de éxito y otra de fallo. Esas funciones están nombradas de forma engañosa para que no se distingan a simple vista, así que el camino bueno se identifica siguiendo el flujo, no leyendo el nombre.

Para localizar la comparación real, lo limpio es poner el breakpoint en la llamada que hace `main`, no en la función `strcmp` de la librería, porque esta última se llama muchas veces durante el arranque y genera mucho ruido. Una vez parado en esa llamada, el objetivo es el segundo argumento, que en 64 bits está en `%rsi`.

### Conceptos nuevos

**Convención de llamada en 64 bits.** A diferencia de los 32 bits, los argumentos no van en la pila sino en registros, en este orden: `%rdi`, `%rsi`, `%rdx`, `%rcx`, `%r8`, `%r9`. El valor de retorno sigue en `%rax`. Por eso, para leer los dos argumentos de una función como `strcmp`, se inspeccionan `%rdi` y `%rsi` en lugar de posiciones de la pila:

```
(gdb) x/s $rdi
(gdb) x/s $rsi
```

**Parar en la llamada, no en la función de librería.** `break strcmp` pone el breakpoint dentro de la `strcmp` de la libc, que se llama muchas veces en todo el programa, incluido el arranque. El resultado es que el breakpoint salta una y otra vez antes de que el programa pida siquiera la clave. Lo útil es mirar `main`, localizar su `call` concreto a `strcmp` y parar ahí con `break *(main+offset)`. Así solo se para en la comparación que interesa.

**Nombres de función engañosos.** Las rutinas de éxito y de fallo están nombradas casi igual a propósito, para confundir a quien lee el binario. No sirve fiarse del nombre. La forma de saber cuál es cuál es seguir el flujo: la rama que se alcanza justo cuando la comparación cuadra (el `strcmp` da cero) es la del éxito, se llame como se llame.

**Direccionamiento relativo a RIP.** En un PIE de 64 bits las cadenas constantes se cargan con `lea algo(%rip),%reg`, relativo al puntero de instrucción, en lugar de usar una base PIE guardada en un registro como en 32 bits. `gdb` y `objdump` calculan y muestran la dirección final en un comentario al lado, así que leer esa cadena es tan simple como un `x/s` sobre esa dirección.

**Salida con buffer.** Al correr el binario bajo el depurador, el mensaje "Please enter key:" puede no aparecer hasta más tarde. No es que el programa no haya llegado ahí, es que la salida está en el buffer y no se ha vaciado. Si el binario no fuerza un `fflush`, el texto se queda retenido. Conviene no interpretar su ausencia como que el programa no ha avanzado.

**Verificar, no asumir.** Que dos niveles compartan sistema operativo y mecanismo no significa que tengan el mismo `main`. Cada nivel cambia constantes: los caracteres iniciales, el byte fijo del buffer y la cadena objetivo. Reutilizar a ciegas el análisis o el código de un nivel anterior lleva a fallos silenciosos; hay que releer cada constante en el binario que se está resolviendo.

## Uso

Identificar el tipo de binario:

```
file ./level3
readelf -h ./level3
```

Leer la función completa:

```
gdb ./level3
(gdb) set pagination off
(gdb) disas main
```

Parar en la llamada a `strcmp` de `main` y leer el objetivo (segundo argumento, en `%rsi`):

```
(gdb) break *(main+<offset del call a strcmp>)
(gdb) run
(gdb) x/s $rsi
```

<a id="en"></a>
[ES](#es) | **EN**

# level3

The third level of a 42 reverse engineering project. It uses the same mechanism as the second level (it builds a string from your input and compares it at the end), but it is a 64 bit binary and adds a couple of tricks to mislead. This README documents the method I followed, not the solution: since it is a graded project, I do not include the key or the target string.

## Tools

- `objdump` and the `gdb` `disas` command to read the full disassembly of `main`.
- `gdb` to stop at specific points and read registers and memory.
- `file` and `readelf` to identify the binary type. Here it is a 64 bit, PIE ELF.

## Explanation

The structure is the same as the previous level, read with `disas main` (`set pagination off` so it is not cut). After asking for the key with `scanf`, the program checks that the read succeeded and validates the first two characters against constants. Then it builds a second string in its own buffer: it fixes the first byte to a specific value and, in a loop, walks the rest of your input in groups of three digits, converts each group to a number with `atoi`, and uses it as a character code, until the string reaches a certain length. At the end it does a `strcmp` between that built string and a constant embedded in the binary.

The practical difference with the previous level is that this one is 64 bit, so function arguments travel in registers instead of on the stack, and that changes how you read them. In addition, the `strcmp` result does not branch with a simple jump but goes through a long chain of comparisons (a kind of `switch`) that routes the flow between a success function and a failure one. Those functions are deceptively named so they cannot be told apart at a glance, so the right path is identified by following the flow, not by reading the name.

To locate the real comparison, the clean way is to set the breakpoint on the call that `main` makes, not on the library `strcmp` function, because the latter is called many times during startup and generates a lot of noise. Once stopped at that call, the target is the second argument, which in 64 bit is in `%rsi`.

### New concepts

**The 64 bit calling convention.** Unlike 32 bit, arguments do not go on the stack but in registers, in this order: `%rdi`, `%rsi`, `%rdx`, `%rcx`, `%r8`, `%r9`. The return value stays in `%rax`. So to read the two arguments of a function like `strcmp`, you inspect `%rdi` and `%rsi` instead of stack positions:

```
(gdb) x/s $rdi
(gdb) x/s $rsi
```

**Break on the call, not on the library function.** `break strcmp` sets the breakpoint inside libc's `strcmp`, which is called many times across the whole program, including startup. The result is that the breakpoint fires again and again before the program even asks for the key. What is useful is to look at `main`, locate its specific `call` to `strcmp`, and stop there with `break *(main+offset)`. That way you only stop at the comparison that matters.

**Deceptive function names.** The success and failure routines are named almost identically on purpose, to confuse whoever reads the binary. Trusting the name does not work. The way to tell them apart is to follow the flow: the branch reached exactly when the comparison matches (the `strcmp` returns zero) is the success one, whatever it is called.

**RIP relative addressing.** In a 64 bit PIE, constant strings are loaded with `lea something(%rip),%reg`, relative to the instruction pointer, instead of using a PIE base held in a register as in 32 bit. `gdb` and `objdump` compute and show the final address in a comment next to it, so reading that string is as simple as an `x/s` on that address.

**Buffered output.** When running the binary under the debugger, the "Please enter key:" message may not appear until later. It is not that the program has not reached it, it is that the output is in the buffer and has not been flushed. If the binary does not force an `fflush`, the text stays held back. It is best not to read its absence as the program not having progressed.

**Verify, do not assume.** Two levels sharing an operating system and a mechanism does not mean they have the same `main`. Each level changes constants: the initial characters, the fixed byte of the buffer, and the target string. Blindly reusing the analysis or the code from a previous level leads to silent failures; you have to reread each constant in the binary you are solving.

## Usage

Identify the binary type:

```
file ./level3
readelf -h ./level3
```

Read the full function:

```
gdb ./level3
(gdb) set pagination off
(gdb) disas main
```

Stop at the `strcmp` call in `main` and read the target (second argument, in `%rsi`):

```
(gdb) break *(main+<offset of the strcmp call>)
(gdb) run
(gdb) x/s $rsi
```