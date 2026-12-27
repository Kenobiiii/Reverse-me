<a id="es"></a>
**ES** | [EN](#en)

# Reverse me

Ingeniería inversa de tres programas de Linux que piden una clave. Solo se tiene el binario, sin el código fuente. En cada nivel he averiguado cómo comprueba la clave, he encontrado una que funciona y he reconstruido el programa en C. Es un proyecto de la piscina de ciberseguridad de 42.

Nota: 100/100

## Tecnologías

- Análisis estático: `objdump`, `readelf` y `file`
- Análisis dinámico: GDB
- Binarios: ELF de Linux, en ensamblador x86 de 32 bits y x86-64
- Reconstrucción: C

[Niveles](#es-levels) · [Cómo se resuelven](#es-how) · [Inicio rápido](#es-start) · [Conceptos nuevos](#es-concepts)

<a id="es-levels"></a>
## Niveles

| Nivel | Arquitectura | Cómo comprueba la clave | Análisis |
| --- | --- | --- | --- |
| 1 | 32 bits | La compara directamente con un texto guardado en el programa | [Leer](level1/README.MD) |
| 2 | 32 bits | Convierte los números de la entrada en letras y compara el resultado | [Leer](level2/README.md) |
| 3 | 64 bits | Igual que el 2, con nombres de función pensados para confundir | [Leer](level3/README.md) |

Los análisis explican el método sin decir la clave. Los archivos `main.c` sí la contienen, así que es mejor no abrirlos si quieres resolverlos por tu cuenta.

<a id="es-how"></a>
## Cómo se resuelven

```mermaid
flowchart LR
    A[Identificar el binario] --> B[Desensamblar main]
    B --> C[Localizar la comparación]
    C --> D[Parar ahí con GDB]
    D --> E[Leer lo que compara]
    E --> F[Reescribirlo en C]
```

Primero leo el programa sin ejecutarlo. En `main` busco dónde se compara la entrada y qué salto decide entre el acierto y el fallo.

Después lo ejecuto en GDB y lo detengo justo antes de esa comparación. En ese momento, los dos textos que va a comparar están en memoria y se pueden leer. Uno es lo que yo he escrito y el otro es lo que espera el programa.

En los niveles 2 y 3 no basta con eso, porque lo que se compara no es la entrada, sino un texto que el programa construye a partir de ella. Hay que entender la transformación y aplicarla al revés para obtener una clave.

Por último, escribo un programa en C que hace lo mismo. Si responde igual que el original ante las mismas entradas, el análisis es correcto.

<a id="es-start"></a>
## Inicio rápido

Hacen falta Linux, GCC, GDB y `objdump`. Los niveles 1 y 2 son de 32 bits, y para ejecutarlos en un sistema de 64 bits hay que instalar su biblioteca. En Debian o Ubuntu:

```bash
sudo apt install gcc gdb binutils libc6-i386
```

```bash
git clone https://github.com/Kenobiiii/Reverse-me.git && cd Reverse-me
```

Probar un nivel:

```bash
./level1/level1
```

```console
Please enter key: hola
Nope.
```

Ver el ensamblador de `main`:

```bash
objdump -d level1/level1 --disassemble=main
```

Abrirlo en GDB:

```bash
gdb ./level1/level1
```

Compilar la reconstrucción en C:

```bash
gcc level1/main.c -o /tmp/level1
```

<a id="es-concepts"></a>
### Conceptos nuevos

**Análisis estático y dinámico.** El estático consiste en leer el programa sin ejecutarlo, y muestra su estructura completa. El dinámico consiste en ejecutarlo paso a paso, y muestra los valores reales. El primero dice dónde mirar y el segundo dice qué hay.

**Convención de llamada.** Es el acuerdo sobre dónde se dejan los argumentos de una función. En 32 bits van en la pila y en 64 bits van en registros, así que la misma comparación se lee de forma distinta en cada nivel:

```
(gdb) x/s *(char **)($esp + 8)     segundo argumento en 32 bits
(gdb) x/s $rsi                     segundo argumento en 64 bits
```

**Saltos condicionales.** En ensamblador no hay `if`. Hay una instrucción que compara y otra que salta según el resultado. En el nivel 1, si `strcmp` no devuelve 0, el programa salta al mensaje de error:

```
call   strcmp@plt
cmp    $0x0,%eax
jne    main+0xa0
```

**Transformar la entrada.** Los niveles 2 y 3 toman la entrada de tres en tres cifras y usan cada número como código de una letra. Así, `097` se convierte en `a`. En la reconstrucción es esta línea:

```c
result[j] = (char)atoi(ASCII);
```

**Nombres engañosos.** Los nombres de las funciones los pone quien programa y pueden mentir. En el nivel 3, la función de acierto y la de fallo se llaman casi igual. Solo se distinguen siguiendo a qué función se llega cuando la comparación coincide.

## Estructura

```
level1/
  level1       binario original
  main.c       reconstrucción en C, contiene la clave
  README.MD    análisis paso a paso
level2/        lo mismo para el nivel 2
level3/        lo mismo para el nivel 3
```

<a id="en"></a>
[ES](#es) | **EN**

# Reverse me

Reverse engineering of three Linux programs that ask for a key. Only the binary is available, without the source code. In each level I worked out how it checks the key, found one that works and rebuilt the program in C. It is a 42 cybersecurity piscine project.

Grade: 100/100

## Technologies

- Static analysis: `objdump`, `readelf` and `file`
- Dynamic analysis: GDB
- Binaries: Linux ELF, in 32-bit x86 and x86-64 assembly
- Reconstruction: C

[Levels](#en-levels) · [How they are solved](#en-how) · [Quick start](#en-start) · [New concepts](#en-concepts)

<a id="en-levels"></a>
## Levels

| Level | Architecture | How it checks the key | Analysis |
| --- | --- | --- | --- |
| 1 | 32-bit | Compares it directly with a text stored in the program | [Read](level1/README.MD#en) |
| 2 | 32-bit | Turns the numbers of the input into letters and compares the result | [Read](level2/README.md#en) |
| 3 | 64-bit | Same as 2, with function names meant to confuse | [Read](level3/README.md#en) |

The analyses explain the method without giving the key. The `main.c` files do contain it, so it is better not to open them if you want to solve the levels yourself.

<a id="en-how"></a>
## How they are solved

```mermaid
flowchart LR
    A[Identify the binary] --> B[Disassemble main]
    B --> C[Find the comparison]
    C --> D[Stop there with GDB]
    D --> E[Read what it compares]
    E --> F[Rewrite it in C]
```

First I read the program without running it. In `main` I look for the place where the input is compared and for the jump that decides between success and failure.

Then I run it in GDB and stop it right before that comparison. At that moment, the two texts it is about to compare are in memory and can be read. One is what I typed and the other is what the program expects.

In levels 2 and 3 that is not enough, because what gets compared is not the input but a text the program builds from it. The transformation has to be understood and applied backwards to get a key.

Finally, I write a C program that does the same. If it answers like the original for the same inputs, the analysis is correct.

<a id="en-start"></a>
## Quick start

You need Linux, GCC, GDB and `objdump`. Levels 1 and 2 are 32-bit, and running them on a 64-bit system requires its library. On Debian or Ubuntu:

```bash
sudo apt install gcc gdb binutils libc6-i386
```

```bash
git clone https://github.com/Kenobiiii/Reverse-me.git && cd Reverse-me
```

Try a level:

```bash
./level1/level1
```

```console
Please enter key: hello
Nope.
```

See the assembly of `main`:

```bash
objdump -d level1/level1 --disassemble=main
```

Open it in GDB:

```bash
gdb ./level1/level1
```

Compile the C reconstruction:

```bash
gcc level1/main.c -o /tmp/level1
```

<a id="en-concepts"></a>
### New concepts

**Static and dynamic analysis.** Static analysis means reading the program without running it, and it shows the whole structure. Dynamic analysis means running it step by step, and it shows the real values. The first says where to look and the second says what is there.

**Calling convention.** The agreement on where the arguments of a function are placed. In 32-bit they go on the stack and in 64-bit they go in registers, so the same comparison is read differently in each level:

```
(gdb) x/s *(char **)($esp + 8)     second argument in 32-bit
(gdb) x/s $rsi                     second argument in 64-bit
```

**Conditional jumps.** Assembly has no `if`. It has one instruction that compares and another that jumps depending on the result. In level 1, if `strcmp` does not return 0, the program jumps to the error message:

```
call   strcmp@plt
cmp    $0x0,%eax
jne    main+0xa0
```

**Transforming the input.** Levels 2 and 3 take the input three digits at a time and use each number as the code of a letter. For example, `097` becomes `a`. In the reconstruction it is this line:

```c
result[j] = (char)atoi(ASCII);
```

**Misleading names.** Function names are chosen by whoever writes the program, and they can lie. In level 3, the success and failure functions have almost the same name. The only way to tell them apart is to follow which one is reached when the comparison matches.

## Structure

```
level1/
  level1       original binary
  main.c       C reconstruction, contains the key
  README.MD    step by step analysis
level2/        the same for level 2
level3/        the same for level 3
```
